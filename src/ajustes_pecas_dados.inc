// GERADO por tools/ajustes-pecas/gerar.mjs. Nao editar a mao: mude os .js de la.
// As pecas do inspetor (Fluxo 08, rodada 2): uma por menu, em 320 x 200.
static void pc_imagemsom(void) {
  int t0 = pcIgual(pcR(AJ_QUALIDADE), "Automática");
  int t1 = pcV(AJ_FONTE_HDR) < 2.0f;
  float t2 = pcMi(3.0f, 7.0f, pcV(AJ_AUDIO_NORMALIZAR));
  float t3 = pcMi(11.925f, 7.0f, pcV(AJ_AUDIO_NORMALIZAR));
  float t4 = pcMi(5.2999f, 7.0f, pcV(AJ_AUDIO_NORMALIZAR));
  float t5 = pcMi(11.3323f, 7.0f, pcV(AJ_AUDIO_NORMALIZAR));
  float t6 = pcMi(7.447f, 7.0f, pcV(AJ_AUDIO_NORMALIZAR));
  float t7 = pcMi(10.1864f, 7.0f, pcV(AJ_AUDIO_NORMALIZAR));
  float t8 = pcMi(9.2989f, 7.0f, pcV(AJ_AUDIO_NORMALIZAR));
  float t9 = pcMi(8.5632f, 7.0f, pcV(AJ_AUDIO_NORMALIZAR));
  float t10 = pcMi(10.7325f, 7.0f, pcV(AJ_AUDIO_NORMALIZAR));
  float t11 = pcMi(6.5707f, 7.0f, pcV(AJ_AUDIO_NORMALIZAR));
  float t12 = pcMi(11.6526f, 7.0f, pcV(AJ_AUDIO_NORMALIZAR));
  float t13 = pcMi(4.341f, 7.0f, pcV(AJ_AUDIO_NORMALIZAR));
  float t14 = pcMi(11.9981f, 7.0f, pcV(AJ_AUDIO_NORMALIZAR));
  float t15 = pcMi(3.9777f, 7.0f, pcV(AJ_AUDIO_NORMALIZAR));
  float t16 = pcMi(11.7462f, 7.0f, pcV(AJ_AUDIO_NORMALIZAR));
  float t17 = pcMi(6.2315f, 7.0f, pcV(AJ_AUDIO_NORMALIZAR));
  float t18 = pcMi(10.9135f, 7.0f, pcV(AJ_AUDIO_NORMALIZAR));
  float t19 = pcMi(8.2707f, 7.0f, pcV(AJ_AUDIO_NORMALIZAR));
  float t20 = pcMi(9.5552f, 7.0f, pcV(AJ_AUDIO_NORMALIZAR));
  pcRet(59.0f, 11.0f, 202.0f, 116.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcArte(62.0f, 14.0f, 196.0f, 110.0f, 5.0f, 0, 1.0f, 0);
  pcRet(62.0f, 14.0f, fmaxf(0.0f, (196.0f * (1.0f - pcV(AJ_DV)))), 110.0f, 5.0f, PC_C(NV_C_AJ_PECA_8A8C93), 0.45f);
  pcRet(62.0f, 98.0f, 196.0f, 26.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.55f);
  pcTexto(72.0f, 106.0f, (pcPw((t0 ? "4K" : pcX(AJ_QUALIDADE))) + 20.0f), (t0 ? "4K" : pcX(AJ_QUALIDADE)), 9.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcRet(101.0f, 105.0f, 0.8f, 12.0f, 0.4f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcTexto(112.0f, 106.0f, 51.0f, i18n("HDR"), 9.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.35f), 700, 0, NULL);
  pcRet(142.0f, 105.0f, 0.8f, 12.0f, 0.4f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcTexto(151.0f, 106.0f, 96.0f, i18n("Dolby Vision"), 9.5f, PC_C(NV_C_GLASS_FG), pcMi(0.35f, 1.0f, pcV(AJ_DV)), 700, 0, NULL);
  pcDisco(92.0f, 6.0f, fmaxf(0.0f, (2.0f + ((1.4f * pcV(AJ_ATMOS)) * (1.0f + (0.4f * pcSen(pcFase, 0.0f)))))), PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.15f, 1.0f, pcV(AJ_ATMOS)));
  pcDisco(126.0f, 6.0f, fmaxf(0.0f, (2.0f + ((1.4f * pcV(AJ_ATMOS)) * (1.0f + (0.4f * pcSen(pcFase, 0.2f)))))), PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.15f, 1.0f, pcV(AJ_ATMOS)));
  pcDisco(160.0f, 6.0f, fmaxf(0.0f, (2.0f + ((1.4f * pcV(AJ_ATMOS)) * (1.0f + (0.4f * pcSen(pcFase, 0.4f)))))), PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.15f, 1.0f, pcV(AJ_ATMOS)));
  pcDisco(194.0f, 6.0f, fmaxf(0.0f, (2.0f + ((1.4f * pcV(AJ_ATMOS)) * (1.0f + (0.4f * pcSen(pcFase, 0.6f)))))), PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.15f, 1.0f, pcV(AJ_ATMOS)));
  pcDisco(228.0f, 6.0f, fmaxf(0.0f, (2.0f + ((1.4f * pcV(AJ_ATMOS)) * (1.0f + (0.4f * pcSen(pcFase, 0.8f)))))), PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.15f, 1.0f, pcV(AJ_ATMOS)));
  pcRet(84.0f, 140.0f, 152.0f, 15.0f, 7.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcRet(94.0f, (147.5f - (t2 / 2.0f)), 3.4f, fmaxf(0.0f, t2), 1.7f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(101.2f, (147.5f - (t3 / 2.0f)), 3.4f, fmaxf(0.0f, t3), 1.7f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(108.4f, (147.5f - (t4 / 2.0f)), 3.4f, fmaxf(0.0f, t4), 1.7f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(115.6f, (147.5f - (t5 / 2.0f)), 3.4f, fmaxf(0.0f, t5), 1.7f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(122.8f, (147.5f - (t6 / 2.0f)), 3.4f, fmaxf(0.0f, t6), 1.7f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(130.0f, (147.5f - (t7 / 2.0f)), 3.4f, fmaxf(0.0f, t7), 1.7f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(137.2f, (147.5f - (t8 / 2.0f)), 3.4f, fmaxf(0.0f, t8), 1.7f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(144.4f, (147.5f - (t9 / 2.0f)), 3.4f, fmaxf(0.0f, t9), 1.7f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(151.6f, (147.5f - (t10 / 2.0f)), 3.4f, fmaxf(0.0f, t10), 1.7f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(158.8f, (147.5f - (t11 / 2.0f)), 3.4f, fmaxf(0.0f, t11), 1.7f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(166.0f, (147.5f - (t12 / 2.0f)), 3.4f, fmaxf(0.0f, t12), 1.7f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(173.2f, (147.5f - (t13 / 2.0f)), 3.4f, fmaxf(0.0f, t13), 1.7f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(180.4f, (147.5f - (t14 / 2.0f)), 3.4f, fmaxf(0.0f, t14), 1.7f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(187.6f, (147.5f - (t15 / 2.0f)), 3.4f, fmaxf(0.0f, t15), 1.7f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(194.8f, (147.5f - (t16 / 2.0f)), 3.4f, fmaxf(0.0f, t16), 1.7f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(202.0f, (147.5f - (t17 / 2.0f)), 3.4f, fmaxf(0.0f, t17), 1.7f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(209.2f, (147.5f - (t18 / 2.0f)), 3.4f, fmaxf(0.0f, t18), 1.7f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(216.4f, (147.5f - (t19 / 2.0f)), 3.4f, fmaxf(0.0f, t19), 1.7f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(223.6f, (147.5f - (t20 / 2.0f)), 3.4f, fmaxf(0.0f, t20), 1.7f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcTraco("M236 148H262V166", PC_C(NV_C_GLASS_FG), 2.0f, pcMi(0.2f, 1.0f, pcV(AJ_AUDIO_PASSTHROUGH)));
  pcTexto(184.0f, 161.0f, 74.0f, i18n("No receiver"), 8.5f, PC_C(NV_C_GLASS_FG), 0.55f, 500, 0, NULL);
  pcDisco(206.0f, 178.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), pcMi(0.2f, 1.0f, pcV(AJ_BITSTREAM_TRUEHD)));
  pcTexto(211.0f, 173.5f, 170.0f, "TrueHD", 8.0f, PC_C(NV_C_GLASS_FG), 0.85f, 500, 0, NULL);
  pcDisco(249.0f, 178.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), pcMi(0.2f, 1.0f, pcV(AJ_BITSTREAM_DTSHD)));
  pcTexto(254.0f, 173.5f, 170.0f, i18n("DTS"), 8.0f, PC_C(NV_C_GLASS_FG), 0.85f, 500, 0, NULL);
  pcDisco(279.0f, 178.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), pcMi(0.2f, 1.0f, pcV(AJ_BITSTREAM_EAC3)));
  pcTexto(284.0f, 173.5f, 170.0f, "DD+", 8.0f, PC_C(NV_C_GLASS_FG), 0.85f, 500, 0, NULL);
  pcTexto(12.0f, 172.0f, 170.0f, pcJ(2, pcJ(3, "", i18n("Som"), " "), pcOuS(pcX(AJ_AUDIO_OFFSET), "0 ms")), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 0, NULL);
  if (pcFoco(1, AJ_QUALIDADE)) {
    pcZ(70.0f, 103.0f, 28.0f, 16.0f, 4.0f);
  }
  if (pcFoco(1, AJ_FONTE_HDR)) {
    pcZ(110.0f, 103.0f, 24.0f, 16.0f, 4.0f);
  }
  if (pcFoco(1, AJ_DV)) {
    pcZ(62.0f, 14.0f, 196.0f, 110.0f, 6.0f);
  }
  if (pcFoco(1, AJ_ATMOS)) {
    pcZ(84.0f, 1.0f, 152.0f, 10.0f, 5.0f);
  }
  if (pcFoco(1, AJ_AUDIO_NORMALIZAR)) {
    pcZ(84.0f, 140.0f, 152.0f, 15.0f, 7.0f);
  }
  if (pcFoco(1, AJ_AUDIO_PASSTHROUGH)) {
    pcZ(234.0f, 146.0f, 30.0f, 20.0f, 6.0f);
  }
  if (pcFoco(1, AJ_BITSTREAM_TRUEHD)) {
    pcZ(200.0f, 169.0f, 42.0f, 18.0f, 6.0f);
  }
  if (pcFoco(1, AJ_BITSTREAM_DTSHD)) {
    pcZ(243.0f, 169.0f, 29.0f, 18.0f, 6.0f);
  }
  if (pcFoco(1, AJ_BITSTREAM_EAC3)) {
    pcZ(273.0f, 169.0f, 32.0f, 18.0f, 6.0f);
  }
  if (pcFoco(1, AJ_AUDIO_OFFSET)) {
    pcZ(12.0f, 170.0f, 62.0f, 15.0f, 6.0f);
  }
}
static void pc_regras(void) {
  int t0 = pcV(AJ_FONTE_MANUAL) > 0.5f;
  float t1 = pcV(AJ_FONTE_REPOR);
  int t2 = (pcV(AJ_FONTE_MANUAL) < 0.5f && 0);
  int t3 = pcV(AJ_FONTE_MANUAL) < 0.5f;
  int t4 = (pcV(AJ_FONTE_MANUAL) < 0.5f && 1);
  pcTexto(24.0f, 14.0f, 200.0f, (t0 ? i18n("Você escolhe na lista") : i18n("O Nuvio escolhe por você")), 11.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcTexto(190.0f, 15.0f, 106.0f, pcX(AJ_FONTE_PRIORIDADE), 9.5f, PC_C(NV_C_GLASS_FG), 0.7f, 600, 2, NULL);
  pcRet(24.0f, 66.0f, 272.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), (t2 ? 0.0f : 0.12f));
  if (t2) {
    pcRet(24.0f, 41.0f, 2.5f, 20.0f, 1.2f, PC_C(NV_C_ACCENT), 1.0f);
  }
  pcTexto(34.0f, 45.0f, 150.0f, "4K Remux", (t2 ? 11.5f : 10.0f), PC_C(NV_C_GLASS_FG), (t2 ? 1.0f : 0.6f), (int)(t2 ? 700.0f : 500.0f), 0, NULL);
  pcTexto(200.0f, 45.0f, 56.0f, "62 GB", 9.0f, PC_C(NV_C_GLASS_FG), (t2 ? 0.9f : 0.45f), 500, 2, NULL);
  if (t1 != 0.0f) {
    pcTexto(270.0f, 46.0f, 170.0f, "2ª", 8.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 0, NULL);
  }
  pcRet(24.0f, 96.0f, 272.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), (t4 ? 0.0f : 0.12f));
  if (t4) {
    pcRet(24.0f, 71.0f, 2.5f, 20.0f, 1.2f, PC_C(NV_C_ACCENT), 1.0f);
  }
  pcTexto(34.0f, 75.0f, 150.0f, "4K WEB-DL", (t4 ? 11.5f : 10.0f), PC_C(NV_C_GLASS_FG), (t4 ? 1.0f : 0.6f), (int)(t4 ? 700.0f : 500.0f), 0, NULL);
  pcTexto(200.0f, 75.0f, 56.0f, "18 GB", 9.0f, PC_C(NV_C_GLASS_FG), (t4 ? 0.9f : 0.45f), 500, 2, NULL);
  if (t3) {
    pcDisco(280.0f, 80.5f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
    pcTraco("M277 80.5L279 83.1L283.4 77.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  }
  pcRet(24.0f, 126.0f, 272.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), (t2 ? 0.0f : 0.12f));
  if (t2) {
    pcRet(24.0f, 101.0f, 2.5f, 20.0f, 1.2f, PC_C(NV_C_ACCENT), 1.0f);
  }
  pcTexto(34.0f, 105.0f, 150.0f, "1080p", (t2 ? 11.5f : 10.0f), PC_C(NV_C_GLASS_FG), (t2 ? 1.0f : 0.6f), (int)(t2 ? 700.0f : 500.0f), 0, NULL);
  pcTexto(200.0f, 105.0f, 56.0f, "8 GB", 9.0f, PC_C(NV_C_GLASS_FG), (t2 ? 0.9f : 0.45f), 500, 2, NULL);
  pcRet(24.0f, 156.0f, 272.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), (t2 ? 0.0f : 0.12f));
  if (t2) {
    pcRet(24.0f, 131.0f, 2.5f, 20.0f, 1.2f, PC_C(NV_C_ACCENT), 1.0f);
  }
  pcTexto(34.0f, 135.0f, 150.0f, "720p", (t2 ? 11.5f : 10.0f), PC_C(NV_C_GLASS_FG), (t2 ? 1.0f : 0.6f), (int)(t2 ? 700.0f : 500.0f), 0, NULL);
  pcTexto(200.0f, 135.0f, 56.0f, "2 GB", 9.0f, PC_C(NV_C_GLASS_FG), (t2 ? 0.9f : 0.45f), 500, 2, NULL);
  pcTexto(24.0f, 166.0f, 170.0f, i18n("Espera"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 0, NULL);
  pcRet(62.0f, 168.5f, 170.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.15f);
  pcRet(62.0f, 168.5f, fmaxf(0.0f, (170.0f * ((const float[]){ 0.03f, 0.12f, 0.2f, 0.32f, 0.6f, 0.85f, 1.0f })[pcI(pcV(AJ_FONTE_PRAZO), 7)])), 5.0f, 2.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcTexto(240.0f, 166.0f, 70.0f, pcX(AJ_FONTE_PRAZO), 9.0f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 0, NULL);
  pcTexto(24.0f, 183.0f, 170.0f, pcJ(2, pcJ(3, "", i18n("Se falhar"), ": "), pcX(AJ_FONTE_REPOR)), 9.0f, PC_C(NV_C_GLASS_FG), 0.7f, 500, 0, NULL);
  pcTexto(170.0f, 183.0f, 126.0f, pcJ(2, pcJ(3, "", i18n("Até"), ": "), pcX(AJ_TAM_MAX)), 9.0f, PC_C(NV_C_GLASS_FG), 0.7f, 500, 2, NULL);
  if (pcFoco(1, AJ_FONTE_MANUAL)) {
    pcZ(24.0f, 12.0f, 150.0f, 16.0f, 6.0f);
  }
  if (pcFoco(1, AJ_FONTE_PRIORIDADE)) {
    pcZ((296.0f - pcPw(pcX(AJ_FONTE_PRIORIDADE))), 12.0f, pcPw(pcX(AJ_FONTE_PRIORIDADE)), 16.0f, 8.0f);
  }
  if (pcFoco(2, AJ_FONTE_IDIOMA_AUDIO, AJ_DET_FONTE_ANTECIP)) {
    pcZ(24.0f, 68.0f, 272.0f, 25.0f, 7.0f);
  }
  if (pcFoco(2, AJ_FOLHA_CLASSICA, AJ_FONTE_CARGA_BRILHO)) {
    pcZ(24.0f, 38.0f, 272.0f, 115.0f, 7.0f);
  }
  if (pcFoco(1, AJ_FONTE_PRAZO)) {
    pcZ(60.0f, 164.0f, 172.0f, 14.0f, 6.0f);
  }
  if (pcFoco(1, AJ_FONTE_REPOR)) {
    pcZ(22.0f, 181.0f, 100.0f, 14.0f, 6.0f);
  }
  if (pcFoco(1, AJ_TAM_MAX)) {
    pcZ(200.0f, 181.0f, 98.0f, 14.0f, 6.0f);
  }
}
static void pc_repetir(void) {
  int t0 = pcV(AJ_FONTE_GRUPO_SESSOES) > 0.5f;
  int t1 = pcV(AJ_LINK_REUSAR) > 0.5f;
  pcArte(24.0f, 42.0f, 114.0f, 64.0f, 7.0f, 7, 1.0f, 0);
  pcTexto(24.0f, 112.0f, 170.0f, i18n("Episódio 1"), 10.0f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 0, NULL);
  pcRet(24.0f, 152.0f, 114.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), 0.13f);
  pcTexto(34.0f, 135.0f, 170.0f, i18n("Grupo FLUX"), 9.0f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 0, NULL);
  pcArte(182.0f, 42.0f, 114.0f, 64.0f, 7.0f, 8, 1.0f, 0);
  pcTexto(182.0f, 112.0f, 170.0f, i18n("Episódio 2"), 10.0f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 0, NULL);
  pcRet(182.0f, 152.0f, 114.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), 0.13f);
  pcTexto(192.0f, 135.0f, 170.0f, i18n("Grupo FLUX"), 9.0f, PC_C(NV_C_GLASS_FG), pcMi(0.25f, 1.0f, pcV(AJ_FONTE_GRUPO)), 600, 0, NULL);
  pcDisco(283.0f, 140.0f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), pcV(AJ_FONTE_GRUPO));
  pcTraco("M280 140L282 142.6L286.4 137.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, pcV(AJ_FONTE_GRUPO));
  pcTraco("M81 38C95 12 225 12 239 34", PC_C(NV_C_ACCENT), 2.0f, pcMi(0.15f, 1.0f, fmaxf(pcV(AJ_FONTE_GRUPO), pcV(AJ_LINK_REUSAR))));
  pcTraco("M233 28L239 35L245 28", PC_C(NV_C_ACCENT), 2.0f, pcMi(0.15f, 1.0f, pcV(AJ_FONTE_GRUPO)));
  if (t0) {
    pcDisco(28.0f, 174.0f, 2.8f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  } else {
    pcAnel(28.0f, 174.0f, 2.4f, PC_C(NV_C_GLASS_FG), 1.2f, 0.5f);
  }
  pcTexto(36.0f, 169.0f, 106.0f, i18n("Lembrar amanhã"), 9.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 600.0f : 500.0f), 0, NULL);
  if (t1) {
    pcDisco(138.0f, 174.0f, 2.8f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  } else {
    pcAnel(138.0f, 174.0f, 2.4f, PC_C(NV_C_GLASS_FG), 1.2f, 0.5f);
  }
  pcTexto(146.0f, 169.0f, 86.0f, i18n("Mesmo link"), 9.0f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.5f), (int)(t1 ? 600.0f : 500.0f), 0, NULL);
  pcTexto(214.0f, 170.0f, 170.0f, pcJ(2, pcJ(3, "", i18n("por"), " "), pcX(AJ_LINK_PRAZO)), 9.0f, PC_C(NV_C_GLASS_FG), 0.8f, 500, 0, NULL);
  if (pcFoco(1, AJ_FONTE_GRUPO)) {
    pcZ(182.0f, 128.0f, 114.0f, 24.0f, 9.0f);
  }
  if (pcFoco(1, AJ_FONTE_GRUPO_SESSOES)) {
    pcZ(24.0f, 166.0f, 86.0f, 16.0f, 8.0f);
  }
  if (pcFoco(1, AJ_LINK_REUSAR)) {
    pcZ(134.0f, 166.0f, 66.0f, 16.0f, 8.0f);
  }
  if (pcFoco(1, AJ_LINK_PRAZO)) {
    pcZ(212.0f, 166.0f, 60.0f, 16.0f, 6.0f);
  }
}
static void pc_buscarfonte(void) {
  int t0 = pcV(AJ_FONTE_ESCOPO) == 2.0f;
  float t1 = pcV(AJ_FONTE_ORDEM_USO);
  int t2 = pcV(AJ_FONTE_ESCOPO) == 1.0f;
  pcTexto(16.0f, 16.0f, 170.0f, i18n("Add-ons"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 0, NULL);
  pcTexto(16.0f, 118.0f, 170.0f, i18n("Plugins"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 0, NULL);
  pcRet(16.0f, 52.0f, 92.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), fminf(0.3f, ((t0 ? 0.04f : 0.13f) * 1.3f)));
  pcIcone("aj_puzzle", 22.0f, 34.5f, 13.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.3f : 0.9f));
  pcTexto(40.0f, 36.0f, 170.0f, "1º", 9.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.35f), 700, 0, NULL);
  pcRet(56.0f, 39.5f, 42.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(16.0f, 79.0f, 92.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), fminf(0.3f, ((t0 ? 0.04f : 0.13f) * 1.3f)));
  pcIcone("aj_puzzle", 22.0f, 61.5f, 13.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.3f : 0.9f));
  pcTexto(40.0f, 63.0f, 170.0f, "2º", 9.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.35f), 700, 0, NULL);
  pcRet(56.0f, 66.5f, 34.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(16.0f, 106.0f, 92.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), fminf(0.3f, ((t0 ? 0.04f : 0.13f) * 1.3f)));
  pcIcone("aj_puzzle", 22.0f, 88.5f, 13.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.3f : 0.9f));
  pcTexto(40.0f, 90.0f, 170.0f, "3º", 9.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.35f), 700, 0, NULL);
  pcRet(56.0f, 93.5f, 38.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(16.0f, 154.0f, 92.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), fminf(0.3f, ((t2 ? 0.04f : 0.13f) * 1.3f)));
  pcIcone("aj_plug", 22.0f, 136.5f, 13.0f, PC_C(NV_C_GLASS_FG), (t2 ? 0.3f : 0.9f));
  pcRet(44.0f, 141.5f, 46.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(16.0f, 181.0f, 92.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), fminf(0.3f, ((t2 ? 0.04f : 0.13f) * 1.3f)));
  pcIcone("aj_plug", 22.0f, 163.5f, 13.0f, PC_C(NV_C_GLASS_FG), (t2 ? 0.3f : 0.9f));
  pcRet(44.0f, 168.5f, 36.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcTraco("M110 41C150 41 150 102 184 102", PC_C(NV_C_ACCENT), 1.6f, 1.0f);
  pcTraco("M110 68C150 68 150 102 184 102", PC_C(NV_C_GLASS_FG), 1.6f, (t0 ? 0.06f : 0.3f));
  pcTraco("M110 95C150 95 150 102 184 102", PC_C(NV_C_GLASS_FG), 1.6f, (t0 ? 0.06f : 0.3f));
  pcTraco("M110 143C150 143 150 102 184 102", PC_C(NV_C_GLASS_FG), 1.6f, (t2 ? 0.06f : 0.3f));
  pcTraco("M110 170C150 170 150 102 184 102", PC_C(NV_C_GLASS_FG), 1.6f, (t2 ? 0.06f : 0.3f));
  pcRet(195.0f, 65.0f, 112.0f, 66.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcArte(198.0f, 68.0f, 106.0f, 60.0f, 5.0f, 0, 1.0f, 0);
  pcArea("M244 86L264 98L244 110Z", PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(198.0f, 138.0f, 106.0f, pcX(AJ_FONTE_AUTO), 9.0f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 1, NULL);
  if (pcFoco(1, AJ_FONTE_ESCOPO)) {
    pcZ(12.0f, 12.0f, 100.0f, 178.0f, 10.0f);
  }
  if (pcFoco(1, AJ_FONTE_ADDONS_PERM)) {
    pcZ(16.0f, 30.0f, 92.0f, 76.0f, 9.0f);
  }
  if (pcFoco(1, AJ_FONTE_PLUGINS_PERM)) {
    pcZ(16.0f, 132.0f, 92.0f, 49.0f, 9.0f);
  }
  if (pcFoco(2, AJ_FONTE_ORDEM, AJ_FONTE_ORDEM_USO)) {
    pcZ(38.0f, 30.0f, 16.0f, 76.0f, 5.0f);
  }
  if (pcFoco(1, AJ_FONTE_AUTO)) {
    pcZ(198.0f, 136.0f, 106.0f, 14.0f, 6.0f);
  }
  if (pcFoco(1, AJ_FONTE_OUTROS)) {
    pcZ(112.0f, 60.0f, 72.0f, 120.0f, 6.0f);
  }
}
static void pc_regex(void) {
  float t0 = pcV(AJ_FONTE_REGEX);
  int t1 = pcV(AJ_FONTE_REGEX) == 1.0f;
  float t2 = (t1 ? 0.14f : 0.55f);
  pcRet(24.0f, 40.0f, 272.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), 0.156f);
  pcIcone("aj_regex", 33.0f, 20.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.8f);
  pcTexto(54.0f, 20.5f, 200.0f, "DUAL|PT-BR", 11.0f, PC_C(NV_C_ACCENT), 1.0f, 600, 0, NULL);
  pcRet(24.0f, 77.0f, 272.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), fminf(0.3f, ((t0 != 0.0f ? 0.17f : 0.06f) * 1.3f)));
  pcTexto(36.0f, 59.0f, 91.5f, "Duna.2.2160p.", 10.0f, PC_C(NV_C_GLASS_FG), 1.0f, 500, 0, NULL);
  pcRet(106.5f, 56.0f, 36.0f, 17.0f, 5.0f, PC_C(NV_C_ACCENT), 0.9f);
  pcTexto(106.5f, 59.0f, 36.0f, "DUAL", 10.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcTexto(146.5f, 59.0f, 170.0f, ".WEB-DL", 10.0f, PC_C(NV_C_GLASS_FG), 1.0f, 500, 0, NULL);
  pcRet(24.0f, 108.0f, 272.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), fminf(0.3f, ((t0 != 0.0f ? 0.17f : 0.06f) * 1.3f)));
  pcTexto(36.0f, 90.0f, 91.5f, "Duna.2.1080p.", 10.0f, PC_C(NV_C_GLASS_FG), 1.0f, 500, 0, NULL);
  pcRet(106.5f, 87.0f, 43.0f, 17.0f, 5.0f, PC_C(NV_C_ACCENT), 0.9f);
  pcTexto(106.5f, 90.0f, 43.0f, "PT-BR", 10.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcTexto(153.5f, 90.0f, 170.0f, ".x265", 10.0f, PC_C(NV_C_GLASS_FG), 1.0f, 500, 0, NULL);
  pcRet(24.0f, 139.0f, 272.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), 0.078f);
  pcTexto(36.0f, 121.0f, 135.5f, "Duna.2.2160p.HDR.x265", 10.0f, PC_C(NV_C_GLASS_FG), t2, 500, 0, NULL);
  if (t1) {
    pcDisco(280.0f, 126.5f, 7.0f, PC_C(NV_C_PRESSURE_CRIT), 0.9f);
    pcTraco("M277.6 124.1L282.4 128.9M282.4 124.1L277.6 128.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 0.9f);
  }
  pcRet(24.0f, 170.0f, 272.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), 0.078f);
  pcTexto(36.0f, 152.0f, 119.0f, "Duna.2.720p.WEBRip", 10.0f, PC_C(NV_C_GLASS_FG), t2, 500, 0, NULL);
  if (t1) {
    pcDisco(280.0f, 157.5f, 7.0f, PC_C(NV_C_PRESSURE_CRIT), 0.9f);
    pcTraco("M277.6 155.1L282.4 159.9M282.4 155.1L277.6 159.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 0.9f);
  }
  pcTexto(24.0f, 181.0f, 170.0f, pcJ(2, pcJ(3, "", i18n("Modelo"), ": "), pcX(AJ_FONTE_REGEX_MODELO)), 9.0f, PC_C(NV_C_GLASS_FG), 0.7f, 500, 0, NULL);
  if (pcFoco(1, AJ_FONTE_REGEX)) {
    pcZ(24.0f, 52.0f, 272.0f, 118.0f, 9.0f);
  }
  if (pcFoco(1, AJ_FONTE_REGEX_PADRAO)) {
    pcZ(24.0f, 14.0f, 272.0f, 26.0f, 9.0f);
  }
  if (pcFoco(1, AJ_FONTE_REGEX_MODELO)) {
    pcZ(22.0f, 179.0f, 150.0f, 14.0f, 6.0f);
  }
}
static void pc_rapido(void) {
  float t0 = pcMi(176.0f, 88.0f, pcV(AJ_FONTE_AQUECER));
  int t1 = pcV(AJ_FONTE_AQUECER) > 0.5f;
  float t2 = pcMi(202.0f, 94.0f, pcV(AJ_FONTE_CONFERIR_VARIAS));
  float t3 = pcMi(228.0f, 100.0f, pcV(AJ_FONTE_PREPARAR));
  int t4 = pcV(AJ_FONTE_PREPARAR) > 0.5f;
  float t5 = pcMi(254.0f, 106.0f, pcV(AJ_FONTE_PRECARREGAR));
  int t6 = pcV(AJ_FONTE_PRECARREGAR) > 0.5f;
  int t7 = pcV(AJ_FONTE_TOCAR_CONFERINDO) > 0.5f;
  pcTexto(24.0f, 14.0f, 170.0f, i18n("Antes do play"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 0, NULL);
  pcTexto(178.0f, 14.0f, 170.0f, i18n("Depois do play"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 0, NULL);
  pcTraco("M170 12V164", PC_C(NV_C_ACCENT), 2.0f, 1.0f);
  pcArea("M164 164H176V176L170 182L164 176Z", PC_C(NV_C_ACCENT), 1.0f);
  pcTexto(24.0f, 40.0f, 60.0f, i18n("Conectar"), 9.0f, PC_C(NV_C_GLASS_FG), 0.8f, 500, 0, NULL);
  pcRet(t0, 36.0f, 56.0f, 16.0f, 5.0f, (t1 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (t1 ? 0.95f : 0.3f));
  if (pcFoco(1, AJ_FONTE_AQUECER)) {
    pcZ(t0, 34.0f, 58.0f, 20.0f, 5.0f);
  }
  pcTexto(24.0f, 71.0f, 60.0f, i18n("Conferir"), 9.0f, PC_C(NV_C_GLASS_FG), 0.8f, 500, 0, NULL);
  pcRet(pcMi(202.0f, t2, pcV(AJ_FONTE_CONFERIR_VARIAS)), (65.0f + pcMi(4.0f, 0.0f, pcV(AJ_FONTE_CONFERIR_VARIAS))), fmaxf(0.0f, pcMi(17.0f, 56.0f, pcV(AJ_FONTE_CONFERIR_VARIAS))), fmaxf(0.0f, pcMi(13.0f, 5.0f, pcV(AJ_FONTE_CONFERIR_VARIAS))), 2.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(pcMi(222.0f, t2, pcV(AJ_FONTE_CONFERIR_VARIAS)), (65.0f + pcMi(4.0f, 7.0f, pcV(AJ_FONTE_CONFERIR_VARIAS))), fmaxf(0.0f, pcMi(17.0f, 56.0f, pcV(AJ_FONTE_CONFERIR_VARIAS))), fmaxf(0.0f, pcMi(13.0f, 5.0f, pcV(AJ_FONTE_CONFERIR_VARIAS))), 2.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(pcMi(242.0f, t2, pcV(AJ_FONTE_CONFERIR_VARIAS)), (65.0f + pcMi(4.0f, 14.0f, pcV(AJ_FONTE_CONFERIR_VARIAS))), fmaxf(0.0f, pcMi(17.0f, 56.0f, pcV(AJ_FONTE_CONFERIR_VARIAS))), fmaxf(0.0f, pcMi(13.0f, 5.0f, pcV(AJ_FONTE_CONFERIR_VARIAS))), 2.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  if (pcFoco(1, AJ_FONTE_CONFERIR_VARIAS)) {
    pcZ(t2, 65.0f, 58.0f, 20.0f, 5.0f);
  }
  pcTexto(24.0f, 102.0f, 60.0f, i18n("Preparar"), 9.0f, PC_C(NV_C_GLASS_FG), 0.8f, 500, 0, NULL);
  pcRet(t3, 98.0f, 56.0f, 16.0f, 5.0f, (t4 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (t4 ? 0.95f : 0.3f));
  if (pcFoco(1, AJ_FONTE_PREPARAR)) {
    pcZ(t3, 96.0f, 58.0f, 20.0f, 5.0f);
  }
  pcTexto(24.0f, 133.0f, 60.0f, i18n("Carregar"), 9.0f, PC_C(NV_C_GLASS_FG), 0.8f, 500, 0, NULL);
  pcRet(t5, 129.0f, 56.0f, 16.0f, 5.0f, (t6 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (t6 ? 0.95f : 0.3f));
  if (pcFoco(1, AJ_FONTE_PRECARREGAR)) {
    pcZ(t5, 127.0f, 58.0f, 20.0f, 5.0f);
  }
  pcTexto(184.0f, 168.0f, 140.0f, (t7 ? i18n("Toca na hora") : i18n("Toca depois de conferir")), 10.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  if (pcFoco(1, AJ_FONTE_TOCAR_CONFERINDO)) {
    pcZ(180.0f, 166.0f, 126.0f, 16.0f, 6.0f);
  }
}
static void pc_esconder(void) {
  float t0 = pcOuN((float)(pcV(AJ_FONTE_OCULTAR_DV) == 0.0f), (float)(pcV(AJ_FONTE_OCULTAR_DV) == 2.0f));
  float t1 = pcOuN((float)(pcV(AJ_FONTE_OCULTAR_AUDIO) == 0.0f), (float)(pcV(AJ_FONTE_OCULTAR_AUDIO) == 2.0f));
  float t2 = pcOuN((float)(pcV(AJ_FONTE_OCULTAR_VIDEO) == 0.0f), (float)(pcV(AJ_FONTE_OCULTAR_VIDEO) == 2.0f));
  int t3 = pcV(AJ_TAM_MIN) > 0.0f;
  pcRet(211.0f, 53.0f, 94.0f, 56.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcArte(214.0f, 56.0f, 88.0f, 50.0f, 5.0f, 0, 1.0f, 0);
  pcRet(244.8f, 112.0f, 26.4f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcTexto(204.0f, 124.0f, 108.0f, i18n("O que esta TV toca"), 9.0f, PC_C(NV_C_GLASS_FG), 0.7f, 500, 1, NULL);
  pcRet(16.0f, 50.0f, 174.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), fminf(0.3f, ((t0 != 0.0f ? 0.04f : 0.13f) * 1.3f)));
  pcIcone("aj_sparkles", 26.0f, 26.0f, 14.0f, PC_C(NV_C_GLASS_FG), (t0 != 0.0f ? 0.35f : 0.9f));
  pcTexto(48.0f, 27.0f, 110.0f, "4K Dolby Vision", 10.5f, PC_C(NV_C_GLASS_FG), (t0 != 0.0f ? 0.35f : 1.0f), 600, 0, NULL);
  if (t0 != 0.0f) {
    pcTraco("M46 33H134", PC_C(NV_C_GLASS_FG), 1.4f, 0.6f);
  }
  if (t0 != 0.0f) {
    pcIcone("aj_eye-off", 166.0f, 26.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.8f);
  } else {
    pcDisco(173.0f, 33.0f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
    pcTraco("M170 33L172 35.6L176.4 30.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  }
  if (pcFoco(1, AJ_FONTE_OCULTAR_DV)) {
    pcZ(16.0f, 16.0f, 174.0f, 34.0f, 9.0f);
  }
  pcRet(16.0f, 92.0f, 174.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), fminf(0.3f, ((t1 != 0.0f ? 0.04f : 0.13f) * 1.3f)));
  pcIcone("aj_volume-x", 26.0f, 68.0f, 14.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.35f : 0.9f));
  pcTexto(48.0f, 69.0f, 110.0f, "4K TrueHD 7.1", 10.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.35f : 1.0f), 600, 0, NULL);
  if (t1 != 0.0f) {
    pcTraco("M46 75H122.8", PC_C(NV_C_GLASS_FG), 1.4f, 0.6f);
  }
  if (t1 != 0.0f) {
    pcIcone("aj_eye-off", 166.0f, 68.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.8f);
  } else {
    pcDisco(173.0f, 75.0f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
    pcTraco("M170 75L172 77.6L176.4 72.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  }
  if (pcFoco(1, AJ_FONTE_OCULTAR_AUDIO)) {
    pcZ(16.0f, 58.0f, 174.0f, 34.0f, 9.0f);
  }
  pcRet(16.0f, 134.0f, 174.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), fminf(0.3f, ((t2 != 0.0f ? 0.04f : 0.13f) * 1.3f)));
  pcIcone("aj_video-off", 26.0f, 110.0f, 14.0f, PC_C(NV_C_GLASS_FG), (t2 != 0.0f ? 0.35f : 0.9f));
  pcTexto(48.0f, 111.0f, 110.0f, "8K AV1", 10.5f, PC_C(NV_C_GLASS_FG), (t2 != 0.0f ? 0.35f : 1.0f), 600, 0, NULL);
  if (t2 != 0.0f) {
    pcTraco("M46 117H83.6", PC_C(NV_C_GLASS_FG), 1.4f, 0.6f);
  }
  if (t2 != 0.0f) {
    pcIcone("aj_eye-off", 166.0f, 110.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.8f);
  } else {
    pcDisco(173.0f, 117.0f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
    pcTraco("M170 117L172 119.6L176.4 114.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  }
  if (pcFoco(1, AJ_FONTE_OCULTAR_VIDEO)) {
    pcZ(16.0f, 100.0f, 174.0f, 34.0f, 9.0f);
  }
  pcRet(16.0f, 176.0f, 174.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), fminf(0.3f, ((t3 ? 0.04f : 0.13f) * 1.3f)));
  pcIcone("aj_arrow-down-to-line", 26.0f, 152.0f, 14.0f, PC_C(NV_C_GLASS_FG), (t3 ? 0.35f : 0.9f));
  pcTexto(48.0f, 153.0f, 110.0f, "480p · 300 MB", 10.5f, PC_C(NV_C_GLASS_FG), (t3 ? 0.35f : 1.0f), 600, 0, NULL);
  if (t3) {
    pcTraco("M46 159H122.8", PC_C(NV_C_GLASS_FG), 1.4f, 0.6f);
  }
  if (t3) {
    pcIcone("aj_eye-off", 166.0f, 152.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.8f);
  } else {
    pcDisco(173.0f, 159.0f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
    pcTraco("M170 159L172 161.6L176.4 156.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  }
  if (pcFoco(1, AJ_TAM_MIN)) {
    pcZ(16.0f, 142.0f, 174.0f, 34.0f, 9.0f);
  }
}
static void pc_cartaofonte(void) {
  int t1 = pcV(AJ_FONTE_TEXTO) == 2.0f;
  float t2 = pcOuN((float)(pcV(AJ_FONTE_TEXTO) == 1.0f), (float)(pcV(AJ_FONTE_TEXTO) == 3.0f));
  float t3 = pcV(AJ_SOURCE_BADGE_POSITION);
  int t4 = pcV(AJ_SELOS_CORES) > 0.5f;
  pcTexto(24.0f, 14.0f, 170.0f, i18n("Uma fonte na lista"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 0, NULL);
  pcRet(24.0f, 34.0f, 272.0f, 96.0f, 6.0f, PC_C(NV_C_GLASS_FG), 0.0504f);
  if (t1) {
    pcArte(36.0f, 46.0f, 120.0f, 22.0f, 0.0f, 9, 1.0f, 1);
  } else {
    pcTexto(36.0f, 48.0f, 230.0f, (t2 != 0.0f ? "[RD+] Duna 2 | WEB 2160p" : i18n("Duna: Parte Dois")), pcOuN((t2 != 0.0f ? 11.0f : 14.0f), 9.0f), PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  }
  pcRet(36.0f, 76.0f, 150.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcTexto(36.0f, ((t3 != 0.0f ? 102.0f : 88.0f) + 3.0f), 46.0f, "4K", 9.5f, (t4 ? PC_C(NV_C_GOLD) : PC_C(NV_C_GLASS_FG)), 1.0f, 700, 0, NULL);
  pcTexto(66.0f, ((t3 != 0.0f ? 102.0f : 88.0f) + 3.0f), 61.0f, "HDR10", 9.5f, (t4 ? PC_C(NV_C_AJ_MARCA_M3U) : PC_C(NV_C_GLASS_FG)), 1.0f, 700, 0, NULL);
  pcTexto(111.0f, ((t3 != 0.0f ? 102.0f : 88.0f) + 3.0f), 61.0f, "Atmos", 9.5f, (t4 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), 1.0f, 700, 0, NULL);
  pcTexto(156.0f, ((t3 != 0.0f ? 102.0f : 88.0f) + 3.0f), 61.0f, "18 GB", 9.5f, (t4 ? PC_C(NV_C_DOCK_ASSISTINDO) : PC_C(NV_C_GLASS_FG)), 1.0f, 700, 0, NULL);
  pcTexto(24.0f, 146.0f, 170.0f, pcX(AJ_FONTE_ORDEM_ADDON), 10.0f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 0, NULL);
  pcRet(24.0f, 166.0f, 86.0f, 16.0f, 6.0f, PC_C(NV_C_GLASS_FG), 0.3f);
  pcRet(116.0f, 166.0f, 86.0f, 16.0f, 6.0f, PC_C(NV_C_GLASS_FG), 0.18f);
  pcRet(208.0f, 166.0f, 86.0f, 16.0f, 6.0f, PC_C(NV_C_GLASS_FG), 0.1f);
  if (pcFoco(1, AJ_FONTE_TEXTO)) {
    pcZ(34.0f, 44.0f, 230.0f, 28.0f, 6.0f);
  }
  if (pcFoco(1, AJ_SELOS_CORES)) {
    pcZ(34.0f, (t3 != 0.0f ? 100.0f : 86.0f), 172.0f, 20.0f, 9.0f);
  }
  if (pcFoco(4, AJ_SOURCE_BADGE_POSITION, AJ_SELOS_PACOTE, AJ_SELOS_PACOTE_ADD, AJ_SELOS_PACOTE_REM)) {
    pcZ(34.0f, (t3 != 0.0f ? 100.0f : 86.0f), 172.0f, 20.0f, 9.0f);
  }
  if (pcFoco(1, AJ_FONTE_ORDEM_ADDON)) {
    pcZ(22.0f, 144.0f, 280.0f, 40.0f, 6.0f);
  }
}
static void pc_pausa(void) {
  float t0 = pcV(AJ_PAUSA_OVERLAY);
  float t1 = pcV(AJ_ESTAT_LADO);
  float t2 = (t1 != 0.0f ? 14.0f : 222.0f);
  int t3 = pcV(AJ_PLR_FORMATO) < 4.0f;
  float t4 = pcV(AJ_PLR_FORMATO_POS);
  int t5 = pcV(AJ_PLR_CODEC) > 0.5f;
  pcArte(0.0f, 0.0f, 320.0f, 200.0f, 0.0f, 0, 1.0f, 0);
  pcRet(0.0f, 0.0f, 320.0f, 200.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), (pcMi(0.25f, 0.6f, t0) * pcMi(1.0f, 0.7f, pcV(AJ_PAUSA_AMBIENTE))));
  pcIcone("aj_pause", 152.0f, 60.0f, 18.0f, PC_C(NV_C_GLASS_FG), 0.9f);
  pcArte(20.0f, 92.0f, 120.0f, 19.0f, 0.0f, 9, 1.0f, 1);
  pcRet(20.0f, 120.0f, 150.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), (0.75f * t0));
  pcRet(20.0f, 128.0f, 132.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), (0.75f * t0));
  pcRet(20.0f, 136.0f, 88.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), (0.75f * t0));
  if (t3) {
    pcTexto(20.0f, ((t4 != 0.0f ? 14.0f : 146.0f) + 3.0f), 46.0f, "4K", 9.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
    pcTexto(46.0f, ((t4 != 0.0f ? 14.0f : 146.0f) + 3.0f), (pcPw((t5 ? "TrueHD 7.1" : "7.1")) + 20.0f), (t5 ? "TrueHD 7.1" : "7.1"), 9.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  }
  pcArea("M176 120l2.400 5 5.500.7-4 3.800 1 5.400-4.900-2.700-4.900 2.700 1-5.400-4-3.800 5.500-.7Z", PC_C(NV_C_GOLD), (t0 * pcV(AJ_PAUSA_NOTAS)));
  pcTexto(188.0f, 122.0f, 170.0f, "IMDb 8,5", 9.5f, PC_C(NV_C_GLASS_FG), (t0 * pcV(AJ_PAUSA_NOTAS)), 700, 0, NULL);
  pcDisco(184.0f, 158.0f, 11.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t0 * pcV(AJ_PAUSA_ELENCO)));
  pcIcone("aj_user", 178.0f, 151.5f, 12.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t0 * pcV(AJ_PAUSA_ELENCO)));
  pcDisco(214.0f, 158.0f, 11.0f, PC_C(NV_C_AJ_MARCA_M3U), (t0 * pcV(AJ_PAUSA_ELENCO)));
  pcIcone("aj_user", 208.0f, 151.5f, 12.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t0 * pcV(AJ_PAUSA_ELENCO)));
  pcDisco(244.0f, 158.0f, 11.0f, PC_C(NV_C_DOCK_ASSISTINDO), (t0 * pcV(AJ_PAUSA_ELENCO)));
  pcIcone("aj_user", 238.0f, 151.5f, 12.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t0 * pcV(AJ_PAUSA_ELENCO)));
  pcDisco(274.0f, 158.0f, 11.0f, PC_C(NV_C_AJ_MARCA_STALKER), (t0 * pcV(AJ_PAUSA_ELENCO)));
  pcIcone("aj_user", 268.0f, 151.5f, 12.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t0 * pcV(AJ_PAUSA_ELENCO)));
  pcRet(t2, 50.0f, 84.0f, 38.0f, 8.0f, PC_C(NV_C_AJ_FOCO_TINTA), ((0.8f * t0) * pcV(AJ_PAUSA_COMENTARIOS)));
  pcTexto((t2 + 8.0f), 56.0f, 60.0f, i18n("Trakt"), 8.5f, PC_C(NV_C_GLASS_FG), (t0 * pcV(AJ_PAUSA_COMENTARIOS)), 700, 0, NULL);
  pcRet((t2 + 8.0f), 69.0f, 66.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), ((0.7f * t0) * pcV(AJ_PAUSA_COMENTARIOS)));
  pcRet((t2 + 8.0f), 77.0f, 48.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), ((0.7f * t0) * pcV(AJ_PAUSA_COMENTARIOS)));
  pcRet(t2, 14.0f, 84.0f, 28.0f, 7.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.7f);
  pcTexto((t2 + 8.0f), 18.5f, 74.0f, "4K · 24 fps", 8.5f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 0, NULL);
  pcRet((t2 + 8.0f), 33.0f, 60.0f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(262.0f, 174.0f, 19.0f, 17.0f, 3.0f, PC_C(NV_C_GOLD), pcMi(0.2f, 1.0f, pcV(AJ_PLR_CLASSIF)));
  pcTexto(262.0f, 177.5f, 19.0f, "14", 9.5f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f, 800, 1, NULL);
  pcRet(20.0f, 182.0f, 220.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.22f);
  pcRet(20.0f, 182.0f, 92.4f, 4.0f, 2.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcDisco(112.4f, 184.0f, 5.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  if (pcFoco(1, AJ_PAUSA_OVERLAY)) {
    pcZ(16.0f, 88.0f, 160.0f, 58.0f, 6.0f);
  }
  if (pcFoco(1, AJ_PAUSA_COMENTARIOS)) {
    pcZ(t2, 50.0f, 84.0f, 38.0f, 8.0f);
  }
  if (pcFoco(1, AJ_PAUSA_NOTAS)) {
    pcZ(168.0f, 116.0f, 72.0f, 20.0f, 6.0f);
  }
  if (pcFoco(1, AJ_PAUSA_ELENCO)) {
    pcZ(172.0f, 146.0f, 114.0f, 24.0f, 12.0f);
  }
  if (pcFoco(1, AJ_PAUSA_AMBIENTE)) {
    pcZ(4.0f, 4.0f, 312.0f, 192.0f, 8.0f);
  }
  if (pcFoco(2, AJ_ESTAT_TAMANHO, AJ_ESTAT_LADO)) {
    pcZ(t2, 14.0f, 84.0f, 28.0f, 7.0f);
  }
  if (pcFoco(1, AJ_PLR_CLASSIF)) {
    pcZ(262.0f, 174.0f, 19.0f, 17.0f, 3.0f);
  }
  if (pcFoco(3, AJ_PLR_FORMATO, AJ_PLR_FORMATO_POS, AJ_PLR_CODEC)) {
    pcZ(20.0f, (t4 != 0.0f ? 14.0f : 146.0f), 98.0f, 16.0f, 8.0f);
  }
}
static void pc_pular(void) {
  int t0 = pcV(AJ_SHOW_SKIP_INTRO) > 0.5f;
  int t1 = pcV(AJ_PULAR_RESUMO) > 0.5f;
  int t2 = pcV(AJ_SHOW_SKIP_RECAP) > 0.5f;
  int t3 = pcV(AJ_PULAR_ABERTURA) > 0.5f;
  int t4 = pcV(AJ_PULAR_CREDITOS) > 0.5f;
  int t5 = pcV(AJ_SHOW_SKIP_CREDITS) > 0.5f;
  int t6 = pcV(AJ_SHOW_SKIP_CENA) > 0.5f;
  pcArte(24.0f, 14.0f, 272.0f, 96.0f, 8.0f, 7, 1.0f, 0);
  pcRet(24.0f, 14.0f, 272.0f, 96.0f, 8.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.35f);
  if (t0) {
    pcRet(196.0f, 82.0f, 90.0f, 20.0f, 10.0f, PC_C(NV_C_GLASS_FG), 1.0f);
    pcTexto(196.0f, 87.0f, 90.0f, i18n("Pular abertura"), 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f, 700, 1, NULL);
  }
  pcRet(24.0f, 140.0f, 272.0f, 8.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.18f);
  pcRet(24.0f, 140.0f, 34.0f, 8.0f, 4.0f, PC_C(NV_C_AJ_MARCA_M3U), 1.0f);
  pcTexto(16.0f, 154.0f, 50.0f, i18n("Resumo"), 9.0f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 1, NULL);
  if (t1) {
    pcTraco("M24 134C28 118 54 118 58 134", PC_C(NV_C_GLASS_FG), 1.8f, 1.0f);
    pcTexto(14.0f, 170.0f, 54.0f, i18n("sozinho"), 8.0f, PC_C(NV_C_GLASS_FG), 0.65f, 500, 1, NULL);
  } else {
    if (t2) {
      pcTexto(14.0f, 170.0f, 54.0f, i18n("com botão"), 8.0f, PC_C(NV_C_GLASS_FG), 0.65f, 500, 1, NULL);
    }
  }
  if (pcFoco(2, AJ_PULAR_RESUMO, AJ_SHOW_SKIP_RECAP)) {
    pcZ(24.0f, 136.0f, 34.0f, 16.0f, 6.0f);
  }
  pcRet(66.0f, 140.0f, 46.0f, 8.0f, 4.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcTexto(58.0f, 154.0f, 62.0f, i18n("Abertura"), 9.0f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 1, NULL);
  if (t3) {
    pcTraco("M66 134C70 118 108 118 112 134", PC_C(NV_C_GLASS_FG), 1.8f, 1.0f);
    pcTexto(56.0f, 170.0f, 66.0f, i18n("sozinho"), 8.0f, PC_C(NV_C_GLASS_FG), 0.65f, 500, 1, NULL);
  } else {
    if (t0) {
      pcTexto(56.0f, 170.0f, 66.0f, i18n("com botão"), 8.0f, PC_C(NV_C_GLASS_FG), 0.65f, 500, 1, NULL);
    }
  }
  if (pcFoco(2, AJ_PULAR_ABERTURA, AJ_SHOW_SKIP_INTRO)) {
    pcZ(66.0f, 136.0f, 46.0f, 16.0f, 6.0f);
  }
  pcRet(246.0f, 140.0f, 50.0f, 8.0f, 4.0f, PC_C(NV_C_AJ_MARCA_STALKER), 1.0f);
  pcTexto(238.0f, 154.0f, 66.0f, i18n("Créditos"), 9.0f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 1, NULL);
  if (t4) {
    pcTraco("M246 134C250 118 292 118 296 134", PC_C(NV_C_GLASS_FG), 1.8f, 1.0f);
    pcTexto(236.0f, 170.0f, 70.0f, i18n("sozinho"), 8.0f, PC_C(NV_C_GLASS_FG), 0.65f, 500, 1, NULL);
  } else {
    if (t5) {
      pcTexto(236.0f, 170.0f, 70.0f, i18n("com botão"), 8.0f, PC_C(NV_C_GLASS_FG), 0.65f, 500, 1, NULL);
    }
  }
  if (pcFoco(2, AJ_PULAR_CREDITOS, AJ_SHOW_SKIP_CREDITS)) {
    pcZ(246.0f, 136.0f, 50.0f, 16.0f, 6.0f);
  }
  if (t6) {
    pcDisco(176.0f, 144.0f, 6.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  } else {
    pcDisco(176.0f, 144.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.4f);
  }
  if (pcFoco(1, AJ_SHOW_SKIP_CENA)) {
    pcZ(168.0f, 136.0f, 16.0f, 16.0f, 8.0f);
  }
}
static void pc_cenas(void) {
  float t0 = pcV(AJ_CAPITULOS);
  int t1 = pcV(AJ_MARCAR_CENA) > 0.5f;
  pcArte(24.0f, 14.0f, 150.0f, 84.0f, 8.0f, 0, 1.0f, 0);
  pcTexto(24.0f, 106.0f, 150.0f, pcJ(2, pcJ(3, "", i18n("Capítulos"), ": "), pcX(AJ_CAPITULOS)), 9.0f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 0, NULL);
  pcRet(24.0f, 150.0f, 272.0f, 6.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.18f);
  pcRet(24.0f, 150.0f, 150.0f, 6.0f, 3.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(55.64f, 146.0f, 2.0f, 14.0f, 1.0f, PC_C(NV_C_GLASS_FG), (t0 != 0.0f ? 0.9f : 0.15f));
  pcTexto(44.64f, 166.0f, 24.0f, "1", 9.0f, PC_C(NV_C_GLASS_FG), (t0 != 0.0f ? 0.7f : 0.15f), 600, 1, NULL);
  pcRet(104.6f, 146.0f, 2.0f, 14.0f, 1.0f, PC_C(NV_C_GLASS_FG), (t0 != 0.0f ? 0.9f : 0.15f));
  pcTexto(93.6f, 166.0f, 24.0f, "2", 9.0f, PC_C(NV_C_GLASS_FG), (t0 != 0.0f ? 0.7f : 0.15f), 600, 1, NULL);
  pcRet(148.12f, 146.0f, 2.0f, 14.0f, 1.0f, PC_C(NV_C_GLASS_FG), (t0 != 0.0f ? 0.9f : 0.15f));
  pcTexto(137.12f, 166.0f, 24.0f, "3", 9.0f, PC_C(NV_C_GLASS_FG), (t0 != 0.0f ? 0.7f : 0.15f), 600, 1, NULL);
  pcRet(207.96f, 146.0f, 2.0f, 14.0f, 1.0f, PC_C(NV_C_GLASS_FG), (t0 != 0.0f ? 0.9f : 0.15f));
  pcTexto(196.96f, 166.0f, 24.0f, "4", 9.0f, PC_C(NV_C_GLASS_FG), (t0 != 0.0f ? 0.7f : 0.15f), 600, 1, NULL);
  pcRet(254.2f, 146.0f, 2.0f, 14.0f, 1.0f, PC_C(NV_C_GLASS_FG), (t0 != 0.0f ? 0.9f : 0.15f));
  pcTexto(243.2f, 166.0f, 24.0f, "5", 9.0f, PC_C(NV_C_GLASS_FG), (t0 != 0.0f ? 0.7f : 0.15f), 600, 1, NULL);
  if (t1) {
    pcArea("M168 128H180V144L174 139L168 144Z", PC_C(NV_C_GOLD), 1.0f);
  } else {
    pcArea("M168 128H180V144L174 139L168 144Z", PC_C(NV_C_GLASS_FG), 0.2f);
  }
  pcRet(186.0f, 14.0f, 110.0f, 84.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((0.05f + (0.1f * pcV(AJ_PERDI))) * 0.42f));
  pcTexto(196.0f, 22.0f, 96.0f, i18n("O que eu perdi?"), 9.5f, PC_C(NV_C_GLASS_FG), pcMi(0.3f, 1.0f, pcV(AJ_PERDI)), 700, 0, NULL);
  pcRet(196.0f, 42.0f, 88.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), ((0.5f * pcV(AJ_PERDI)) + 0.08f));
  pcRet(196.0f, 50.0f, 80.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), ((0.5f * pcV(AJ_PERDI)) + 0.08f));
  pcRet(196.0f, 58.0f, 88.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), ((0.5f * pcV(AJ_PERDI)) + 0.08f));
  pcRet(196.0f, 66.0f, 60.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), ((0.5f * pcV(AJ_PERDI)) + 0.08f));
  if (pcFoco(1, AJ_CAPITULOS)) {
    pcZ(22.0f, 144.0f, 276.0f, 34.0f, 6.0f);
  }
  if (pcFoco(1, AJ_MARCAR_CENA)) {
    pcZ(166.0f, 126.0f, 16.0f, 20.0f, 6.0f);
  }
  if (pcFoco(2, AJ_PERDI, AJ_PERDI_CHAVE)) {
    pcZ(186.0f, 14.0f, 110.0f, 84.0f, 9.0f);
  }
  if (pcFoco(1, AJ_ANIMESKIP_ID)) {
    pcZ(22.0f, 144.0f, 276.0f, 14.0f, 6.0f);
  }
}
static void pc_abertura(void) {
  float t0 = pcV(AJ_ABERTURA_FUNDO);
  float t1 = pcV(AJ_ABERTURA_ESTILO);
  int t2 = pcV(AJ_TELA_ABERTURA) == 1.0f;
  if (t0 != 0.0f) {
    pcArte(0.0f, 0.0f, 320.0f, 200.0f, 0.0f, 0, 1.0f, 0);
  }
  pcRet(0.0f, 0.0f, 320.0f, 200.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t0 == 0.0f ? 1.0f : (t0 == 1.0f ? 0.45f : 0.72f)));
  if (t0 == 2.0f) {
    pcRet(0.0f, 0.0f, 320.0f, 200.0f, 0.0f, PC_C(NV_C_AJ_PECA_8C7F6A), 0.12f);
  }
  pcArte(((t1 != 0.0f ? 90.0f : 160.0f) - 66.0f), ((t1 != 0.0f ? 140.0f : 86.0f) - 10.0f), 132.0f, 20.0f, 0.0f, 9, 1.0f, 1);
  pcAnel((t1 != 0.0f ? 90.0f : 160.0f), ((t1 != 0.0f ? 140.0f : 86.0f) + 38.0f), 11.0f, PC_C(NV_C_GLASS_FG), 2.4f, 0.2f);
  pcTraco(pcD("M%g %gA11 11 0 1 1 %g %g", (double)(t1 != 0.0f ? 90.0f : 160.0f), (double)((t1 != 0.0f ? 140.0f : 86.0f) + 27.0f), (double)(roundf((((t1 != 0.0f ? 90.0f : 160.0f) + -9.4258f) * 100.0f)) / 100.0f), (double)(roundf(((((t1 != 0.0f ? 140.0f : 86.0f) + 38.0f) + 5.6705f) * 100.0f)) / 100.0f)), PC_C(NV_C_GLASS_FG), 2.4f, 1.0f);
  pcTexto(((t1 != 0.0f ? 90.0f : 160.0f) - 60.0f), ((t1 != 0.0f ? 140.0f : 86.0f) + 56.0f), 120.0f, i18n("AIOStreams"), 9.0f, PC_C(NV_C_GLASS_FG), pcMi(0.2f, 0.85f, pcV(AJ_ABERTURA_ADDON)), 500, 1, NULL);
  if (t2) {
    pcDisco(218.0f, 146.0f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 0.9f);
    pcTraco("M215 146L217 148.6L221.4 143.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 0.9f);
    pcTexto(230.0f, 141.0f, 170.0f, i18n("Fonte escolhida"), 9.0f, PC_C(NV_C_GLASS_FG), 1.0f, 500, 0, NULL);
    pcDisco(218.0f, 162.0f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 0.9f);
    pcTraco("M215 162L217 164.6L221.4 159.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 0.9f);
    pcTexto(230.0f, 157.0f, 170.0f, i18n("Conectando"), 9.0f, PC_C(NV_C_GLASS_FG), 1.0f, 500, 0, NULL);
    pcAnel(218.0f, 178.0f, 5.0f, PC_C(NV_C_GLASS_FG), 1.5f, 0.6f);
    pcTexto(230.0f, 173.0f, 170.0f, i18n("Carregando"), 9.0f, PC_C(NV_C_GLASS_FG), 0.5f, 500, 0, NULL);
  }
  if (pcFoco(1, AJ_TELA_ABERTURA)) {
    pcZ(4.0f, 4.0f, 312.0f, 192.0f, 8.0f);
  }
  if (pcFoco(1, AJ_ABERTURA_ADDON)) {
    pcZ(((t1 != 0.0f ? 90.0f : 160.0f) - 34.0f), ((t1 != 0.0f ? 140.0f : 86.0f) + 54.0f), 68.0f, 15.0f, 6.0f);
  }
  if (pcFoco(1, AJ_ABERTURA_FUNDO)) {
    pcZ(4.0f, 4.0f, 312.0f, 192.0f, 8.0f);
  }
  if (pcFoco(1, AJ_ABERTURA_ESTILO)) {
    pcZ(((t1 != 0.0f ? 90.0f : 160.0f) - 68.0f), ((t1 != 0.0f ? 140.0f : 86.0f) - 14.0f), 136.0f, 66.0f, 6.0f);
  }
}
static void pc_fim(void) {
  pcArte(0.0f, 0.0f, 320.0f, 200.0f, 0.0f, 7, 1.0f, 0);
  pcRet(0.0f, 0.0f, 320.0f, 200.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.72f);
  pcRet(24.0f, 26.0f, 50.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcRet(86.0f, 26.0f, 38.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), 0.8f);
  pcRet(24.0f, 42.0f, 46.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcRet(86.0f, 42.0f, 52.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), 0.8f);
  pcRet(24.0f, 58.0f, 42.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcRet(86.0f, 58.0f, 38.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), 0.8f);
  pcRet(24.0f, 74.0f, 38.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcRet(86.0f, 74.0f, 52.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), 0.8f);
  pcRet(24.0f, 90.0f, 34.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcRet(86.0f, 90.0f, 38.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), 0.8f);
  pcRet(178.0f, 22.0f, 118.0f, 96.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((0.05f + (0.12f * pcV(AJ_PROXIMO_AUTO))) * 0.42f));
  pcArte(186.0f, 30.0f, 102.0f, 52.0f, 6.0f, 8, pcMi(0.35f, 1.0f, pcV(AJ_PROXIMO_AUTO)), 0);
  pcTexto(186.0f, 88.0f, 100.0f, i18n("Próximo episódio"), 9.0f, PC_C(NV_C_GLASS_FG), pcMi(0.4f, 1.0f, pcV(AJ_PROXIMO_AUTO)), 700, 0, NULL);
  pcTexto(186.0f, 102.0f, 170.0f, pcJ(2, pcJ(3, "", i18n("em"), " "), pcX(AJ_PROXIMO_CONTAGEM)), 9.0f, PC_C(NV_C_GLASS_FG), pcMi(0.2f, 0.8f, pcV(AJ_PROXIMO_AUTO)), 500, 0, NULL);
  pcRet(24.0f, 158.0f, 132.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), fminf(0.3f, ((0.05f + (0.1f * pcV(AJ_REACAO_CREDITOS))) * 1.3f)));
  pcTexto(34.0f, 138.0f, 64.0f, i18n("O que achou?"), 9.0f, PC_C(NV_C_GLASS_FG), pcMi(0.3f, 1.0f, pcV(AJ_REACAO_CREDITOS)), 600, 0, NULL);
  pcIcone("aj_thumbs-down", 108.0f, 135.0f, 14.0f, PC_C(NV_C_GLASS_FG), pcMi(0.25f, 1.0f, pcV(AJ_REACAO_CREDITOS)));
  pcIcone("aj_thumbs-up", 130.0f, 135.0f, 14.0f, PC_C(NV_C_GLASS_FG), pcMi(0.25f, 1.0f, pcV(AJ_REACAO_CREDITOS)));
  pcRet(178.0f, 158.0f, 118.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), fminf(0.3f, ((0.05f + (0.1f * pcV(AJ_DORMIU))) * 1.3f)));
  pcIcone("aj_moon", 186.0f, 136.0f, 14.0f, PC_C(NV_C_GLASS_FG), pcMi(0.3f, 1.0f, pcV(AJ_DORMIU)));
  pcTexto(206.0f, 138.0f, 84.0f, i18n("Ainda está aí?"), 9.0f, PC_C(NV_C_GLASS_FG), pcMi(0.3f, 1.0f, pcV(AJ_DORMIU)), 600, 0, NULL);
  pcTexto(24.0f, 170.0f, 280.0f, pcJ(2, pcJ(3, "", i18n("Ao sair"), ": "), pcX(AJ_SAIDA_PLAYER)), 9.0f, PC_C(NV_C_GLASS_FG), 0.75f, 500, 0, NULL);
  pcTexto(24.0f, 186.0f, 170.0f, pcJ(2, pcJ(3, "", i18n("Brilho da interface"), ": "), pcX(AJ_BRILHO_PLAYER)), 9.0f, PC_C(NV_C_GLASS_FG), 0.75f, 500, 0, NULL);
  if (pcFoco(1, AJ_PROXIMO_AUTO)) {
    pcZ(178.0f, 22.0f, 118.0f, 96.0f, 9.0f);
  }
  if (pcFoco(1, AJ_PROXIMO_CONTAGEM)) {
    pcZ(184.0f, 100.0f, 60.0f, 14.0f, 6.0f);
  }
  if (pcFoco(1, AJ_REACAO_CREDITOS)) {
    pcZ(24.0f, 128.0f, 132.0f, 30.0f, 9.0f);
  }
  if (pcFoco(1, AJ_DORMIU)) {
    pcZ(178.0f, 128.0f, 118.0f, 30.0f, 9.0f);
  }
  if (pcFoco(1, AJ_SAIDA_PLAYER)) {
    pcZ(22.0f, 168.0f, 270.0f, 13.0f, 6.0f);
  }
  if (pcFoco(2, AJ_BRILHO_PLAYER, AJ_HDR_UI)) {
    pcZ(22.0f, 185.0f, 140.0f, 12.0f, 6.0f);
  }
  if (pcFoco(1, AJ_PROPORCAO_PADRAO)) {
    pcZ(4.0f, 4.0f, 312.0f, 192.0f, 8.0f);
  }
}
static void pc_teclasplayer(void) {
  pcRet(28.0f, -30.0f, 86.0f, 260.0f, 26.0f, PC_C(NV_C_AJ_PECA_26272E), 1.0f);
  pcBorda(28.0f, -30.0f, 86.0f, 260.0f, 26.0f, PC_C(NV_C_GLASS_FG), 1.0f, 0.15f);
  pcAnel(71.0f, 40.0f, 25.0f, PC_C(NV_C_GLASS_FG), 1.5f, 0.35f);
  pcDisco(71.0f, 40.0f, 10.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcTexto(58.0f, 35.5f, 26.0f, i18n("OK"), 9.0f, PC_C(NV_C_GLASS_FG), 0.8f, 700, 1, NULL);
  pcRet(44.0f, 86.0f, 54.0f, 15.0f, 7.5f, PC_C(NV_C_PRESSURE_CRIT), 1.0f);
  pcTraco("M104 93.5H140", PC_C(NV_C_PRESSURE_CRIT), 1.6f, 0.8f);
  pcDisco(140.0f, 93.5f, 2.4f, PC_C(NV_C_PRESSURE_CRIT), 1.0f);
  pcTexto(150.0f, 88.0f, 164.0f, pcX(AJ_COR_PLAYER_VERMELHA), 10.5f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 0, NULL);
  if (pcFoco(1, AJ_COR_PLAYER_VERMELHA)) {
    pcZ(44.0f, 86.0f, 264.0f, 15.0f, 8.0f);
  }
  pcRet(44.0f, 110.0f, 54.0f, 15.0f, 7.5f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  pcTraco("M104 117.5H140", PC_C(NV_C_DOCK_ASSISTINDO), 1.6f, 0.8f);
  pcDisco(140.0f, 117.5f, 2.4f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  pcTexto(150.0f, 112.0f, 164.0f, pcX(AJ_COR_PLAYER_VERDE), 10.5f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 0, NULL);
  if (pcFoco(1, AJ_COR_PLAYER_VERDE)) {
    pcZ(44.0f, 110.0f, 264.0f, 15.0f, 8.0f);
  }
  pcRet(44.0f, 134.0f, 54.0f, 15.0f, 7.5f, PC_C(NV_C_GOLD), 1.0f);
  pcTraco("M104 141.5H140", PC_C(NV_C_GOLD), 1.6f, 0.8f);
  pcDisco(140.0f, 141.5f, 2.4f, PC_C(NV_C_GOLD), 1.0f);
  pcTexto(150.0f, 136.0f, 164.0f, pcX(AJ_COR_PLAYER_AMARELA), 10.5f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 0, NULL);
  if (pcFoco(1, AJ_COR_PLAYER_AMARELA)) {
    pcZ(44.0f, 134.0f, 264.0f, 15.0f, 8.0f);
  }
  pcRet(44.0f, 158.0f, 54.0f, 15.0f, 7.5f, PC_C(NV_C_PROFILE_5), 1.0f);
  pcTraco("M104 165.5H140", PC_C(NV_C_PROFILE_5), 1.6f, 0.8f);
  pcDisco(140.0f, 165.5f, 2.4f, PC_C(NV_C_PROFILE_5), 1.0f);
  pcTexto(150.0f, 160.0f, 164.0f, pcX(AJ_COR_PLAYER_AZUL), 10.5f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 0, NULL);
  if (pcFoco(1, AJ_COR_PLAYER_AZUL)) {
    pcZ(44.0f, 158.0f, 264.0f, 15.0f, 8.0f);
  }
  pcTexto(150.0f, 34.0f, 170.0f, i18n("Durante o vídeo"), 13.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcTexto(150.0f, 54.0f, 170.0f, i18n("cada cor abre um atalho"), 9.5f, PC_C(NV_C_GLASS_FG), 0.65f, 500, 0, NULL);
}
static void pc_teclasguia(void) {
  pcRet(28.0f, -30.0f, 86.0f, 260.0f, 26.0f, PC_C(NV_C_AJ_PECA_26272E), 1.0f);
  pcBorda(28.0f, -30.0f, 86.0f, 260.0f, 26.0f, PC_C(NV_C_GLASS_FG), 1.0f, 0.15f);
  pcAnel(71.0f, 40.0f, 25.0f, PC_C(NV_C_GLASS_FG), 1.5f, 0.35f);
  pcDisco(71.0f, 40.0f, 10.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcTexto(58.0f, 35.5f, 26.0f, i18n("OK"), 9.0f, PC_C(NV_C_GLASS_FG), 0.8f, 700, 1, NULL);
  pcRet(44.0f, 86.0f, 54.0f, 15.0f, 7.5f, PC_C(NV_C_PRESSURE_CRIT), 1.0f);
  pcTraco("M104 93.5H140", PC_C(NV_C_PRESSURE_CRIT), 1.6f, 0.8f);
  pcDisco(140.0f, 93.5f, 2.4f, PC_C(NV_C_PRESSURE_CRIT), 1.0f);
  pcTexto(150.0f, 88.0f, 164.0f, pcX(AJ_COR_GUIA_VERMELHA), 10.5f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 0, NULL);
  if (pcFoco(1, AJ_COR_GUIA_VERMELHA)) {
    pcZ(44.0f, 86.0f, 264.0f, 15.0f, 8.0f);
  }
  pcRet(44.0f, 110.0f, 54.0f, 15.0f, 7.5f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  pcTraco("M104 117.5H140", PC_C(NV_C_DOCK_ASSISTINDO), 1.6f, 0.8f);
  pcDisco(140.0f, 117.5f, 2.4f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  pcTexto(150.0f, 112.0f, 164.0f, pcX(AJ_COR_GUIA_VERDE), 10.5f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 0, NULL);
  if (pcFoco(1, AJ_COR_GUIA_VERDE)) {
    pcZ(44.0f, 110.0f, 264.0f, 15.0f, 8.0f);
  }
  pcRet(44.0f, 134.0f, 54.0f, 15.0f, 7.5f, PC_C(NV_C_GOLD), 1.0f);
  pcTraco("M104 141.5H140", PC_C(NV_C_GOLD), 1.6f, 0.8f);
  pcDisco(140.0f, 141.5f, 2.4f, PC_C(NV_C_GOLD), 1.0f);
  pcTexto(150.0f, 136.0f, 164.0f, pcX(AJ_COR_GUIA_AMARELA), 10.5f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 0, NULL);
  if (pcFoco(1, AJ_COR_GUIA_AMARELA)) {
    pcZ(44.0f, 134.0f, 264.0f, 15.0f, 8.0f);
  }
  pcRet(44.0f, 158.0f, 54.0f, 15.0f, 7.5f, PC_C(NV_C_PROFILE_5), 1.0f);
  pcTraco("M104 165.5H140", PC_C(NV_C_PROFILE_5), 1.6f, 0.8f);
  pcDisco(140.0f, 165.5f, 2.4f, PC_C(NV_C_PROFILE_5), 1.0f);
  pcTexto(150.0f, 160.0f, 164.0f, pcX(AJ_COR_GUIA_AZUL), 10.5f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 0, NULL);
  if (pcFoco(1, AJ_COR_GUIA_AZUL)) {
    pcZ(44.0f, 158.0f, 264.0f, 15.0f, 8.0f);
  }
  pcTexto(150.0f, 34.0f, 170.0f, i18n("Dentro do guia"), 13.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcTexto(150.0f, 54.0f, 170.0f, i18n("cada cor abre um atalho"), 9.5f, PC_C(NV_C_GLASS_FG), 0.65f, 500, 0, NULL);
}
static void pc_miniaturas(void) {
  float t0 = pcMi(0.2f, 1.0f, pcV(AJ_SEEKR_LIGADO));
  int t1 = pcV(AJ_SEEKR_FITA) > 0.5f;
  pcArte(0.0f, 0.0f, 320.0f, 200.0f, 0.0f, 0, 1.0f, 0);
  pcRet(0.0f, 0.0f, 320.0f, 200.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.5f);
  if (t1) {
    pcArte(-14.0f, 84.0f, 56.0f, 32.0f, 4.0f, 8, (0.7f * t0), 0);
    pcArte(50.0f, 84.0f, 56.0f, 32.0f, 4.0f, 6, (0.7f * t0), 0);
    pcArte(214.0f, 84.0f, 56.0f, 32.0f, 4.0f, 7, (0.7f * t0), 0);
    pcArte(278.0f, 84.0f, 56.0f, 32.0f, 4.0f, 12, (0.7f * t0), 0);
  }
  pcArte(108.0f, 66.0f, 104.0f, 59.0f, 6.0f, 0, t0, 0);
  pcBorda(108.0f, 66.0f, 104.0f, 59.0f, 6.0f, PC_C(NV_C_GLASS_FG), 1.8f, t0);
  pcTexto(130.0f, 130.0f, 60.0f, "1:12:40", 10.0f, PC_C(NV_C_GLASS_FG), t0, 700, 1, NULL);
  pcRet(24.0f, 160.0f, 272.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.22f);
  pcRet(24.0f, 160.0f, 136.0f, 4.0f, 2.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcDisco(160.0f, 162.0f, 5.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(24.0f, 20.0f, 170.0f, pcX(AJ_PREVIA_PROVEDOR), 10.0f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 0, NULL);
  pcTexto(170.0f, 20.0f, 126.0f, pcJ(2, pcJ(3, "", i18n("Tamanho"), ": "), pcX(AJ_MINIATURA_RES)), 9.0f, PC_C(NV_C_GLASS_FG), 0.7f, 500, 2, NULL);
  if (pcFoco(1, AJ_SEEKR_LIGADO)) {
    pcZ(108.0f, 66.0f, 104.0f, 59.0f, 6.0f);
  }
  if (pcFoco(1, AJ_SEEKR_FITA)) {
    pcZ(10.0f, 80.0f, 300.0f, 40.0f, 6.0f);
  }
  if (pcFoco(3, AJ_PREVIA_PROVEDOR, AJ_SEEKR_CHAVE, AJ_SEEKR_TESTAR)) {
    pcZ(22.0f, 18.0f, pcPw(pcX(AJ_PREVIA_PROVEDOR)), 15.0f, 6.0f);
  }
  if (pcFoco(1, AJ_MINIATURA_RES)) {
    pcZ(192.0f, 18.0f, 106.0f, 15.0f, 6.0f);
  }
  if (pcFoco(1, AJ_SEEKR_AJUSTE)) {
    pcZ(152.0f, 154.0f, 16.0f, 16.0f, 8.0f);
  }
}
static void pc_openseek(void) {
  pcRet(21.0f, 53.0f, 110.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcArte(24.0f, 56.0f, 104.0f, 58.0f, 5.0f, 0, 1.0f, 0);
  pcRet(60.4f, 122.0f, 31.2f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcTexto(24.0f, 132.0f, 104.0f, i18n("Esta TV"), 10.0f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 1, NULL);
  pcRet(222.0f, 42.0f, 66.0f, 84.0f, 8.0f, PC_C(NV_C_GLASS_FG), 0.12f);
  pcRet(230.0f, 52.0f, 50.0f, 16.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcDisco(238.0f, 60.0f, 2.4f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  pcRet(230.0f, 76.0f, 50.0f, 16.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcDisco(238.0f, 84.0f, 2.4f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  pcRet(230.0f, 100.0f, 50.0f, 16.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcDisco(238.0f, 108.0f, 2.4f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  pcTexto(206.0f, 132.0f, 98.0f, i18n("Seu servidor"), 10.0f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 1, NULL);
  pcTraco("M136 84H214", PC_C(NV_C_GLASS_FG), 1.6f, 0.35f);
  pcDisco((136.0f + (fmodf(pcFase, 1.0f) * 78.0f)), 84.0f, 3.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcDisco((136.0f + (fmodf((0.3333f + pcFase), 1.0f) * 78.0f)), 84.0f, 3.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcDisco((136.0f + (fmodf((0.6667f + pcFase), 1.0f) * 78.0f)), 84.0f, 3.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcIcone("aj_lock", 168.0f, 58.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.8f);
  pcDisco(28.0f, 172.0f, 2.8f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  pcTexto(36.0f, 167.0f, 156.0f, i18n("Biblioteca compartilhada"), 9.0f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 0, NULL);
  if (pcFoco(1, AJ_OPENSEEK_SERVIDOR)) {
    pcZ(222.0f, 42.0f, 66.0f, 84.0f, 8.0f);
  }
  if (pcFoco(1, AJ_OPENSEEK_PAREAR)) {
    pcZ(134.0f, 54.0f, 82.0f, 38.0f, 8.0f);
  }
  if (pcFoco(1, AJ_OPENSEEK_ESTADO)) {
    pcZ(134.0f, 78.0f, 82.0f, 12.0f, 6.0f);
  }
  if (pcFoco(1, AJ_OPENSEEK_COMPART)) {
    pcZ(24.0f, 164.0f, 136.0f, 16.0f, 8.0f);
  }
}
static void pc_acertar(void) {
  pcTexto(24.0f, 14.0f, 170.0f, i18n("Na tela"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 0, NULL);
  pcArte(24.0f, 28.0f, 124.0f, 70.0f, 7.0f, 0, 1.0f, 0);
  pcTexto(172.0f, 14.0f, 170.0f, i18n("Na miniatura"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 0, NULL);
  pcArte(172.0f, 28.0f, 124.0f, 70.0f, 7.0f, 8, 1.0f, 0);
  pcTraco("M152 63H168", PC_C(NV_C_ACCENT), 2.0f, 1.0f);
  pcRet(24.0f, 136.0f, 272.0f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.22f);
  pcRet(23.0f, 129.0f, 2.0f, 17.0f, 1.0f, PC_C(NV_C_GLASS_FG), 0.6f);
  pcTexto(8.0f, 156.0f, 32.0f, "-30", 9.5f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 1, NULL);
  if (pcFoco(1, AJ_OPENSEEK_AJ_M30)) {
    pcZ(10.0f, 126.0f, 28.0f, 42.0f, 6.0f);
  }
  pcRet(68.3f, 129.0f, 2.0f, 17.0f, 1.0f, PC_C(NV_C_GLASS_FG), 0.6f);
  pcTexto(53.3f, 156.0f, 32.0f, "-5", 9.5f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 1, NULL);
  if (pcFoco(1, AJ_OPENSEEK_AJ_M5)) {
    pcZ(55.3f, 126.0f, 28.0f, 42.0f, 6.0f);
  }
  pcRet(113.6f, 129.0f, 2.0f, 17.0f, 1.0f, PC_C(NV_C_GLASS_FG), 0.6f);
  pcTexto(98.6f, 156.0f, 32.0f, "-1", 9.5f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 1, NULL);
  if (pcFoco(1, AJ_OPENSEEK_AJ_M1)) {
    pcZ(100.6f, 126.0f, 28.0f, 42.0f, 6.0f);
  }
  pcRet(158.9f, 124.0f, 2.0f, 27.0f, 1.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcTexto(143.9f, 156.0f, 32.0f, "0", 9.5f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 1, NULL);
  pcRet(204.2f, 129.0f, 2.0f, 17.0f, 1.0f, PC_C(NV_C_GLASS_FG), 0.6f);
  pcTexto(189.2f, 156.0f, 32.0f, "+1", 9.5f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 1, NULL);
  if (pcFoco(1, AJ_OPENSEEK_AJ_P1)) {
    pcZ(191.2f, 126.0f, 28.0f, 42.0f, 6.0f);
  }
  pcRet(249.5f, 129.0f, 2.0f, 17.0f, 1.0f, PC_C(NV_C_GLASS_FG), 0.6f);
  pcTexto(234.5f, 156.0f, 32.0f, "+5", 9.5f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 1, NULL);
  if (pcFoco(1, AJ_OPENSEEK_AJ_P5)) {
    pcZ(236.5f, 126.0f, 28.0f, 42.0f, 6.0f);
  }
  pcRet(294.8f, 129.0f, 2.0f, 17.0f, 1.0f, PC_C(NV_C_GLASS_FG), 0.6f);
  pcTexto(279.8f, 156.0f, 32.0f, "+30", 9.5f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 1, NULL);
  if (pcFoco(1, AJ_OPENSEEK_AJ_P30)) {
    pcZ(281.8f, 126.0f, 28.0f, 42.0f, 6.0f);
  }
  pcTexto(24.0f, 178.0f, 170.0f, i18n("mais cedo"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 0, NULL);
  pcTexto(196.0f, 178.0f, 100.0f, i18n("mais tarde"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 2, NULL);
  if (pcFoco(1, AJ_OPENSEEK_DESFAZER)) {
    pcZ(147.0f, 120.0f, 26.0f, 48.0f, 6.0f);
  }
  if (pcFoco(1, AJ_OPENSEEK_REJEITAR)) {
    pcZ(172.0f, 28.0f, 124.0f, 70.0f, 7.0f);
  }
}
static void pc_somtv(void) {
  int t1 = pcV(AJ_ANDROID_ESTEREO) > 0.5f;
  float t2 = (t1 ? 0.0f : 1.0f);
  float t3 = (t1 ? 1.0f : 1.0f);
  float t4 = pcV(AJ_MODO_NOITE);
  float t5 = (t4 != 0.0f ? pcMi(4.0f, 9.0f, (t4 * 0.45f)) : 4.0f);
  float t6 = (t4 != 0.0f ? pcMi(21.0334f, 9.0f, (t4 * 0.45f)) : 21.0334f);
  float t7 = (t4 != 0.0f ? pcMi(15.0134f, 9.0f, (t4 * 0.45f)) : 15.0134f);
  float t8 = (t4 != 0.0f ? pcMi(13.9123f, 9.0f, (t4 * 0.45f)) : 13.9123f);
  float t9 = (t4 != 0.0f ? pcMi(21.4226f, 9.0f, (t4 * 0.45f)) : 21.4226f);
  float t10 = (t4 != 0.0f ? pcMi(5.3527f, 9.0f, (t4 * 0.45f)) : 5.3527f);
  float t11 = (t4 != 0.0f ? pcMi(20.5479f, 9.0f, (t4 * 0.45f)) : 20.5479f);
  float t12 = (t4 != 0.0f ? pcMi(16.0523f, 9.0f, (t4 * 0.45f)) : 16.0523f);
  float t13 = (t4 != 0.0f ? pcMi(12.7552f, 9.0f, (t4 * 0.45f)) : 12.7552f);
  float t14 = (t4 != 0.0f ? pcMi(21.7132f, 9.0f, (t4 * 0.45f)) : 21.7132f);
  float t15 = (t4 != 0.0f ? pcMi(6.6978f, 9.0f, (t4 * 0.45f)) : 6.6978f);
  float t16 = (t4 != 0.0f ? pcMi(19.9688f, 9.0f, (t4 * 0.45f)) : 19.9688f);
  float t17 = (t4 != 0.0f ? pcMi(17.0229f, 9.0f, (t4 * 0.45f)) : 17.0229f);
  float t18 = (t4 != 0.0f ? pcMi(11.5485f, 9.0f, (t4 * 0.45f)) : 11.5485f);
  float t19 = (t4 != 0.0f ? pcMi(21.9036f, 9.0f, (t4 * 0.45f)) : 21.9036f);
  float t20 = (t4 != 0.0f ? pcMi(8.0276f, 9.0f, (t4 * 0.45f)) : 8.0276f);
  pcRet(80.0f, 20.0f, 160.0f, 112.0f, 12.0f, PC_C(NV_C_GLASS_FG), 0.06f);
  pcRet(126.0f, 24.0f, 68.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.7f);
  pcDisco(160.0f, 44.0f, 8.0f, (t2 != 0.0f ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (t2 != 0.0f ? 1.0f : 0.14f));
  if (t2 != 0.0f) {
    pcAnel(160.0f, 44.0f, (12.0f + (2.0f * pcSen(pcFase, 0.0f))), PC_C(NV_C_AJ_MARCA_XTREAM), 1.2f, 0.4f);
  }
  pcDisco(112.0f, 52.0f, 8.0f, (t3 != 0.0f ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (t3 != 0.0f ? 1.0f : 0.14f));
  if (t3 != 0.0f) {
    pcAnel(112.0f, 52.0f, (12.0f + (2.0f * pcSen(pcFase, 0.2f))), PC_C(NV_C_AJ_MARCA_XTREAM), 1.2f, 0.4f);
  }
  pcDisco(208.0f, 52.0f, 8.0f, (t3 != 0.0f ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (t3 != 0.0f ? 1.0f : 0.14f));
  if (t3 != 0.0f) {
    pcAnel(208.0f, 52.0f, (12.0f + (2.0f * pcSen(pcFase, 0.4f))), PC_C(NV_C_AJ_MARCA_XTREAM), 1.2f, 0.4f);
  }
  pcDisco(96.0f, 112.0f, 8.0f, (t2 != 0.0f ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (t2 != 0.0f ? 1.0f : 0.14f));
  if (t2 != 0.0f) {
    pcAnel(96.0f, 112.0f, (12.0f + (2.0f * pcSen(pcFase, 0.6f))), PC_C(NV_C_AJ_MARCA_XTREAM), 1.2f, 0.4f);
  }
  pcDisco(224.0f, 112.0f, 8.0f, (t2 != 0.0f ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (t2 != 0.0f ? 1.0f : 0.14f));
  if (t2 != 0.0f) {
    pcAnel(224.0f, 112.0f, (12.0f + (2.0f * pcSen(pcFase, 0.8f))), PC_C(NV_C_AJ_MARCA_XTREAM), 1.2f, 0.4f);
  }
  pcIcone("aj_sofa", 149.0f, 92.0f, 22.0f, PC_C(NV_C_GLASS_FG), 0.9f);
  pcTexto(24.0f, 146.0f, 60.0f, i18n("DTS vira"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 0, NULL);
  pcTexto(24.0f, 159.0f, 130.0f, pcX(AJ_DTS_AC3), 11.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcTexto(172.0f, 146.0f, 124.0f, pcJ(2, pcJ(3, "", i18n("Modo noite"), ": "), pcX(AJ_MODO_NOITE)), 9.0f, PC_C(NV_C_GLASS_FG), 0.7f, 500, 0, NULL);
  pcRet(172.0f, (184.0f - (t5 / 2.0f)), 4.0f, fmaxf(0.0f, t5), 2.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(179.8f, (184.0f - (t6 / 2.0f)), 4.0f, fmaxf(0.0f, t6), 2.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(187.6f, (184.0f - (t7 / 2.0f)), 4.0f, fmaxf(0.0f, t7), 2.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(195.4f, (184.0f - (t8 / 2.0f)), 4.0f, fmaxf(0.0f, t8), 2.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(203.2f, (184.0f - (t9 / 2.0f)), 4.0f, fmaxf(0.0f, t9), 2.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(211.0f, (184.0f - (t10 / 2.0f)), 4.0f, fmaxf(0.0f, t10), 2.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(218.8f, (184.0f - (t11 / 2.0f)), 4.0f, fmaxf(0.0f, t11), 2.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(226.6f, (184.0f - (t12 / 2.0f)), 4.0f, fmaxf(0.0f, t12), 2.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(234.4f, (184.0f - (t13 / 2.0f)), 4.0f, fmaxf(0.0f, t13), 2.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(242.2f, (184.0f - (t14 / 2.0f)), 4.0f, fmaxf(0.0f, t14), 2.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(250.0f, (184.0f - (t15 / 2.0f)), 4.0f, fmaxf(0.0f, t15), 2.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(257.8f, (184.0f - (t16 / 2.0f)), 4.0f, fmaxf(0.0f, t16), 2.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(265.6f, (184.0f - (t17 / 2.0f)), 4.0f, fmaxf(0.0f, t17), 2.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(273.4f, (184.0f - (t18 / 2.0f)), 4.0f, fmaxf(0.0f, t18), 2.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(281.2f, (184.0f - (t19 / 2.0f)), 4.0f, fmaxf(0.0f, t19), 2.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(289.0f, (184.0f - (t20 / 2.0f)), 4.0f, fmaxf(0.0f, t20), 2.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  if (pcFoco(2, AJ_DTS_AC3, AJ_DV_AUDIO)) {
    pcZ(22.0f, 144.0f, 132.0f, 32.0f, 6.0f);
  }
  if (pcFoco(1, AJ_MODO_NOITE)) {
    pcZ(170.0f, 144.0f, 128.0f, 52.0f, 6.0f);
  }
  if (pcFoco(1, AJ_ANDROID_ESTEREO)) {
    pcZ(80.0f, 20.0f, 160.0f, 112.0f, 12.0f);
  }
}
static void pc_outroaudio(void) {
  float t0 = pcV(AJ_EXT_AUDIO);
  int t1 = pcV(AJ_EXT_AUDIO_AUTO) > 0.5f;
  float t2 = (t1 ? 0.0f : 16.0f);
  int t3 = pcV(AJ_EXT_AUDIO_SERIE) > 0.5f;
  int t4 = pcV(AJ_EXT_AUDIO_SEGUIR) > 0.5f;
  pcTexto(24.0f, 14.0f, 170.0f, i18n("Imagem"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 0, NULL);
  pcArte(24.0f, 28.0f, 52.0f, 30.0f, 4.0f, 0, 1.0f, 0);
  pcArte(79.0f, 28.0f, 52.0f, 30.0f, 4.0f, 8, 1.0f, 0);
  pcArte(134.0f, 28.0f, 52.0f, 30.0f, 4.0f, 6, 1.0f, 0);
  pcArte(189.0f, 28.0f, 52.0f, 30.0f, 4.0f, 7, 1.0f, 0);
  pcArte(244.0f, 28.0f, 52.0f, 30.0f, 4.0f, 12, 1.0f, 0);
  pcTexto(24.0f, 70.0f, 170.0f, i18n("Áudio de outro arquivo"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 0, NULL);
  pcRet(24.0f, 84.0f, 272.0f, 30.0f, 6.0f, PC_C(NV_C_GLASS_FG), 0.06f);
  pcRet((26.0f + t2), 97.5f, 3.0f, 3.0f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((31.6f + t2), 89.9615f, 3.0f, 18.077f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((37.2f + t2), 88.4252f, 3.0f, 21.1496f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((42.8f + t2), 92.8814f, 3.0f, 12.2372f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((48.4f + t2), 97.2673f, 3.0f, 3.4654f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((54.0f + t2), 96.9111f, 3.0f, 4.1777f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((59.6f + t2), 95.0104f, 3.0f, 7.9793f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((65.2f + t2), 93.9944f, 3.0f, 10.0112f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((70.8f + t2), 96.5546f, 3.0f, 4.8907f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((76.4f + t2), 89.6071f, 3.0f, 18.7857f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((82.0f + t2), 86.726f, 3.0f, 24.5481f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((87.6f + t2), 91.1465f, 3.0f, 15.7071f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((93.2f + t2), 95.7804f, 3.0f, 6.4392f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((98.8f + t2), 90.8896f, 3.0f, 16.2208f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((104.4f + t2), 92.2194f, 3.0f, 13.5612f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((110.0f + t2), 96.2558f, 3.0f, 5.4884f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((115.6f + t2), 97.2772f, 3.0f, 3.4457f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((121.2f + t2), 93.9278f, 3.0f, 10.1444f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((126.8f + t2), 90.7581f, 3.0f, 16.4837f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((132.4f + t2), 93.034f, 3.0f, 11.9321f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((138.0f + t2), 94.4592f, 3.0f, 9.0816f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((143.6f + t2), 87.7381f, 3.0f, 22.5237f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((149.2f + t2), 87.5821f, 3.0f, 22.8357f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((154.8f + t2), 93.6007f, 3.0f, 10.7987f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((160.4f + t2), 95.2026f, 3.0f, 7.5948f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((166.0f + t2), 94.019f, 3.0f, 9.9621f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((171.6f + t2), 96.9488f, 3.0f, 4.1025f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((177.2f + t2), 96.4786f, 3.0f, 5.0427f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((182.8f + t2), 95.2291f, 3.0f, 7.5418f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((188.4f + t2), 89.7984f, 3.0f, 18.4031f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((194.0f + t2), 88.4239f, 3.0f, 21.1522f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((199.6f + t2), 93.9349f, 3.0f, 10.1301f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((205.2f + t2), 92.621f, 3.0f, 12.758f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((210.8f + t2), 88.166f, 3.0f, 21.6679f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((216.4f + t2), 90.5916f, 3.0f, 16.8168f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((222.0f + t2), 96.0829f, 3.0f, 5.8342f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((227.6f + t2), 96.4274f, 3.0f, 5.1453f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((233.2f + t2), 96.3877f, 3.0f, 5.2246f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((238.8f + t2), 93.821f, 3.0f, 10.358f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((244.4f + t2), 95.9738f, 3.0f, 6.0525f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((250.0f + t2), 92.3814f, 3.0f, 13.2371f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((255.6f + t2), 87.0724f, 3.0f, 23.8552f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((261.2f + t2), 88.5097f, 3.0f, 20.9807f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((266.8f + t2), 95.8696f, 3.0f, 6.2608f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((272.4f + t2), 92.1884f, 3.0f, 13.6232f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((278.0f + t2), 91.0097f, 3.0f, 15.9807f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.18f, 0.95f, t0));
  pcRet((283.6f + t2), 94.6515f, 3.0f, 8.697f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (pcMi(0.18f, 0.95f, t0) * (t2 != 0.0f ? 0.0f : 1.0f)));
  pcRet((289.2f + t2), 97.4596f, 3.0f, 3.0809f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (pcMi(0.18f, 0.95f, t0) * (t2 != 0.0f ? 0.0f : 1.0f)));
  pcRet(132.0f, 22.0f, 2.0f, 100.0f, 1.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcTexto(140.0f, 120.0f, 120.0f, (t2 != 0.0f ? i18n("fora de sincronia") : i18n("em sincronia")), 9.0f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 0, NULL);
  if (t3) {
    pcDisco(28.0f, 154.0f, 2.8f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  } else {
    pcAnel(28.0f, 154.0f, 2.4f, PC_C(NV_C_GLASS_FG), 1.2f, 0.5f);
  }
  pcTexto(36.0f, 149.0f, 121.0f, i18n("Vale para a série"), 9.0f, PC_C(NV_C_GLASS_FG), (t3 ? 1.0f : 0.5f), (int)(t3 ? 600.0f : 500.0f), 0, NULL);
  if (t4) {
    pcDisco(132.0f, 154.0f, 2.8f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  } else {
    pcAnel(132.0f, 154.0f, 2.4f, PC_C(NV_C_GLASS_FG), 1.2f, 0.5f);
  }
  pcTexto(140.0f, 149.0f, 101.0f, i18n("Seguir sempre"), 9.0f, PC_C(NV_C_GLASS_FG), (t4 ? 1.0f : 0.5f), (int)(t4 ? 600.0f : 500.0f), 0, NULL);
  pcTexto(24.0f, 176.0f, 270.0f, pcJ(4, pcJ(3, "", i18n("Passo"), " "), pcX(AJ_EXT_AUDIO_PASSO), " · ", pcX(AJ_EXT_AUDIO_MODO)), 9.0f, PC_C(NV_C_GLASS_FG), 0.7f, 500, 0, NULL);
  if (pcFoco(1, AJ_EXT_AUDIO)) {
    pcZ(24.0f, 84.0f, 272.0f, 30.0f, 6.0f);
  }
  if (pcFoco(2, AJ_EXT_AUDIO_AUTO, AJ_EXT_AUDIO_AVISO)) {
    pcZ(126.0f, 20.0f, 96.0f, 114.0f, 6.0f);
  }
  if (pcFoco(1, AJ_EXT_AUDIO_SERIE)) {
    pcZ(24.0f, 146.0f, 101.0f, 16.0f, 8.0f);
  }
  if (pcFoco(1, AJ_EXT_AUDIO_SEGUIR)) {
    pcZ(128.0f, 146.0f, 81.0f, 16.0f, 8.0f);
  }
  if (pcFoco(6, AJ_EXT_AUDIO_PASSO, AJ_EXT_AUDIO_MODO, AJ_EXT_AUDIO_CACHE, AJ_EXT_AUDIO_GRANDE, AJ_EXT_AUDIO_COPIAS, AJ_EXT_AUDIO_ORDEM)) {
    pcZ(22.0f, 174.0f, 190.0f, 14.0f, 6.0f);
  }
}
static void pc_imagemtv(void) {
  int t0 = pcV(AJ_BARRAS_PRETAS) > 0.5f;
  pcRet(21.0f, 15.0f, 278.0f, 122.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcArte(24.0f, 18.0f, 272.0f, 116.0f, 5.0f, 0, 1.0f, 0);
  pcRet(24.0f, 18.0f, 136.0f, 116.0f, 5.0f, PC_C(NV_C_AJ_PECA_85878E), 0.55f);
  pcRet(159.0f, 18.0f, 2.0f, 116.0f, 1.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(30.0f, 23.0f, 62.0f, 16.0f, 8.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.65f);
  pcRet(228.0f, 23.0f, 62.0f, 16.0f, 8.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.65f);
  pcTexto(30.0f, 26.5f, 62.0f, i18n("Sem ajuste"), 8.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcTexto(228.0f, 26.5f, 62.0f, i18n("Com ajuste"), 8.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  if (t0) {
    pcRet(24.0f, 18.0f, 272.0f, 12.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f);
    pcRet(24.0f, 122.0f, 272.0f, 12.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f);
  }
  pcTexto(24.0f, 150.0f, 170.0f, i18n("Quadros do filme"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 0, NULL);
  pcRet(24.0f, 166.0f, 5.0f, 14.0f, 1.5f, (pcV(AJ_AFR) != 0.0f ? PC_C(NV_C_DOCK_ASSISTINDO) : PC_C(NV_C_GLASS_FG)), 0.8f);
  pcRet((35.4f + (pcV(AJ_AFR) != 0.0f ? 0.0f : 2.4f)), 166.0f, 5.0f, 14.0f, 1.5f, (pcV(AJ_AFR) != 0.0f ? PC_C(NV_C_DOCK_ASSISTINDO) : PC_C(NV_C_GLASS_FG)), 0.8f);
  pcRet((46.8f + (pcV(AJ_AFR) != 0.0f ? 0.0f : 4.8f)), 166.0f, 5.0f, 14.0f, 1.5f, (pcV(AJ_AFR) != 0.0f ? PC_C(NV_C_DOCK_ASSISTINDO) : PC_C(NV_C_GLASS_FG)), 0.8f);
  pcRet(58.2f, 166.0f, 5.0f, 14.0f, 1.5f, (pcV(AJ_AFR) != 0.0f ? PC_C(NV_C_DOCK_ASSISTINDO) : PC_C(NV_C_GLASS_FG)), 0.8f);
  pcRet((69.6f + (pcV(AJ_AFR) != 0.0f ? 0.0f : 2.4f)), 166.0f, 5.0f, 14.0f, 1.5f, (pcV(AJ_AFR) != 0.0f ? PC_C(NV_C_DOCK_ASSISTINDO) : PC_C(NV_C_GLASS_FG)), 0.8f);
  pcRet((81.0f + (pcV(AJ_AFR) != 0.0f ? 0.0f : 4.8f)), 166.0f, 5.0f, 14.0f, 1.5f, (pcV(AJ_AFR) != 0.0f ? PC_C(NV_C_DOCK_ASSISTINDO) : PC_C(NV_C_GLASS_FG)), 0.8f);
  pcRet(92.4f, 166.0f, 5.0f, 14.0f, 1.5f, (pcV(AJ_AFR) != 0.0f ? PC_C(NV_C_DOCK_ASSISTINDO) : PC_C(NV_C_GLASS_FG)), 0.8f);
  pcRet((103.8f + (pcV(AJ_AFR) != 0.0f ? 0.0f : 2.4f)), 166.0f, 5.0f, 14.0f, 1.5f, (pcV(AJ_AFR) != 0.0f ? PC_C(NV_C_DOCK_ASSISTINDO) : PC_C(NV_C_GLASS_FG)), 0.8f);
  pcRet((115.2f + (pcV(AJ_AFR) != 0.0f ? 0.0f : 4.8f)), 166.0f, 5.0f, 14.0f, 1.5f, (pcV(AJ_AFR) != 0.0f ? PC_C(NV_C_DOCK_ASSISTINDO) : PC_C(NV_C_GLASS_FG)), 0.8f);
  pcRet(126.6f, 166.0f, 5.0f, 14.0f, 1.5f, (pcV(AJ_AFR) != 0.0f ? PC_C(NV_C_DOCK_ASSISTINDO) : PC_C(NV_C_GLASS_FG)), 0.8f);
  pcRet((138.0f + (pcV(AJ_AFR) != 0.0f ? 0.0f : 2.4f)), 166.0f, 5.0f, 14.0f, 1.5f, (pcV(AJ_AFR) != 0.0f ? PC_C(NV_C_DOCK_ASSISTINDO) : PC_C(NV_C_GLASS_FG)), 0.8f);
  pcRet((149.4f + (pcV(AJ_AFR) != 0.0f ? 0.0f : 4.8f)), 166.0f, 5.0f, 14.0f, 1.5f, (pcV(AJ_AFR) != 0.0f ? PC_C(NV_C_DOCK_ASSISTINDO) : PC_C(NV_C_GLASS_FG)), 0.8f);
  pcRet(160.8f, 166.0f, 5.0f, 14.0f, 1.5f, (pcV(AJ_AFR) != 0.0f ? PC_C(NV_C_DOCK_ASSISTINDO) : PC_C(NV_C_GLASS_FG)), 0.8f);
  pcRet((172.2f + (pcV(AJ_AFR) != 0.0f ? 0.0f : 2.4f)), 166.0f, 5.0f, 14.0f, 1.5f, (pcV(AJ_AFR) != 0.0f ? PC_C(NV_C_DOCK_ASSISTINDO) : PC_C(NV_C_GLASS_FG)), 0.8f);
  pcRet((183.6f + (pcV(AJ_AFR) != 0.0f ? 0.0f : 4.8f)), 166.0f, 5.0f, 14.0f, 1.5f, (pcV(AJ_AFR) != 0.0f ? PC_C(NV_C_DOCK_ASSISTINDO) : PC_C(NV_C_GLASS_FG)), 0.8f);
  pcRet(195.0f, 166.0f, 5.0f, 14.0f, 1.5f, (pcV(AJ_AFR) != 0.0f ? PC_C(NV_C_DOCK_ASSISTINDO) : PC_C(NV_C_GLASS_FG)), 0.8f);
  pcRet((206.4f + (pcV(AJ_AFR) != 0.0f ? 0.0f : 2.4f)), 166.0f, 5.0f, 14.0f, 1.5f, (pcV(AJ_AFR) != 0.0f ? PC_C(NV_C_DOCK_ASSISTINDO) : PC_C(NV_C_GLASS_FG)), 0.8f);
  pcRet((217.8f + (pcV(AJ_AFR) != 0.0f ? 0.0f : 4.8f)), 166.0f, 5.0f, 14.0f, 1.5f, (pcV(AJ_AFR) != 0.0f ? PC_C(NV_C_DOCK_ASSISTINDO) : PC_C(NV_C_GLASS_FG)), 0.8f);
  pcRet(229.2f, 166.0f, 5.0f, 14.0f, 1.5f, (pcV(AJ_AFR) != 0.0f ? PC_C(NV_C_DOCK_ASSISTINDO) : PC_C(NV_C_GLASS_FG)), 0.8f);
  pcRet((240.6f + (pcV(AJ_AFR) != 0.0f ? 0.0f : 2.4f)), 166.0f, 5.0f, 14.0f, 1.5f, (pcV(AJ_AFR) != 0.0f ? PC_C(NV_C_DOCK_ASSISTINDO) : PC_C(NV_C_GLASS_FG)), 0.8f);
  pcRet((252.0f + (pcV(AJ_AFR) != 0.0f ? 0.0f : 4.8f)), 166.0f, 5.0f, 14.0f, 1.5f, (pcV(AJ_AFR) != 0.0f ? PC_C(NV_C_DOCK_ASSISTINDO) : PC_C(NV_C_GLASS_FG)), 0.8f);
  pcRet(263.4f, 166.0f, 5.0f, 14.0f, 1.5f, (pcV(AJ_AFR) != 0.0f ? PC_C(NV_C_DOCK_ASSISTINDO) : PC_C(NV_C_GLASS_FG)), 0.8f);
  pcRet((274.8f + (pcV(AJ_AFR) != 0.0f ? 0.0f : 2.4f)), 166.0f, 5.0f, 14.0f, 1.5f, (pcV(AJ_AFR) != 0.0f ? PC_C(NV_C_DOCK_ASSISTINDO) : PC_C(NV_C_GLASS_FG)), 0.8f);
  pcRet((286.2f + (pcV(AJ_AFR) != 0.0f ? 0.0f : 4.8f)), 166.0f, 5.0f, 14.0f, 1.5f, (pcV(AJ_AFR) != 0.0f ? PC_C(NV_C_DOCK_ASSISTINDO) : PC_C(NV_C_GLASS_FG)), 0.8f);
  pcTexto(170.0f, 150.0f, 126.0f, (pcV(AJ_AFR) != 0.0f ? i18n("ritmo regular") : i18n("ritmo irregular")), 9.0f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 2, NULL);
  if (pcFoco(6, AJ_HDR10P_STRIP, AJ_DV_MKV, AJ_DV7, AJ_DV7_MAPPING, AJ_MP4_BD_TEST, AJ_TUNNELING)) {
    pcZ(162.0f, 18.0f, 134.0f, 116.0f, 5.0f);
  }
  if (pcFoco(1, AJ_BARRAS_PRETAS)) {
    pcZ(24.0f, 18.0f, 272.0f, 116.0f, 5.0f);
  }
  if (pcFoco(1, AJ_AFR)) {
    pcZ(22.0f, 148.0f, 276.0f, 34.0f, 6.0f);
  }
}
static void pc_memoria(void) {
  int t0 = 8.0f < (8.0f + (7.0f * pcV(AJ_MANTER_VIDEO)));
  int t1 = pcV(AJ_MANTER_VIDEO) > 0.5f;
  int t2 = 9.0f < (8.0f + (7.0f * pcV(AJ_MANTER_VIDEO)));
  int t3 = 10.0f < (8.0f + (7.0f * pcV(AJ_MANTER_VIDEO)));
  int t4 = 11.0f < (8.0f + (7.0f * pcV(AJ_MANTER_VIDEO)));
  int t5 = 12.0f < (8.0f + (7.0f * pcV(AJ_MANTER_VIDEO)));
  int t6 = 13.0f < (8.0f + (7.0f * pcV(AJ_MANTER_VIDEO)));
  int t7 = 14.0f < (8.0f + (7.0f * pcV(AJ_MANTER_VIDEO)));
  int t8 = 15.0f < (8.0f + (7.0f * pcV(AJ_MANTER_VIDEO)));
  int t9 = 16.0f < (8.0f + (7.0f * pcV(AJ_MANTER_VIDEO)));
  int t10 = 17.0f < (8.0f + (7.0f * pcV(AJ_MANTER_VIDEO)));
  int t11 = 18.0f < (8.0f + (7.0f * pcV(AJ_MANTER_VIDEO)));
  int t12 = 19.0f < (8.0f + (7.0f * pcV(AJ_MANTER_VIDEO)));
  int t13 = 20.0f < (8.0f + (7.0f * pcV(AJ_MANTER_VIDEO)));
  int t14 = 21.0f < (8.0f + (7.0f * pcV(AJ_MANTER_VIDEO)));
  int t15 = 22.0f < (8.0f + (7.0f * pcV(AJ_MANTER_VIDEO)));
  int t16 = 23.0f < (8.0f + (7.0f * pcV(AJ_MANTER_VIDEO)));
  pcRet(24.0f, 40.0f, 272.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.22f);
  pcRet(24.0f, 40.0f, 103.36f, 4.0f, 2.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcDisco(127.36f, 42.0f, 5.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(127.36f, 40.0f, 92.48f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcTexto(24.0f, 16.0f, 170.0f, i18n("Assistido"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 0, NULL);
  pcTexto(140.0f, 16.0f, 170.0f, i18n("Já baixado"), 9.0f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 0, NULL);
  pcTexto(120.0f, 54.0f, 120.0f, pcJ(2, pcJ(3, "", i18n("Buffer"), ": "), pcX(AJ_BUFFER)), 9.0f, PC_C(NV_C_GLASS_FG), 0.8f, 500, 0, NULL);
  pcTexto(24.0f, 86.0f, 170.0f, i18n("Memória da TV"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 0, NULL);
  pcRet(24.0f, 102.0f, 19.0f, 21.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(47.0f, 102.0f, 19.0f, 21.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(70.0f, 102.0f, 19.0f, 21.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(93.0f, 102.0f, 19.0f, 21.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(116.0f, 102.0f, 19.0f, 21.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(139.0f, 102.0f, 19.0f, 21.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(162.0f, 102.0f, 19.0f, 21.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(185.0f, 102.0f, 19.0f, 21.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(208.0f, 102.0f, 19.0f, 21.0f, 4.0f, (t0 ? PC_C(NV_C_ACCENT) : PC_C(NV_C_AJ_MARCA_XTREAM)), (t1 ? 0.95f : 0.75f));
  pcRet(231.0f, 102.0f, 19.0f, 21.0f, 4.0f, (t2 ? PC_C(NV_C_ACCENT) : PC_C(NV_C_AJ_MARCA_XTREAM)), (t1 ? 0.95f : 0.75f));
  pcRet(254.0f, 102.0f, 19.0f, 21.0f, 4.0f, (t3 ? PC_C(NV_C_ACCENT) : PC_C(NV_C_AJ_MARCA_XTREAM)), (t1 ? 0.95f : 0.75f));
  pcRet(277.0f, 102.0f, 19.0f, 21.0f, 4.0f, (t4 ? PC_C(NV_C_ACCENT) : PC_C(NV_C_AJ_MARCA_XTREAM)), (t1 ? 0.95f : 0.75f));
  pcRet(24.0f, 127.0f, 19.0f, 21.0f, 4.0f, (t5 ? PC_C(NV_C_ACCENT) : PC_C(NV_C_AJ_MARCA_XTREAM)), (t1 ? 0.95f : 0.75f));
  pcRet(47.0f, 127.0f, 19.0f, 21.0f, 4.0f, (t6 ? PC_C(NV_C_ACCENT) : PC_C(NV_C_AJ_MARCA_XTREAM)), (t1 ? 0.95f : 0.75f));
  pcRet(70.0f, 127.0f, 19.0f, 21.0f, 4.0f, (t7 ? PC_C(NV_C_ACCENT) : PC_C(NV_C_AJ_MARCA_XTREAM)), (t1 ? 0.95f : 0.75f));
  pcRet(93.0f, 127.0f, 19.0f, 21.0f, 4.0f, (t8 ? PC_C(NV_C_ACCENT) : PC_C(NV_C_AJ_MARCA_XTREAM)), 0.75f);
  pcRet(116.0f, 127.0f, 19.0f, 21.0f, 4.0f, (t9 ? PC_C(NV_C_ACCENT) : PC_C(NV_C_AJ_MARCA_XTREAM)), 0.75f);
  pcRet(139.0f, 127.0f, 19.0f, 21.0f, 4.0f, (t10 ? PC_C(NV_C_ACCENT) : PC_C(NV_C_AJ_MARCA_XTREAM)), 0.75f);
  pcRet(162.0f, 127.0f, 19.0f, 21.0f, 4.0f, (t11 ? PC_C(NV_C_ACCENT) : PC_C(NV_C_GLASS_FG)), 0.1f);
  pcRet(185.0f, 127.0f, 19.0f, 21.0f, 4.0f, (t12 ? PC_C(NV_C_ACCENT) : PC_C(NV_C_GLASS_FG)), 0.1f);
  pcRet(208.0f, 127.0f, 19.0f, 21.0f, 4.0f, (t13 ? PC_C(NV_C_ACCENT) : PC_C(NV_C_GLASS_FG)), 0.1f);
  pcRet(231.0f, 127.0f, 19.0f, 21.0f, 4.0f, (t14 ? PC_C(NV_C_ACCENT) : PC_C(NV_C_GLASS_FG)), 0.1f);
  pcRet(254.0f, 127.0f, 19.0f, 21.0f, 4.0f, (t15 ? PC_C(NV_C_ACCENT) : PC_C(NV_C_GLASS_FG)), 0.1f);
  pcRet(277.0f, 127.0f, 19.0f, 21.0f, 4.0f, (t16 ? PC_C(NV_C_ACCENT) : PC_C(NV_C_GLASS_FG)), 0.1f);
  pcDisco(28.0f, 166.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcTexto(36.0f, 161.5f, 146.0f, i18n("App"), 9.0f, PC_C(NV_C_GLASS_FG), 0.85f, 500, 0, NULL);
  pcDisco(72.0f, 166.0f, 4.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcTexto(80.0f, 161.5f, 146.0f, pcJ(2, pcJ(3, "", i18n("Vídeo pronto"), " · "), pcX(AJ_MANTER_PRAZO)), 9.0f, PC_C(NV_C_GLASS_FG), 0.85f, 500, 0, NULL);
  pcDisco(228.0f, 166.0f, 4.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.8f);
  pcTexto(236.0f, 161.5f, 146.0f, i18n("Buffer"), 9.0f, PC_C(NV_C_GLASS_FG), 0.85f, 500, 0, NULL);
  if (pcFoco(6, AJ_BUFFER, AJ_CACHE_SEEK, AJ_BUFFER_NATIVE_CONNECTIONS, AJ_BUFFER_CONVERSION_CONNECTIONS, AJ_BUFFER_DADOS, AJ_BUFFER_RAM_REDUZ)) {
    pcZ(127.0f, 36.0f, 94.0f, 12.0f, 6.0f);
  }
  if (pcFoco(3, AJ_MANTER_VIDEO, AJ_MANTER_PRAZO, AJ_RETOMADA_MORNA)) {
    pcZ(206.0f, 102.0f, 69.0f, 46.0f, 6.0f);
  }
  if (pcFoco(2, AJ_RAM_OVERLAY, AJ_RAM_VERDE)) {
    pcZ(22.0f, 100.0f, 274.0f, 50.0f, 6.0f);
  }
}
static void pc_outroplayer(void) {
  float t0 = pcV(AJ_PLAYER_EXTERNO);
  pcRet(21.0f, 49.0f, 116.0f, 68.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcArte(24.0f, 52.0f, 110.0f, 62.0f, 5.0f, 0, 1.0f, 0);
  pcTexto(24.0f, 126.0f, 110.0f, i18n("Nuvio"), 11.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  if (t0 != 0.0f) {
    pcTraco("M146 84H176", PC_C(NV_C_GLASS_FG), 1.6f, 1.0f);
    pcTraco("M172 80L176 84L172 88", PC_C(NV_C_GLASS_FG), 1.6f, 1.0f);
  } else {
    pcTraco("M146 84H176", PC_C(NV_C_GLASS_FG), 1.6f, 0.2f);
  }
  pcRet(186.0f, 46.0f, 110.0f, 72.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t0 != 0.0f ? 0.16f : 0.05f));
  pcArea("M232 68L254 82L232 96Z", PC_C(NV_C_GLASS_FG), (t0 != 0.0f ? 1.0f : 0.25f));
  pcTexto(186.0f, 126.0f, 110.0f, i18n("VLC, MX Player…"), 11.0f, PC_C(NV_C_GLASS_FG), (t0 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_PLAYER_EXTERNO), 10.0f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 1, NULL);
  if (pcFoco(1, AJ_PLAYER_EXTERNO)) {
    pcZ(186.0f, 46.0f, 110.0f, 72.0f, 8.0f);
  }
  if (pcFoco(1, AJ_PLAYER_ANIME)) {
    pcZ(24.0f, 166.0f, 272.0f, 16.0f, 6.0f);
  }
}
static void pc_p2p(void) {
  int t0 = pcV(AJ_P2P_LIGADO) > 0.5f;
  int t1 = pcV(AJ_CASA_USAR) > 0.5f;
  pcTraco("M60 66L160 22L260 66V160H60Z", PC_C(NV_C_GLASS_FG), 2.0f, 0.3f);
  pcRet(115.0f, 75.0f, 90.0f, 53.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcArte(118.0f, 78.0f, 84.0f, 47.0f, 5.0f, 0, 1.0f, 0);
  pcRet(147.4f, 132.0f, 25.2f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcTexto(118.0f, 140.0f, 84.0f, i18n("Esta TV"), 9.0f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 1, NULL);
  pcRet(74.0f, 86.0f, 26.0f, 38.0f, 5.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.5f : 0.12f));
  pcTexto(62.0f, 130.0f, 50.0f, i18n("Servidor"), 9.0f, PC_C(NV_C_GLASS_FG), pcMi(0.35f, 0.9f, pcV(AJ_P2P_LIGADO)), 500, 1, NULL);
  pcRet(219.0f, 89.0f, 34.0f, 22.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcArte(222.0f, 92.0f, 28.0f, 16.0f, 5.0f, 7, pcMi(0.25f, 1.0f, fmaxf(pcV(AJ_CASA_USAR), pcV(AJ_CASA_AJUDAR))), 0);
  pcTexto(210.0f, 130.0f, 50.0f, i18n("Outra TV"), 9.0f, PC_C(NV_C_GLASS_FG), pcMi(0.35f, 0.9f, pcV(AJ_CASA_AJUDAR)), 500, 1, NULL);
  if (t0) {
    pcDisco((100.0f + (pcFase * 18.0f)), 104.0f, 2.6f, PC_C(NV_C_ACCENT), 1.0f);
  }
  if (t1) {
    pcDisco((220.0f - (pcFase * 16.0f)), 100.0f, 2.6f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  }
  if (pcFoco(4, AJ_P2P_LIGADO, AJ_P2P_URL, AJ_P2P_TESTAR, AJ_P2P_PRAZO_META)) {
    pcZ(72.0f, 84.0f, 30.0f, 42.0f, 5.0f);
  }
  if (pcFoco(2, AJ_CASA_USAR, AJ_CASA_AJUDAR)) {
    pcZ(218.0f, 88.0f, 36.0f, 24.0f, 5.0f);
  }
}
static void pc_idiomas(void) {
  int t0 = pcV(AJ_AUD_ORIGINAL) > 0.5f;
  pcRet(24.0f, 51.0f, 272.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), 0.117f);
  pcIcone("aj_languages", 36.0f, 24.0f, 17.0f, PC_C(NV_C_GLASS_FG), 0.95f);
  pcTexto(64.0f, 20.0f, 170.0f, i18n("O app"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 0, NULL);
  pcTexto(64.0f, 32.0f, 170.0f, pcOuS(pcX(AJ_IDIOMA), i18n("Português")), 12.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  if (pcFoco(1, AJ_IDIOMA)) {
    pcZ(24.0f, 14.0f, 272.0f, 37.0f, 9.0f);
  }
  pcRet(24.0f, 95.0f, 272.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), 0.234f);
  pcIcone("aj_mic-vocal", 36.0f, 68.0f, 17.0f, PC_C(NV_C_GLASS_FG), 0.95f);
  pcTexto(64.0f, 64.0f, 170.0f, i18n("Áudio, 1ª escolha"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 0, NULL);
  pcTexto(64.0f, 76.0f, 170.0f, (t0 ? i18n("Original do título") : pcX(AJ_AUD_LINGUA)), 12.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  if (t0) {
    pcIcone("aj_check", 268.0f, 68.0f, 16.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (pcFoco(2, AJ_AUD_LINGUA, AJ_AUD_ORIGINAL)) {
    pcZ(24.0f, 58.0f, 272.0f, 37.0f, 9.0f);
  }
  pcRet(24.0f, 139.0f, 272.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), 0.117f);
  pcIcone("aj_audio-lines", 36.0f, 112.0f, 17.0f, PC_C(NV_C_GLASS_FG), 0.95f);
  pcTexto(64.0f, 108.0f, 170.0f, i18n("Se não tiver"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 0, NULL);
  pcTexto(64.0f, 120.0f, 170.0f, pcX(AJ_AUD_LINGUA2), 12.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcTraco("M44 103V95", PC_C(NV_C_GLASS_FG), 1.6f, 0.4f);
  if (pcFoco(1, AJ_AUD_LINGUA2)) {
    pcZ(24.0f, 102.0f, 272.0f, 37.0f, 9.0f);
  }
  pcRet(24.0f, 183.0f, 272.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), 0.117f);
  pcIcone("aj_book-open-text", 36.0f, 156.0f, 17.0f, PC_C(NV_C_GLASS_FG), 0.95f);
  pcTexto(64.0f, 152.0f, 170.0f, i18n("Sinopses e títulos"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 0, NULL);
  pcTexto(64.0f, 164.0f, 170.0f, pcX(AJ_TMDB_IDIOMA), 12.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  if (pcFoco(1, AJ_TMDB_IDIOMA)) {
    pcZ(24.0f, 146.0f, 272.0f, 37.0f, 9.0f);
  }
}
static void pc_legauto(void) {
  int t0 = pcV(AJ_LEG_EVITAR_SDH) < 0.5f;
  int t1 = pcV(AJ_LEG_FORCADA) > 0.5f;
  int t2 = pcV(AJ_LEG_TEMPORARIA) > 0.5f;
  pcArte(24.0f, 12.0f, 272.0f, 118.0f, 8.0f, 8, 1.0f, 0);
  pcRet(24.0f, 12.0f, 272.0f, 118.0f, 8.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.25f);
  pcRet(84.0f, 100.0f, 152.0f, 20.0f, 5.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.75f);
  pcTexto(84.0f, 104.5f, 152.0f, i18n("Precisamos voltar agora."), 11.0f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 1, NULL);
  if (t0) {
    pcTexto(84.0f, 84.0f, 152.0f, i18n("[vento forte]"), 9.0f, PC_C(NV_C_GLASS_FG), 0.7f, 500, 1, NULL);
  }
  pcTexto(24.0f, 140.0f, 130.0f, i18n("Áudio em outra língua"), 9.5f, PC_C(NV_C_GLASS_FG), 0.7f, 500, 0, NULL);
  pcTraco("M150 145.5H172", PC_C(NV_C_GLASS_FG), 1.6f, 0.5f);
  pcTraco("M168 141.5L172 145.5L168 149.5", PC_C(NV_C_GLASS_FG), 1.6f, 0.5f);
  pcTexto(182.0f, 140.0f, 114.0f, i18n("completa"), 9.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcTexto(24.0f, 158.0f, 130.0f, i18n("Áudio no seu idioma"), 9.5f, PC_C(NV_C_GLASS_FG), 0.7f, 500, 0, NULL);
  pcTraco("M150 163.5H172", PC_C(NV_C_GLASS_FG), 1.6f, 0.5f);
  pcTraco("M168 159.5L172 163.5L168 167.5", PC_C(NV_C_GLASS_FG), 1.6f, 0.5f);
  pcTexto(182.0f, 158.0f, 114.0f, (t1 ? i18n("só as placas") : i18n("completa")), 9.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcTexto(24.0f, 176.0f, 130.0f, i18n("Som mudo ou voltou"), 9.5f, PC_C(NV_C_GLASS_FG), 0.7f, 500, 0, NULL);
  pcTraco("M150 181.5H172", PC_C(NV_C_GLASS_FG), 1.6f, 0.5f);
  pcTraco("M168 177.5L172 181.5L168 185.5", PC_C(NV_C_GLASS_FG), 1.6f, 0.5f);
  pcTexto(182.0f, 176.0f, 114.0f, (t2 ? i18n("aparece um pouco") : i18n("nenhuma")), 9.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  if (pcFoco(1, AJ_LEG_LINGUA)) {
    pcZ(84.0f, 100.0f, 152.0f, 20.0f, 5.0f);
  }
  if (pcFoco(1, AJ_LEG_FORCADA)) {
    pcZ(22.0f, 155.0f, 274.0f, 16.0f, 6.0f);
  }
  if (pcFoco(1, AJ_LEG_TEMPORARIA)) {
    pcZ(22.0f, 173.0f, 274.0f, 16.0f, 6.0f);
  }
  if (pcFoco(1, AJ_LEG_EVITAR_SDH)) {
    pcZ(114.0f, 81.0f, 92.0f, 15.0f, 6.0f);
  }
  if (pcFoco(1, AJ_LEG_MOSTRAR)) {
    pcZ(22.0f, 138.0f, 274.0f, 51.0f, 6.0f);
  }
}
static void pc_sincronia(void) {
  int t0 = fmaxf(pcV(AJ_LEG_SYNC_AUTO), pcV(AJ_LEG_SYNC_AUDIO)) > 0.5f;
  float t1 = (t0 ? 0.0f : 14.0f);
  int t2 = pcV(AJ_ASS_MOTOR) > 0.5f;
  pcTexto(24.0f, 14.0f, 170.0f, i18n("Fala"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 0, NULL);
  pcRet(25.0f, 40.75f, 3.0f, 2.5f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.35f);
  pcRet(30.65f, 40.75f, 3.0f, 2.5f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.35f);
  pcRet(36.3f, 40.75f, 3.0f, 2.5f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.35f);
  pcRet(41.95f, 40.75f, 3.0f, 2.5f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.35f);
  pcRet(47.6f, 40.75f, 3.0f, 2.5f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.35f);
  pcRet(53.25f, 32.4446f, 3.0f, 19.1108f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(58.9f, 36.3846f, 3.0f, 11.2308f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(64.55f, 29.6183f, 3.0f, 24.7634f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(70.2f, 33.6508f, 3.0f, 16.6983f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(75.85f, 34.9246f, 3.0f, 14.1507f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(81.5f, 29.5001f, 3.0f, 24.9998f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(87.15f, 35.0035f, 3.0f, 13.9929f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(92.8f, 33.5793f, 3.0f, 16.8415f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(98.45f, 29.6323f, 3.0f, 24.7354f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(104.1f, 36.4688f, 3.0f, 11.0624f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(109.75f, 32.3821f, 3.0f, 19.2357f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(115.4f, 30.0116f, 3.0f, 23.9769f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(121.05f, 40.75f, 3.0f, 2.5f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.35f);
  pcRet(126.7f, 40.75f, 3.0f, 2.5f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.35f);
  pcRet(132.35f, 40.75f, 3.0f, 2.5f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.35f);
  pcRet(138.0f, 40.75f, 3.0f, 2.5f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.35f);
  pcRet(143.65f, 40.75f, 3.0f, 2.5f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.35f);
  pcRet(149.3f, 40.75f, 3.0f, 2.5f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.35f);
  pcRet(154.95f, 40.75f, 3.0f, 2.5f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.35f);
  pcRet(160.6f, 40.75f, 3.0f, 2.5f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.35f);
  pcRet(166.25f, 32.5076f, 3.0f, 18.9848f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(171.9f, 36.3006f, 3.0f, 11.3988f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(177.55f, 29.6051f, 3.0f, 24.7897f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(183.2f, 33.7228f, 3.0f, 16.5543f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(188.85f, 34.8461f, 3.0f, 14.3078f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(194.5f, 29.5009f, 3.0f, 24.9982f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(200.15f, 35.0828f, 3.0f, 13.8345f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(205.8f, 33.5082f, 3.0f, 16.9837f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(211.45f, 29.647f, 3.0f, 24.706f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(217.1f, 36.5533f, 3.0f, 10.8934f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(222.75f, 32.3203f, 3.0f, 19.3595f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(228.4f, 30.0399f, 3.0f, 23.9203f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(234.05f, 38.0976f, 3.0f, 7.8048f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(239.7f, 31.3121f, 3.0f, 21.3757f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(245.35f, 30.6696f, 3.0f, 22.6608f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(251.0f, 39.323f, 3.0f, 5.354f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(256.65f, 40.75f, 3.0f, 2.5f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.35f);
  pcRet(262.3f, 40.75f, 3.0f, 2.5f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.35f);
  pcRet(267.95f, 40.75f, 3.0f, 2.5f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.35f);
  pcRet(273.6f, 40.75f, 3.0f, 2.5f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.35f);
  pcRet(279.25f, 40.75f, 3.0f, 2.5f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.35f);
  pcRet(284.9f, 40.75f, 3.0f, 2.5f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.35f);
  pcRet(290.55f, 40.75f, 3.0f, 2.5f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.35f);
  pcTexto(24.0f, 66.0f, 170.0f, i18n("Legenda"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 0, NULL);
  pcRet((48.0f + t1), 80.0f, 72.0f, 20.0f, 5.0f, PC_C(NV_C_GLASS_FG), 0.95f);
  pcTexto((48.0f + t1), 85.0f, 72.0f, i18n("Você ouviu?"), 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f, 700, 1, NULL);
  pcRet((161.0f + t1), 80.0f, 94.0f, 20.0f, 5.0f, PC_C(NV_C_GLASS_FG), 0.95f);
  pcTexto((161.0f + t1), 85.0f, 94.0f, i18n("Fique perto de mim."), 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f, 700, 1, NULL);
  pcRet(48.0f, 26.0f, 1.5f, 78.0f, 0.7f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(161.0f, 26.0f, 1.5f, 78.0f, 0.7f, PC_C(NV_C_ACCENT), 1.0f);
  pcTexto(24.0f, 112.0f, 170.0f, (t1 != 0.0f ? i18n("atrasada") : i18n("no tempo certo")), 10.0f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 0, NULL);
  pcArte(24.0f, 132.0f, 272.0f, 54.0f, 7.0f, 8, 1.0f, 0);
  pcRet(24.0f, 132.0f, 272.0f, 54.0f, 7.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.35f);
  if (t2) {
    pcTexto(40.0f, 142.0f, 130.0f, i18n("RUA DO PORTO"), 12.0f, PC_C(NV_C_GOLD), 1.0f, 700, 0, NULL);
    pcTexto(150.0f, 164.0f, 136.0f, i18n("Eu lembro daqui."), 11.0f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 2, NULL);
  } else {
    pcTexto(24.0f, 164.0f, 272.0f, i18n("Eu lembro daqui."), 11.0f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 1, NULL);
  }
  if (pcFoco(3, AJ_LEG_SYNC_AUTO, AJ_LEG_SYNC_AUDIO, AJ_LEG_SYNC_AUDIO_MOVEL)) {
    pcZ(22.0f, 78.0f, 276.0f, 24.0f, 6.0f);
  }
  if (pcFoco(3, AJ_ASS_MOTOR, AJ_LEG_ASS_PESO, AJ_LEG_QUEIMAR)) {
    pcZ(24.0f, 132.0f, 272.0f, 54.0f, 7.0f);
  }
}
static void pc_leg1(void) {
  float t0 = pcMi(12.0f, 22.0f, pcOuN(pcV(AJ_LEG1_TAMANHO), 0.4f));
  int t1 = (pcV(AJ_LEG1_NEGRITO) > 0.5f && (pcV(AJ_LEG1_NEGRITO) < 9.0f));
  float t2 = (160.0f - ((t0 * 13.5f) / 2.0f));
  int t3 = (pcTem(pcR(AJ_LEG1_POSICAO), "Autom"));
  float t4 = (t3 ? 3.0f : (pcOuN(pcInt(pcR(AJ_LEG1_POSICAO)), 4.0f) - 1.0f));
  float t5 = (136.0f - (t4 > 3.0f ? ((t4 - 3.0f) * 8.9f) : ((t4 - 3.0f) * 3.7f)));
  int t6 = (pcTem(pcR(AJ_LEG1_FUNDO), "Nenhum") || pcTem(pcR(AJ_LEG1_FUNDO), "Deslig"));
  float t7 = pcOuN((pcFoco(1, AJ_LEG1_POSICAO) ? 1.0f : 0.0f), 0.0f);
  float t8 = (pcFoco(1, AJ_LEG1_ATRASO) ? 1.0f : 0.0f);
  pcArte(0.0f, 0.0f, 320.0f, 200.0f, 0.0f, 0, 1.0f, 0);
  pcRet(0.0f, 0.0f, 320.0f, 200.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.2f);
  pcRet((t2 - 8.0f), (t5 - 5.0f), fmaxf(0.0f, ((t0 * 13.5f) + 16.0f)), fmaxf(0.0f, ((t0 * 1.6f) + 4.0f)), 6.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t6 ? 0.0f : 0.55f));
  pcTexto((t2 - 8.0f), t5, ((t0 * 13.5f) + 16.0f), i18n("Precisamos voltar."), t0, pcCorLeg(pcR(AJ_LEG1_COR), PC_C(NV_C_GLASS_FG)), 1.0f, (int)(t1 ? 800.0f : 600.0f), 1, pcR(AJ_LEG1_FONTE));
  if (pcFoco(7, AJ_LEG1_TAMANHO, AJ_LEG1_FONTE, AJ_LEG1_COR, AJ_LEG1_OPACIDADE, AJ_LEG1_NEGRITO, AJ_LEG_ESTILO_LIGADO, AJ_LEG_LINGUA2)) {
    pcZ(t2, (t5 - 1.0f), (t0 * 13.5f), (t0 * 1.5f), 6.0f);
  }
  if (pcFoco(7, AJ_LEG1_FUNDO, AJ_LEG1_FUNDO_OPAC, AJ_LEG1_BORDA, AJ_LEG1_COR_BORDA, AJ_LEG_CONTORNO_COR, AJ_LEG1_ESPACO, AJ_LEG1_RESTAURAR)) {
    pcZ((t2 - 8.0f), (t5 - 5.0f), ((t0 * 13.5f) + 16.0f), ((t0 * 1.6f) + 4.0f), 6.0f);
  }
  if (t7 != 0.0f) {
    pcTraco(pcD("M306 %gV%g", (double)(t5 - 24.0f), (double)(t5 + 44.0f)), PC_C(NV_C_ACCENT), 2.0f, 1.0f);
    pcTraco(pcD("M301 %gL306 %gL311 %gM301 %gL306 %gL311 %g", (double)(t5 - 18.0f), (double)(t5 - 25.0f), (double)(t5 - 18.0f), (double)(t5 + 38.0f), (double)(t5 + 45.0f), (double)(t5 + 38.0f)), PC_C(NV_C_ACCENT), 2.0f, 1.0f);
  }
  if (t8 != 0.0f) {
    pcTexto(20.0f, (t5 - 24.0f), 170.0f, pcJ(3, "− ", i18n("mais cedo"), ""), 9.5f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 0, NULL);
    pcTexto(180.0f, (t5 - 24.0f), 120.0f, i18n("mais tarde +"), 9.5f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 2, NULL);
  }
}
static void pc_leg2(void) {
  float t0 = pcMi(12.0f, 22.0f, pcOuN(pcV(AJ_LEG2_TAMANHO), 0.4f));
  int t1 = (pcV(AJ_LEG2_NEGRITO) > 0.5f && (pcV(AJ_LEG2_NEGRITO) < 9.0f));
  float t2 = (160.0f - ((t0 * 13.5f) / 2.0f));
  int t5 = (pcTem(pcR(AJ_LEG2_FUNDO), "Nenhum") || pcTem(pcR(AJ_LEG2_FUNDO), "Deslig"));
  float t6 = pcOuN((pcFoco(1, AJ_LEG2_POSICAO) ? 1.0f : 0.0f), (pcFoco(1, AJ_LEG2_POS) ? 1.0f : 0.0f));
  float t7 = (pcFoco(1, AJ_LEG2_ATRASO) ? 1.0f : 0.0f);
  pcArte(0.0f, 0.0f, 320.0f, 200.0f, 0.0f, 6, 1.0f, 0);
  pcRet(0.0f, 0.0f, 320.0f, 200.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.2f);
  pcTexto(20.0f, 166.0f, 280.0f, i18n("Precisamos voltar."), 14.0f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 1, NULL);
  pcRet((t2 - 8.0f), 17.0f, fmaxf(0.0f, ((t0 * 13.5f) + 16.0f)), fmaxf(0.0f, ((t0 * 1.6f) + 4.0f)), 6.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t5 ? 0.0f : 0.55f));
  pcTexto((t2 - 8.0f), 22.0f, ((t0 * 13.5f) + 16.0f), "We have to go back.", t0, pcCorLeg(pcR(AJ_LEG2_COR), PC_C(NV_C_GLASS_FG)), 1.0f, (int)(t1 ? 800.0f : 600.0f), 1, pcR(AJ_LEG2_FONTE));
  if (pcFoco(7, AJ_LEG2_TAMANHO, AJ_LEG2_FONTE, AJ_LEG2_COR, AJ_LEG2_OPACIDADE, AJ_LEG2_NEGRITO, AJ_LEG_ESTILO_LIGADO, AJ_LEG_LINGUA2)) {
    pcZ(t2, 21.0f, (t0 * 13.5f), (t0 * 1.5f), 6.0f);
  }
  if (pcFoco(5, AJ_LEG2_FUNDO, AJ_LEG2_BORDA, AJ_LEG2_COR_BORDA, AJ_LEG_CONTORNO_COR, AJ_LEG2_RESTAURAR)) {
    pcZ((t2 - 8.0f), 17.0f, ((t0 * 13.5f) + 16.0f), ((t0 * 1.6f) + 4.0f), 6.0f);
  }
  if (t6 != 0.0f) {
    pcTraco("M306 -2V66", PC_C(NV_C_ACCENT), 2.0f, 1.0f);
    pcTraco("M301 4L306 -3L311 4M301 60L306 67L311 60", PC_C(NV_C_ACCENT), 2.0f, 1.0f);
  }
  if (t7 != 0.0f) {
    pcTexto(20.0f, -2.0f, 170.0f, pcJ(3, "− ", i18n("mais cedo"), ""), 9.5f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 0, NULL);
    pcTexto(180.0f, -2.0f, 120.0f, i18n("mais tarde +"), 9.5f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 2, NULL);
  }
}
static void pc_addons(void) {
  int t0 = pcV(AJ_ADDONS_LIGADO) > 0.5f;
  int t1 = pcV(AJ_BUSCA_NUVIO) != 2.0f;
  int t2 = (pcV(AJ_BUSCA_ORIGEM) > 0.5f && (pcV(AJ_BUSCA_NUVIO) != 2.0f));
  int t3 = pcV(AJ_BUSCA_CINEMETA) > 0.5f;
  int t4 = (pcV(AJ_BUSCA_ORIGEM) > 0.5f && (pcV(AJ_BUSCA_CINEMETA) > 0.5f));
  pcTexto(24.0f, 12.0f, 170.0f, i18n("Seus add-ons"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 0, NULL);
  pcRet(24.0f, 76.0f, 86.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), fminf(0.3f, (pcMi(0.05f, 0.14f, pcV(AJ_ADDONS_LIGADO)) * 1.3f)));
  pcIcone("aj_puzzle", 32.0f, 36.0f, 15.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.3f));
  pcTexto(32.0f, 58.0f, 76.0f, i18n("AIOStreams"), 9.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.35f), 600, 0, NULL);
  pcRet(117.0f, 76.0f, 86.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), fminf(0.3f, (pcMi(0.05f, 0.14f, pcV(AJ_ADDONS_LIGADO)) * 1.3f)));
  pcIcone("aj_puzzle", 125.0f, 36.0f, 15.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.3f));
  pcTexto(125.0f, 58.0f, 76.0f, i18n("Cinemeta"), 9.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.35f), 600, 0, NULL);
  pcRet(210.0f, 76.0f, 86.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), fminf(0.3f, (pcMi(0.05f, 0.14f, pcV(AJ_ADDONS_LIGADO)) * 1.3f)));
  pcIcone("aj_puzzle", 218.0f, 36.0f, 15.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.3f));
  pcTexto(218.0f, 58.0f, 76.0f, "AIOMetadata", 9.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.35f), 600, 0, NULL);
  pcRet(24.0f, 114.0f, 272.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), 0.156f);
  pcIcone("aj_search", 33.0f, 95.5f, 13.0f, PC_C(NV_C_GLASS_FG), 0.8f);
  pcTexto(54.0f, 96.0f, 170.0f, "duna", 10.5f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 0, NULL);
  pcArte(24.0f, 124.0f, 44.0f, 26.0f, 4.0f, 0, (t1 ? 1.0f : 0.2f), 0);
  pcRet(78.0f, 130.0f, 96.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), (t1 ? 0.8f : 0.15f));
  pcRet(78.0f, 140.0f, 60.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), (t1 ? 0.4f : 0.1f));
  if (t2) {
    pcTexto(196.0f, 133.0f, 100.0f, i18n("Nuvio"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 600, 2, NULL);
  }
  pcArte(24.0f, 157.0f, 44.0f, 26.0f, 4.0f, 12, (t3 ? 1.0f : 0.2f), 0);
  pcRet(78.0f, 163.0f, 96.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), (t3 ? 0.8f : 0.15f));
  pcRet(78.0f, 173.0f, 60.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), (t3 ? 0.4f : 0.1f));
  if (t4) {
    pcTexto(196.0f, 166.0f, 100.0f, i18n("Cinemeta"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 600, 2, NULL);
  }
  if (pcFoco(5, AJ_ADDONS_LIGADO, AJ_ADDONS, AJ_PLUGINS, AJ_ADDONS_PRINCIPAL, AJ_AJUSTES_DO_PRINCIPAL)) {
    pcZ(24.0f, 28.0f, 272.0f, 48.0f, 9.0f);
  }
  if (pcFoco(1, AJ_BUSCA_NUVIO)) {
    pcZ(24.0f, 122.0f, 272.0f, 30.0f, 6.0f);
  }
  if (pcFoco(1, AJ_BUSCA_CINEMETA)) {
    pcZ(24.0f, 155.0f, 272.0f, 30.0f, 6.0f);
  }
  if (pcFoco(1, AJ_BUSCA_ORIGEM)) {
    pcZ(240.0f, 126.0f, 58.0f, 54.0f, 6.0f);
  }
}
static void pc_falha(void) {
  float t0 = pcV(AJ_FALHA_PROVEDORES);
  float t1 = pcV(AJ_FALHA_ADDONS);
  pcRet(56.0f, 49.0f, 240.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), 0.169f);
  pcTexto(70.0f, 19.0f, 200.0f, i18n("Fonte escolhida"), 11.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcTexto(70.0f, 34.0f, 200.0f, i18n("não abriu"), 9.0f, PC_C(NV_C_GLASS_FG), 0.65f, 500, 0, NULL);
  pcDisco(34.0f, 30.0f, 7.0f, PC_C(NV_C_PRESSURE_CRIT), 1.0f);
  pcTraco("M31.6 27.6L36.4 32.4M36.4 27.6L31.6 32.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  pcTraco("M34 40V66", PC_C(NV_C_GLASS_FG), 1.6f, 0.35f);
  if (pcFoco(1, AJ_FILTROS_FONTES)) {
    pcZ(56.0f, 12.0f, 240.0f, 37.0f, 9.0f);
  }
  pcRet(56.0f, 95.0f, 240.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), fminf(0.3f, (pcMi(0.04f, 0.13f, t0) * 1.3f)));
  pcTexto(70.0f, 65.0f, 200.0f, i18n("Outro provedor"), 11.0f, PC_C(NV_C_GLASS_FG), pcMi(0.35f, 1.0f, t0), 700, 0, NULL);
  pcTexto(70.0f, 80.0f, 200.0f, i18n("Real-Debrid, TorBox…"), 9.0f, PC_C(NV_C_GLASS_FG), pcMi(0.25f, 0.65f, t0), 500, 0, NULL);
  pcDisco(34.0f, 76.0f, 7.0f, PC_C(NV_C_GLASS_FG), pcMi(0.12f, 0.8f, t0));
  pcTraco("M34 86V112", PC_C(NV_C_GLASS_FG), 1.6f, 0.35f);
  if (pcFoco(2, AJ_FALHA_PROVEDORES, AJ_FALHA_PROVEDOR_ORDEM)) {
    pcZ(56.0f, 58.0f, 240.0f, 37.0f, 9.0f);
  }
  pcRet(56.0f, 141.0f, 240.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), fminf(0.3f, (pcMi(0.04f, 0.13f, t1) * 1.3f)));
  pcTexto(70.0f, 111.0f, 200.0f, i18n("Outro add-on"), 11.0f, PC_C(NV_C_GLASS_FG), pcMi(0.35f, 1.0f, t1), 700, 0, NULL);
  pcTexto(70.0f, 126.0f, 200.0f, pcJ(2, pcX(AJ_FALHA_ADDON_LIMITE), pcJ(3, " ", i18n("por add-on"), "")), 9.0f, PC_C(NV_C_GLASS_FG), pcMi(0.25f, 0.65f, t1), 500, 0, NULL);
  pcDisco(34.0f, 122.0f, 7.0f, PC_C(NV_C_GLASS_FG), pcMi(0.12f, 0.8f, t1));
  pcTraco("M34 132V158", PC_C(NV_C_GLASS_FG), 1.6f, 0.35f);
  if (pcFoco(3, AJ_FALHA_ADDONS, AJ_FALHA_ADDON_ORDEM, AJ_FALHA_ADDON_LIMITE)) {
    pcZ(56.0f, 104.0f, 240.0f, 37.0f, 9.0f);
  }
  pcRet(56.0f, 187.0f, 240.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), 0.169f);
  pcTexto(70.0f, 157.0f, 200.0f, i18n("Toca"), 11.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcTexto(70.0f, 172.0f, 200.0f, i18n("sem você fazer nada"), 9.0f, PC_C(NV_C_GLASS_FG), 0.65f, 500, 0, NULL);
  pcDisco(34.0f, 168.0f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  pcTraco("M31 168L33 170.6L37.4 165.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
}
static void pc_debrid(void) {
  float t0 = pcV(AJ_DEBRID_LIGADO);
  pcTexto(24.0f, 12.0f, 272.0f, pcX(AJ_PROVEDORES_ESCOPO), 9.5f, PC_C(NV_C_GLASS_FG), 0.7f, 600, 0, NULL);
  pcRet(24.0f, 32.0f, 133.0f, 70.0f, 6.0f, PC_C(NV_C_GLASS_FG), (pcMi(0.05f, 0.12f, t0) * 0.42f));
  pcRet(36.0f, 44.0f, 26.0f, 26.0f, 8.0f, PC_C(NV_C_AJ_PECA_B8D995), pcMi(0.25f, 1.0f, t0));
  pcTexto(36.0f, 50.5f, 26.0f, "RD", 10.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f, 700, 1, NULL);
  pcTexto(70.0f, 51.0f, 86.0f, i18n("Real-Debrid"), 11.0f, PC_C(NV_C_GLASS_FG), pcMi(0.4f, 1.0f, t0), 700, 0, NULL);
  pcIcone("aj_key-round", 36.0f, 79.0f, 12.0f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcTexto(54.0f, 80.0f, 96.0f, pcX(AJ_DEBRID_RD), 9.0f, PC_C(NV_C_GLASS_FG), 0.55f, 500, 0, NULL);
  if (pcFoco(1, AJ_DEBRID_RD)) {
    pcZ(24.0f, 32.0f, 133.0f, 70.0f, 9.0f);
  }
  pcRet(163.0f, 32.0f, 133.0f, 70.0f, 6.0f, PC_C(NV_C_GLASS_FG), (pcMi(0.05f, 0.12f, t0) * 0.42f));
  pcRet(175.0f, 44.0f, 26.0f, 26.0f, 8.0f, PC_C(NV_C_AJ_MARCA_TORBOX), pcMi(0.25f, 1.0f, t0));
  pcTexto(175.0f, 50.5f, 26.0f, "TB", 10.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f, 700, 1, NULL);
  pcTexto(209.0f, 51.0f, 86.0f, i18n("TorBox"), 11.0f, PC_C(NV_C_GLASS_FG), pcMi(0.4f, 1.0f, t0), 700, 0, NULL);
  pcIcone("aj_key-round", 175.0f, 79.0f, 12.0f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcTexto(193.0f, 80.0f, 96.0f, pcX(AJ_DEBRID_TB), 9.0f, PC_C(NV_C_GLASS_FG), 0.55f, 500, 0, NULL);
  if (pcFoco(1, AJ_DEBRID_TB)) {
    pcZ(163.0f, 32.0f, 133.0f, 70.0f, 9.0f);
  }
  pcRet(24.0f, 110.0f, 133.0f, 70.0f, 6.0f, PC_C(NV_C_GLASS_FG), (pcMi(0.05f, 0.12f, t0) * 0.42f));
  pcRet(36.0f, 122.0f, 26.0f, 26.0f, 8.0f, PC_C(NV_C_AJ_MARCA_PREMIUMIZE), pcMi(0.25f, 1.0f, t0));
  pcTexto(36.0f, 128.5f, 26.0f, "PM", 10.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f, 700, 1, NULL);
  pcTexto(70.0f, 129.0f, 86.0f, i18n("Premiumize"), 11.0f, PC_C(NV_C_GLASS_FG), pcMi(0.4f, 1.0f, t0), 700, 0, NULL);
  pcIcone("aj_key-round", 36.0f, 157.0f, 12.0f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcTexto(54.0f, 158.0f, 96.0f, pcX(AJ_DEBRID_PM), 9.0f, PC_C(NV_C_GLASS_FG), 0.55f, 500, 0, NULL);
  if (pcFoco(1, AJ_DEBRID_PM)) {
    pcZ(24.0f, 110.0f, 133.0f, 70.0f, 9.0f);
  }
  pcRet(163.0f, 110.0f, 133.0f, 70.0f, 6.0f, PC_C(NV_C_GLASS_FG), (pcMi(0.05f, 0.12f, t0) * 0.42f));
  pcRet(175.0f, 122.0f, 26.0f, 26.0f, 8.0f, PC_C(NV_C_AJ_MARCA_ALLDEBRID), pcMi(0.25f, 1.0f, t0));
  pcTexto(175.0f, 128.5f, 26.0f, "AD", 10.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f, 700, 1, NULL);
  pcTexto(209.0f, 129.0f, 86.0f, i18n("AllDebrid"), 11.0f, PC_C(NV_C_GLASS_FG), pcMi(0.4f, 1.0f, t0), 700, 0, NULL);
  pcIcone("aj_key-round", 175.0f, 157.0f, 12.0f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcTexto(193.0f, 158.0f, 96.0f, pcX(AJ_DEBRID_AD), 9.0f, PC_C(NV_C_GLASS_FG), 0.55f, 500, 0, NULL);
  if (pcFoco(1, AJ_DEBRID_AD)) {
    pcZ(163.0f, 110.0f, 133.0f, 70.0f, 9.0f);
  }
  if (pcFoco(1, AJ_PROVEDORES_ESCOPO)) {
    pcZ(22.0f, 10.0f, 200.0f, 15.0f, 6.0f);
  }
  if (pcFoco(1, AJ_DEBRID_LIGADO)) {
    pcZ(24.0f, 32.0f, 272.0f, 148.0f, 9.0f);
  }
}
static void pc_servidores(void) {
  float t0 = pcV(AJ_JF_LIGADO);
  pcRet(105.0f, 115.0f, 110.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcArte(108.0f, 118.0f, 104.0f, 58.0f, 5.0f, 0, 1.0f, 0);
  pcRet(144.4f, 184.0f, 31.2f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(24.0f, 18.0f, 82.0f, 50.0f, 6.0f, PC_C(NV_C_GLASS_FG), (pcMi(0.05f, 0.13f, t0) * 0.42f));
  pcRet(34.0f, 28.0f, 20.0f, 20.0f, 6.0f, PC_C(NV_C_AJ_MARCA_JELLYFIN), pcMi(0.25f, 1.0f, t0));
  pcTexto(61.0f, 32.0f, 46.0f, i18n("Jellyfin"), 11.0f, PC_C(NV_C_GLASS_FG), pcMi(0.35f, 1.0f, t0), 700, 0, NULL);
  pcTexto(34.0f, 54.0f, 70.0f, pcX(AJ_JF_ENTRAR), 8.5f, PC_C(NV_C_GLASS_FG), 0.5f, 500, 0, NULL);
  pcTraco("M65 72C65 96 160 90 160 112", PC_C(NV_C_AJ_MARCA_JELLYFIN), 1.8f, pcMi(0.15f, 0.8f, t0));
  if (pcFoco(3, AJ_JF_SERVIDOR, AJ_JF_ENTRAR, AJ_JF_SAIR)) {
    pcZ(24.0f, 18.0f, 82.0f, 50.0f, 9.0f);
  }
  pcRet(119.0f, 18.0f, 82.0f, 50.0f, 6.0f, PC_C(NV_C_GLASS_FG), (pcMi(0.05f, 0.13f, t0) * 0.42f));
  pcRet(129.0f, 28.0f, 20.0f, 20.0f, 6.0f, PC_C(NV_C_AJ_MARCA_EMBY), pcMi(0.25f, 1.0f, t0));
  pcTexto(156.0f, 32.0f, 46.0f, i18n("Emby"), 11.0f, PC_C(NV_C_GLASS_FG), pcMi(0.35f, 1.0f, t0), 700, 0, NULL);
  pcTexto(129.0f, 54.0f, 70.0f, pcX(AJ_EM_ENTRAR), 8.5f, PC_C(NV_C_GLASS_FG), 0.5f, 500, 0, NULL);
  pcTraco("M160 72C160 96 160 90 160 112", PC_C(NV_C_AJ_MARCA_EMBY), 1.8f, pcMi(0.15f, 0.8f, t0));
  if (pcFoco(3, AJ_EM_SERVIDOR, AJ_EM_ENTRAR, AJ_EM_SAIR)) {
    pcZ(119.0f, 18.0f, 82.0f, 50.0f, 9.0f);
  }
  pcRet(214.0f, 18.0f, 82.0f, 50.0f, 6.0f, PC_C(NV_C_GLASS_FG), (pcMi(0.05f, 0.13f, t0) * 0.42f));
  pcRet(224.0f, 28.0f, 20.0f, 20.0f, 6.0f, PC_C(NV_C_AJ_PECA_F7C600), pcMi(0.25f, 1.0f, t0));
  pcTexto(251.0f, 32.0f, 46.0f, i18n("Plex"), 11.0f, PC_C(NV_C_GLASS_FG), pcMi(0.35f, 1.0f, t0), 700, 0, NULL);
  pcTexto(224.0f, 54.0f, 70.0f, pcX(AJ_PX_ENTRAR), 8.5f, PC_C(NV_C_GLASS_FG), 0.5f, 500, 0, NULL);
  pcTraco("M255 72C255 96 160 90 160 112", PC_C(NV_C_AJ_PECA_F7C600), 1.8f, pcMi(0.15f, 0.8f, t0));
  if (pcFoco(3, AJ_PX_ENTRAR, AJ_PX_SERVIDOR, AJ_PX_SAIR)) {
    pcZ(214.0f, 18.0f, 82.0f, 50.0f, 9.0f);
  }
  if (pcFoco(2, AJ_JF_LIGADO, AJ_SRV_GUIADO)) {
    pcZ(20.0f, 14.0f, 280.0f, 58.0f, 10.0f);
  }
}
static void pc_tailnet(void) {
  float t0 = fmodf(pcFase, 1.0f);
  float t1 = fmodf((0.3333f + pcFase), 1.0f);
  float t2 = fmodf((0.6667f + pcFase), 1.0f);
  pcRet(21.0f, 53.0f, 98.0f, 58.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcArte(24.0f, 56.0f, 92.0f, 52.0f, 5.0f, 7, 1.0f, 0);
  pcRet(56.2f, 115.0f, 27.6f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcTraco("M130 82C150 40 178 40 196 78", PC_C(NV_C_GLASS_FG), 1.6f, 0.35f);
  pcDisco((130.0f + (66.0f * t0)), ((82.0f - ((150.0f * t0) * (1.0f - t0))) - (4.0f * t0)), 2.8f, PC_C(NV_C_ACCENT), 1.0f);
  pcDisco((130.0f + (66.0f * t1)), ((82.0f - ((150.0f * t1) * (1.0f - t1))) - (4.0f * t1)), 2.8f, PC_C(NV_C_ACCENT), 1.0f);
  pcDisco((130.0f + (66.0f * t2)), ((82.0f - ((150.0f * t2) * (1.0f - t2))) - (4.0f * t2)), 2.8f, PC_C(NV_C_ACCENT), 1.0f);
  pcTraco("M200 84L240 50L280 84M212 76V124H268V76", PC_C(NV_C_GLASS_FG), 2.4f, 0.9f);
  pcIcone("aj_server", 228.0f, 86.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(24.0f, 128.0f, 92.0f, i18n("Esta TV"), 9.5f, PC_C(NV_C_GLASS_FG), 0.6f, 600, 1, NULL);
  pcTexto(200.0f, 134.0f, 80.0f, i18n("Sua casa"), 9.5f, PC_C(NV_C_GLASS_FG), 0.6f, 600, 1, NULL);
}
static void pc_xtream(void) {
  pcRet(24.0f, 22.0f, 5.0f, 22.0f, 2.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcTexto(40.0f, 23.0f, 150.0f, i18n("Xtream"), 17.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcTexto(160.0f, 28.0f, 136.0f, pcX(AJ_IPTV_LISTA_XTREAM), 10.0f, PC_C(NV_C_GLASS_FG), 0.65f, 600, 2, NULL);
  pcTexto(24.0f, 80.0f, 66.0f, i18n("Servidor"), 9.5f, PC_C(NV_C_GLASS_FG), 0.65f, 500, 0, NULL);
  pcRet(92.0f, 102.0f, 204.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), 0.13f);
  pcTexto(104.0f, 79.0f, 186.0f, "http://servidor:porta", 10.5f, PC_C(NV_C_GLASS_FG), 0.9f, 500, 0, NULL);
  if (pcFoco(1, AJ_XTREAM_SERVIDOR)) {
    pcZ(92.0f, 68.0f, 204.0f, 34.0f, 9.0f);
  }
  pcTexto(24.0f, 122.0f, 66.0f, i18n("Usuário"), 9.5f, PC_C(NV_C_GLASS_FG), 0.65f, 500, 0, NULL);
  pcRet(92.0f, 144.0f, 204.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), 0.13f);
  pcTexto(104.0f, 121.0f, 186.0f, i18n("seu usuário"), 10.5f, PC_C(NV_C_GLASS_FG), 0.9f, 500, 0, NULL);
  if (pcFoco(1, AJ_XTREAM_USUARIO)) {
    pcZ(92.0f, 110.0f, 204.0f, 34.0f, 9.0f);
  }
  pcTexto(24.0f, 164.0f, 66.0f, i18n("Senha"), 9.5f, PC_C(NV_C_GLASS_FG), 0.65f, 500, 0, NULL);
  pcRet(92.0f, 186.0f, 204.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), 0.13f);
  pcTexto(104.0f, 163.0f, 186.0f, "••••••••", 10.5f, PC_C(NV_C_GLASS_FG), 0.9f, 500, 0, NULL);
  if (pcFoco(3, AJ_XTREAM_SENHA, AJ_XTREAM_CONTA, AJ_XTREAM_CONEXOES)) {
    pcZ(92.0f, 152.0f, 204.0f, 34.0f, 9.0f);
  }
  if (pcFoco(3, AJ_IPTV_LISTA_XTREAM, AJ_IPTV_ADD_XTREAM, AJ_XTREAM_LIMPAR)) {
    pcZ(24.0f, 16.0f, 272.0f, 40.0f, 10.0f);
  }
}
static void pc_stalker(void) {
  pcRet(24.0f, 22.0f, 5.0f, 22.0f, 2.5f, PC_C(NV_C_AJ_MARCA_M3U), 1.0f);
  pcTexto(40.0f, 23.0f, 150.0f, i18n("Stalker"), 17.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcTexto(160.0f, 28.0f, 136.0f, pcX(AJ_IPTV_LISTA_STALKER), 10.0f, PC_C(NV_C_GLASS_FG), 0.65f, 600, 2, NULL);
  pcTexto(24.0f, 80.0f, 66.0f, i18n("Portal"), 9.5f, PC_C(NV_C_GLASS_FG), 0.65f, 500, 0, NULL);
  pcRet(92.0f, 102.0f, 204.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), 0.13f);
  pcTexto(104.0f, 79.0f, 186.0f, "portal.exemplo.tv:8080", 10.5f, PC_C(NV_C_GLASS_FG), 0.9f, 500, 0, NULL);
  if (pcFoco(1, AJ_STALKER_PORTAL)) {
    pcZ(92.0f, 68.0f, 204.0f, 34.0f, 9.0f);
  }
  pcTexto(24.0f, 122.0f, 66.0f, "MAC", 9.5f, PC_C(NV_C_GLASS_FG), 0.65f, 500, 0, NULL);
  pcRet(92.0f, 144.0f, 204.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), 0.13f);
  pcTexto(104.0f, 121.0f, 186.0f, "00:1A:79:••:••:••", 10.5f, PC_C(NV_C_GLASS_FG), 0.9f, 500, 0, NULL);
  if (pcFoco(1, AJ_STALKER_MAC)) {
    pcZ(92.0f, 110.0f, 204.0f, 34.0f, 9.0f);
  }
  if (pcFoco(3, AJ_IPTV_LISTA_STALKER, AJ_IPTV_ADD_STALKER, AJ_STALKER_LIMPAR)) {
    pcZ(24.0f, 16.0f, 272.0f, 40.0f, 10.0f);
  }
}
static void pc_m3u(void) {
  pcRet(24.0f, 22.0f, 5.0f, 22.0f, 2.5f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  pcTexto(40.0f, 23.0f, 150.0f, "M3U", 17.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcTexto(160.0f, 28.0f, 136.0f, pcX(AJ_IPTV_LISTA_M3U), 10.0f, PC_C(NV_C_GLASS_FG), 0.65f, 600, 2, NULL);
  pcTexto(24.0f, 80.0f, 66.0f, i18n("Canais"), 9.5f, PC_C(NV_C_GLASS_FG), 0.65f, 500, 0, NULL);
  pcRet(92.0f, 102.0f, 204.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), 0.13f);
  pcTexto(104.0f, 79.0f, 186.0f, "http://…/lista.m3u", 10.5f, PC_C(NV_C_GLASS_FG), 0.9f, 500, 0, NULL);
  if (pcFoco(1, AJ_M3U_URL)) {
    pcZ(92.0f, 68.0f, 204.0f, 34.0f, 9.0f);
  }
  pcTexto(24.0f, 122.0f, 66.0f, i18n("Guia"), 9.5f, PC_C(NV_C_GLASS_FG), 0.65f, 500, 0, NULL);
  pcRet(92.0f, 144.0f, 204.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), 0.13f);
  pcTexto(104.0f, 121.0f, 186.0f, "http://…/guia.xml", 10.5f, PC_C(NV_C_GLASS_FG), 0.9f, 500, 0, NULL);
  if (pcFoco(1, AJ_M3U_EPG)) {
    pcZ(92.0f, 110.0f, 204.0f, 34.0f, 9.0f);
  }
  if (pcFoco(3, AJ_IPTV_LISTA_M3U, AJ_IPTV_ADD_M3U, AJ_M3U_LIMPAR)) {
    pcZ(24.0f, 16.0f, 272.0f, 40.0f, 10.0f);
  }
}
static void pc_contatv(void) {
  int t0 = pcV(AJ_IPTV_ATIVA) > 0.5f;
  pcRet(24.0f, 16.0f, 272.0f, 52.0f, 6.0f, PC_C(NV_C_GLASS_FG), 0.0588f);
  pcTexto(36.0f, 24.0f, 20.0f, "1º", 10.0f, PC_C(NV_C_GLASS_FG), 0.6f, 700, 0, NULL);
  pcRet(62.0f, 30.0f, 24.0f, 24.0f, 7.0f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, pcV(AJ_IPTV_ATIVA)));
  pcTexto(98.0f, 28.0f, 120.0f, i18n("Sala"), 13.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcTexto(98.0f, 46.0f, 170.0f, i18n("Xtream"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 0, NULL);
  if (t0) {
    pcDisco(((t0 ? 238.0f : 222.0f) + 4.0f), 42.0f, 2.8f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  } else {
    pcAnel(((t0 ? 238.0f : 222.0f) + 4.0f), 42.0f, 2.4f, PC_C(NV_C_GLASS_FG), 1.2f, 0.5f);
  }
  pcTexto(((t0 ? 238.0f : 222.0f) + 12.0f), 37.0f, (pcPw((t0 ? i18n("em uso") : i18n("desligada"))) + 20.0f), (t0 ? i18n("em uso") : i18n("desligada")), 9.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 600.0f : 500.0f), 0, NULL);
  if (pcFoco(4, AJ_IPTV_CONTA, AJ_IPTV_ACOES, AJ_IPTV_REMOVER, AJ_IPTV_EXCLUIR)) {
    pcZ(24.0f, 16.0f, 272.0f, 52.0f, 9.0f);
  }
  if (pcFoco(1, AJ_IPTV_NOME)) {
    pcZ(96.0f, 26.0f, 60.0f, 18.0f, 6.0f);
  }
  if (pcFoco(1, AJ_IPTV_ATIVA)) {
    pcZ(236.0f, 34.0f, 48.0f, 16.0f, 8.0f);
  }
  if (pcFoco(1, AJ_IPTV_ORDEM)) {
    pcZ(30.0f, 20.0f, 26.0f, 106.0f, 6.0f);
  }
  pcRet(24.0f, 78.0f, 272.0f, 52.0f, 6.0f, PC_C(NV_C_GLASS_FG), 0.0252f);
  pcTexto(36.0f, 86.0f, 20.0f, "2º", 10.0f, PC_C(NV_C_GLASS_FG), 0.6f, 700, 0, NULL);
  pcRet(62.0f, 92.0f, 24.0f, 24.0f, 7.0f, PC_C(NV_C_AJ_MARCA_M3U), 0.5f);
  pcTexto(98.0f, 90.0f, 120.0f, i18n("Quarto"), 13.0f, PC_C(NV_C_GLASS_FG), 0.6f, 700, 0, NULL);
  pcTexto(98.0f, 108.0f, 170.0f, i18n("Stalker"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 0, NULL);
  pcAnel(236.0f, 104.0f, 2.4f, PC_C(NV_C_GLASS_FG), 1.2f, 0.5f);
  pcTexto(244.0f, 99.0f, 71.0f, i18n("reserva"), 9.0f, PC_C(NV_C_GLASS_FG), 0.5f, 500, 0, NULL);
  pcTraco("M160 146V158", PC_C(NV_C_GLASS_FG), 1.6f, 0.4f);
  pcTexto(24.0f, 166.0f, 272.0f, i18n("Os canais das duas aparecem juntos no guia"), 9.5f, PC_C(NV_C_GLASS_FG), 0.75f, 500, 1, NULL);
  if (pcFoco(2, AJ_IPTV_SALVAR, AJ_IPTV_CANCELAR)) {
    pcZ(24.0f, 16.0f, 272.0f, 52.0f, 9.0f);
  }
}
static void pc_programacao(void) {
  pcRet(24.0f, 42.0f, 86.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), 0.169f);
  pcTexto(24.0f, 23.0f, 86.0f, i18n("Add-ons"), 9.5f, PC_C(NV_C_GLASS_FG), 0.95f, 600, 1, NULL);
  pcTraco("M67 44C67 58 160 54 160 66", PC_C(NV_C_GLASS_FG), 1.6f, 0.35f);
  if (pcFoco(1, AJ_GUIA_FONTE)) {
    pcZ(24.0f, 14.0f, 86.0f, 28.0f, 9.0f);
  }
  pcRet(117.0f, 42.0f, 86.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), 0.169f);
  pcTexto(117.0f, 23.0f, 86.0f, i18n("Contas"), 9.5f, PC_C(NV_C_GLASS_FG), 0.95f, 600, 1, NULL);
  pcTraco("M160 44C160 58 160 54 160 66", PC_C(NV_C_GLASS_FG), 1.6f, 0.35f);
  if (pcFoco(1, AJ_GUIA_CATEGORIAS)) {
    pcZ(117.0f, 14.0f, 86.0f, 28.0f, 9.0f);
  }
  pcRet(210.0f, 42.0f, 86.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), 0.169f);
  pcTexto(210.0f, 23.0f, 86.0f, i18n("Listas por URL"), 9.5f, PC_C(NV_C_GLASS_FG), 0.95f, 600, 1, NULL);
  pcTraco("M253 44C253 58 160 54 160 66", PC_C(NV_C_GLASS_FG), 1.6f, 0.35f);
  if (pcFoco(4, AJ_URL_LISTA, AJ_URL_M3U_ADD, AJ_URL_XMLTV_ADD, AJ_URL_REM)) {
    pcZ(210.0f, 14.0f, 86.0f, 28.0f, 9.0f);
  }
  pcRet(24.0f, 72.0f, 30.0f, 17.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.18f);
  pcRet(58.0f, 72.0f, 104.1f, 17.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.09f);
  pcRet(64.0f, 79.0f, 53.55f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcRet(165.1f, 72.0f, 127.9f, 17.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.09f);
  pcRet(171.1f, 79.0f, 65.45f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcRet(24.0f, 93.0f, 30.0f, 17.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.18f);
  pcRet(58.0f, 93.0f, 68.4f, 17.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.75f);
  pcRet(64.0f, 100.0f, 35.7f, 3.0f, 1.5f, PC_C(NV_C_AJ_FOCO_TINTA), 0.45f);
  pcRet(129.4f, 93.0f, 163.6f, 17.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.09f);
  pcRet(135.4f, 100.0f, 83.3f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcRet(24.0f, 114.0f, 30.0f, 17.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.18f);
  pcRet(58.0f, 114.0f, 144.56f, 17.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.09f);
  pcRet(64.0f, 121.0f, 73.78f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcRet(205.56f, 114.0f, 87.44f, 17.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.09f);
  pcRet(211.56f, 121.0f, 45.22f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcRet(24.0f, 135.0f, 30.0f, 17.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.18f);
  pcRet(58.0f, 135.0f, 87.44f, 17.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.09f);
  pcRet(64.0f, 142.0f, 45.22f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcRet(148.44f, 135.0f, 144.56f, 17.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.09f);
  pcRet(154.44f, 142.0f, 73.78f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcTexto(24.0f, 166.0f, 150.0f, pcJ(2, pcJ(3, "", i18n("Grade"), ": "), pcX(AJ_EPG_PAIS)), 9.5f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 0, NULL);
  pcTexto(150.0f, 166.0f, 146.0f, pcJ(2, pcJ(3, "", i18n("Guarda"), " "), pcX(AJ_EPG_MEMORIA)), 9.5f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 2, NULL);
  if (pcFoco(1, AJ_EPG_PAIS)) {
    pcZ(22.0f, 164.0f, 110.0f, 15.0f, 6.0f);
  }
  if (pcFoco(1, AJ_EPG_MEMORIA)) {
    pcZ(190.0f, 164.0f, 108.0f, 15.0f, 6.0f);
  }
  if (pcFoco(1, AJ_GUIA_RECARREGAR)) {
    pcZ(24.0f, 72.0f, 272.0f, 82.0f, 6.0f);
  }
}
static void pc_guia(void) {
  float t0 = pcV(AJ_GUIA_PREVIA_GRANDE);
  float t1 = pcV(AJ_GUIA_TRANSPARENTE);
  int t2 = pcV(AJ_GUIA_PREVIA_SOM) > 0.5f;
  int t3 = pcV(AJ_GUIA_NOMES_LIMPOS) > 0.5f;
  int t4 = pcV(AJ_LIVETV_SUGERIR) > 0.5f;
  int t5 = pcV(AJ_LIVETV_AGRUPAR) > 0.5f;
  pcArte(0.0f, 0.0f, 320.0f, 200.0f, 0.0f, 0, 1.0f, 0);
  pcRet(0.0f, 0.0f, 320.0f, 200.0f, 0.0f, PC_C(NV_C_AJ_PECA_101116), pcMi(0.97f, 0.68f, t1));
  pcArte(24.0f, 12.0f, pcMi(80.0f, 134.0f, t0), pcMi(45.0f, 75.0f, t0), 5.0f, 8, 1.0f, 0);
  if (t2) {
    pcIcone("aj_volume-x", 28.0f, 16.0f, 12.0f, PC_C(NV_C_GLASS_FG), 0.9f);
  }
  pcTexto(pcMi(114.0f, 168.0f, t0), 20.0f, 130.0f, i18n("Jornal da Noite"), 11.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcRet(pcMi(114.0f, 168.0f, t0), 38.0f, 104.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcRet(pcMi(114.0f, 168.0f, t0), 46.0f, 82.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcTexto(24.0f, 103.0f, 66.0f, (t3 ? i18n("Um") : "BR| Um HD"), 9.0f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 0, NULL);
  pcRet(94.0f, 98.0f, 90.0f, 19.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.8f);
  pcRet(187.0f, 98.0f, 109.0f, 19.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.13f);
  pcTexto(24.0f, 126.0f, 66.0f, (t3 ? i18n("Dois") : "BR| Dois FHD"), 9.0f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 0, NULL);
  pcRet(94.0f, 121.0f, 60.0f, 19.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.13f);
  pcRet(157.0f, 121.0f, 139.0f, 19.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.13f);
  pcTexto(24.0f, 149.0f, 66.0f, (t3 ? i18n("Três") : "BR| Três 4K"), 9.0f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 0, NULL);
  pcRet(94.0f, 144.0f, 124.0f, 19.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.13f);
  pcRet(221.0f, 144.0f, 75.0f, 19.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.13f);
  pcTexto(24.0f, 172.0f, 66.0f, (t3 ? i18n("Quatro") : "BR| Quatro HD"), 9.0f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 0, NULL);
  pcRet(94.0f, 167.0f, 76.0f, 19.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.13f);
  pcRet(173.0f, 167.0f, 123.0f, 19.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.13f);
  if (t4) {
    pcTexto(220.0f, 74.0f, 76.0f, i18n("Notícias"), 9.0f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 2, NULL);
  }
  if (t5) {
    pcTexto(222.0f, 149.0f, 68.0f, i18n("3 versões"), 8.5f, PC_C(NV_C_GLASS_FG), 0.85f, 600, 2, NULL);
  }
  if (pcFoco(3, AJ_GUIA_PREVIA_GRANDE, AJ_GUIA_PREVIA_DESTACAR, AJ_GUIA_PREVIA_SOM)) {
    pcZ(24.0f, 12.0f, pcMi(80.0f, 134.0f, t0), pcMi(45.0f, 75.0f, t0), 5.0f);
  }
  if (pcFoco(1, AJ_GUIA_NOMES_LIMPOS)) {
    pcZ(22.0f, 98.0f, 70.0f, 90.0f, 6.0f);
  }
  if (pcFoco(3, AJ_GUIA_TRANSPARENTE, AJ_ABRIR_TOCANDO, AJ_TELA_INICIAL)) {
    pcZ(5.0f, 5.0f, 310.0f, 190.0f, 8.0f);
  }
  if (pcFoco(1, AJ_LIVETV_SUGERIR)) {
    pcZ(252.0f, 71.0f, 46.0f, 16.0f, 4.0f);
  }
  if (pcFoco(1, AJ_LIVETV_AGRUPAR)) {
    pcZ(246.0f, 146.0f, 48.0f, 15.0f, 4.0f);
  }
  if (pcFoco(1, AJ_GUIA_ORDEM)) {
    pcZ(22.0f, 98.0f, 70.0f, 90.0f, 6.0f);
  }
  if (pcFoco(1, AJ_GUIA_DIAS)) {
    pcZ(94.0f, 96.0f, 202.0f, 94.0f, 6.0f);
  }
}
static void pc_esportes(void) {
  int t0 = pcV(AJ_ESPORTES_SEM_SPOILER) > 0.5f;
  pcRet(24.0f, 20.0f, 272.0f, 92.0f, 6.0f, PC_C(NV_C_GLASS_FG), 0.042f);
  pcTexto(24.0f, 30.0f, 272.0f, i18n("Segundo tempo"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 1, NULL);
  pcDisco(70.0f, 66.0f, 17.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcTexto(24.0f, 90.0f, 92.0f, i18n("Mandante"), 9.5f, PC_C(NV_C_GLASS_FG), 0.85f, 600, 1, NULL);
  pcDisco(250.0f, 66.0f, 17.0f, PC_C(NV_C_AJ_MARCA_M3U), 1.0f);
  pcTexto(204.0f, 90.0f, 92.0f, i18n("Visitante"), 9.5f, PC_C(NV_C_GLASS_FG), 0.85f, 600, 1, NULL);
  pcTexto(110.0f, 54.0f, 100.0f, (t0 ? "? : ?" : "2 : 1"), 24.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcTexto(24.0f, 118.0f, 272.0f, (t0 ? i18n("O placar só aparece quando você pedir") : i18n("O placar aparece em todo lugar")), 9.5f, PC_C(NV_C_GLASS_FG), 0.7f, 500, 1, NULL);
  pcRet(64.0f, 146.0f, 192.0f, 34.0f, 17.0f, PC_C(NV_C_GLASS_FG), pcMi(0.05f, 0.16f, pcV(AJ_ESPORTES_AUTOSINTONIA)));
  pcIcone("aj_tv", 78.0f, 155.0f, 16.0f, PC_C(NV_C_GLASS_FG), pcMi(0.3f, 1.0f, pcV(AJ_ESPORTES_AUTOSINTONIA)));
  pcTexto(102.0f, 157.5f, 150.0f, i18n("Seu jogo começou: abrindo"), 10.0f, PC_C(NV_C_GLASS_FG), pcMi(0.35f, 1.0f, pcV(AJ_ESPORTES_AUTOSINTONIA)), 600, 0, NULL);
  if (pcFoco(1, AJ_ESPORTES_SEM_SPOILER)) {
    pcZ(108.0f, 50.0f, 104.0f, 36.0f, 6.0f);
  }
  if (pcFoco(1, AJ_ESPORTES_AUTOSINTONIA)) {
    pcZ(64.0f, 146.0f, 192.0f, 34.0f, 17.0f);
  }
}
static void pc_gravacao(void) {
  float t0 = pcV(AJ_DVR_SMB_ATIVO);
  pcRet(21.0f, 27.0f, 102.0f, 60.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcArte(24.0f, 30.0f, 96.0f, 54.0f, 5.0f, 7, 1.0f, 0);
  pcDisco(34.0f, 40.0f, 4.0f, PC_C(NV_C_PRESSURE_CRIT), 1.0f);
  pcRet(57.6f, 91.0f, 28.8f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcTexto(24.0f, 100.0f, 96.0f, i18n("Gravando"), 9.5f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 1, NULL);
  pcTraco("M130 57H196", PC_C(NV_C_GLASS_FG), 1.6f, pcMi(0.12f, 0.5f, t0));
  if (t0 > 0.5f) {
    pcDisco((130.0f + (fmodf(pcFase, 1.0f) * 66.0f)), 57.0f, 2.8f, PC_C(NV_C_ACCENT), 1.0f);
    pcDisco((130.0f + (fmodf((0.3333f + pcFase), 1.0f) * 66.0f)), 57.0f, 2.8f, PC_C(NV_C_ACCENT), 1.0f);
    pcDisco((130.0f + (fmodf((0.6667f + pcFase), 1.0f) * 66.0f)), 57.0f, 2.8f, PC_C(NV_C_ACCENT), 1.0f);
  }
  pcIcone("aj_hard-drive", 222.0f, 32.0f, 46.0f, PC_C(NV_C_GLASS_FG), pcMi(0.25f, 1.0f, t0));
  pcTexto(200.0f, 100.0f, 92.0f, i18n("Pasta da rede"), 9.5f, PC_C(NV_C_GLASS_FG), pcMi(0.35f, 0.9f, t0), 600, 1, NULL);
  pcRet(24.0f, 174.0f, 272.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), 0.13f);
  pcTexto(36.0f, 139.0f, 170.0f, i18n("Caminho"), 8.5f, PC_C(NV_C_GLASS_FG), 0.55f, 500, 0, NULL);
  pcTexto(36.0f, 152.0f, 250.0f, i18n("\\\\servidor\\gravações"), 12.0f, PC_C(NV_C_GLASS_FG), pcMi(0.4f, 1.0f, t0), 600, 0, NULL);
  if (pcFoco(1, AJ_DVR_SMB_ATIVO)) {
    pcZ(128.0f, 46.0f, 70.0f, 22.0f, 6.0f);
  }
  if (pcFoco(1, AJ_DVR_SMB_HOST)) {
    pcZ(34.0f, 150.0f, 58.0f, 17.0f, 6.0f);
  }
  if (pcFoco(1, AJ_DVR_SMB_SHARE)) {
    pcZ(94.0f, 150.0f, 72.0f, 17.0f, 6.0f);
  }
  if (pcFoco(2, AJ_DVR_SMB_USER, AJ_DVR_SMB_PASS)) {
    pcZ(24.0f, 132.0f, 272.0f, 42.0f, 9.0f);
  }
  if (pcFoco(1, AJ_DVR_SMB_TESTAR)) {
    pcZ(214.0f, 26.0f, 62.0f, 58.0f, 6.0f);
  }
}
static void pc_gravrede(void) {
  float t0 = pcV(AJ_DVR_SMB_ATIVO);
  pcRet(21.0f, 27.0f, 102.0f, 60.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcArte(24.0f, 30.0f, 96.0f, 54.0f, 5.0f, 7, 1.0f, 0);
  pcDisco(34.0f, 40.0f, 4.0f, PC_C(NV_C_PRESSURE_CRIT), 1.0f);
  pcRet(57.6f, 91.0f, 28.8f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcTexto(24.0f, 100.0f, 96.0f, i18n("Gravando"), 9.5f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 1, NULL);
  pcTraco("M130 57H196", PC_C(NV_C_GLASS_FG), 1.6f, pcMi(0.12f, 0.5f, t0));
  if (t0 > 0.5f) {
    pcDisco((130.0f + (fmodf(pcFase, 1.0f) * 66.0f)), 57.0f, 2.8f, PC_C(NV_C_ACCENT), 1.0f);
    pcDisco((130.0f + (fmodf((0.3333f + pcFase), 1.0f) * 66.0f)), 57.0f, 2.8f, PC_C(NV_C_ACCENT), 1.0f);
    pcDisco((130.0f + (fmodf((0.6667f + pcFase), 1.0f) * 66.0f)), 57.0f, 2.8f, PC_C(NV_C_ACCENT), 1.0f);
  }
  pcIcone("aj_hard-drive", 222.0f, 32.0f, 46.0f, PC_C(NV_C_GLASS_FG), pcMi(0.25f, 1.0f, t0));
  pcTexto(200.0f, 100.0f, 92.0f, i18n("Pasta da rede"), 9.5f, PC_C(NV_C_GLASS_FG), pcMi(0.35f, 0.9f, t0), 600, 1, NULL);
  pcRet(24.0f, 174.0f, 272.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), 0.13f);
  pcTexto(36.0f, 139.0f, 170.0f, i18n("Caminho"), 8.5f, PC_C(NV_C_GLASS_FG), 0.55f, 500, 0, NULL);
  pcTexto(36.0f, 152.0f, 250.0f, i18n("\\\\servidor\\gravações"), 12.0f, PC_C(NV_C_GLASS_FG), pcMi(0.4f, 1.0f, t0), 600, 0, NULL);
  if (pcFoco(1, AJ_DVR_SMB_ATIVO)) {
    pcZ(128.0f, 46.0f, 70.0f, 22.0f, 6.0f);
  }
  if (pcFoco(1, AJ_DVR_SMB_HOST)) {
    pcZ(34.0f, 150.0f, 58.0f, 17.0f, 6.0f);
  }
  if (pcFoco(1, AJ_DVR_SMB_SHARE)) {
    pcZ(94.0f, 150.0f, 72.0f, 17.0f, 6.0f);
  }
  if (pcFoco(2, AJ_DVR_SMB_USER, AJ_DVR_SMB_PASS)) {
    pcZ(24.0f, 132.0f, 272.0f, 42.0f, 9.0f);
  }
  if (pcFoco(1, AJ_DVR_SMB_TESTAR)) {
    pcZ(214.0f, 26.0f, 62.0f, 58.0f, 6.0f);
  }
}
static void pc_canal(void) {
  int t0 = pcV(AJ_TIMESHIFT_LOCAL) > 0.5f;
  pcDisco(52.0f, 56.0f, 22.0f, PC_C(NV_C_GLASS_FG), 0.12f);
  pcIcone("aj_user-round", 41.0f, 45.0f, 22.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTraco("M78 56H98", PC_C(NV_C_GLASS_FG), 1.8f, 0.35f);
  pcTexto(16.0f, 86.0f, 72.0f, i18n("Conta"), 10.5f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 1, NULL);
  pcTexto(14.0f, 102.0f, 76.0f, i18n("entra"), 8.5f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 1, NULL);
  if (pcFoco(1, AJ_LIVETV_DIAG)) {
    pcZ(30.0f, 34.0f, 44.0f, 44.0f, 22.0f);
  }
  pcDisco(124.0f, 56.0f, 22.0f, PC_C(NV_C_GLASS_FG), 0.12f);
  pcIcone("aj_wifi", 113.0f, 45.0f, 22.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTraco("M150 56H170", PC_C(NV_C_GLASS_FG), 1.8f, 0.35f);
  pcTexto(88.0f, 86.0f, 72.0f, i18n("Rede"), 10.5f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 1, NULL);
  pcTexto(86.0f, 102.0f, 76.0f, i18n("responde"), 8.5f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 1, NULL);
  if (pcFoco(1, AJ_LIVETV_ESPERA)) {
    pcZ(102.0f, 34.0f, 44.0f, 44.0f, 22.0f);
  }
  pcDisco(196.0f, 56.0f, 22.0f, PC_C(NV_C_GLASS_FG), 0.12f);
  pcIcone("aj_file-video", 185.0f, 45.0f, 22.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTraco("M222 56H242", PC_C(NV_C_GLASS_FG), 1.8f, 0.35f);
  pcTexto(160.0f, 86.0f, 72.0f, i18n("Formato"), 10.5f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 1, NULL);
  pcTexto(158.0f, 102.0f, 76.0f, pcX(AJ_LIVETV_FORMATO), 8.5f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 1, NULL);
  if (pcFoco(2, AJ_LIVETV_FORMATO, AJ_LIVETV_PROXY)) {
    pcZ(174.0f, 34.0f, 44.0f, 44.0f, 22.0f);
  }
  pcDisco(268.0f, 56.0f, 22.0f, PC_C(NV_C_GLASS_FG), 0.12f);
  pcIcone("aj_monitor-play", 257.0f, 45.0f, 22.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(232.0f, 86.0f, 72.0f, i18n("Player"), 10.5f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 1, NULL);
  pcTexto(230.0f, 102.0f, 76.0f, pcX(AJ_LIVETV_RES), 8.5f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 1, NULL);
  if (pcFoco(2, AJ_LIVETV_MODO, AJ_LIVETV_RES)) {
    pcZ(246.0f, 34.0f, 44.0f, 44.0f, 22.0f);
  }
  pcTexto(24.0f, 132.0f, 170.0f, i18n("Ao vivo"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 0, NULL);
  pcRet(24.0f, 148.0f, 272.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.2f);
  pcRet(24.0f, 148.0f, fmaxf(0.0f, pcMi(272.0f, 190.0f, pcV(AJ_TIMESHIFT_LOCAL))), 4.0f, 2.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcDisco((24.0f + pcMi(272.0f, 190.0f, pcV(AJ_TIMESHIFT_LOCAL))), 150.0f, 5.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(24.0f, 166.0f, 272.0f, (t0 ? i18n("pode pausar e voltar") : i18n("sempre no ponto atual")), 9.5f, PC_C(NV_C_GLASS_FG), 0.8f, 500, 0, NULL);
  if (pcFoco(1, AJ_TIMESHIFT_LOCAL)) {
    pcZ(22.0f, 142.0f, 276.0f, 16.0f, 6.0f);
  }
}
static void pc_layout(void) {
  int t0 = pcV(AJ_LANDSCAPE) > 0.5f;
  float t1 = pcOuN((float)(pcIgual(pcR(AJ_FUNDO_DIN), "Cor")), (pcFoco(1, AJ_FUNDO_DIN_COR) ? 1.0f : 0.0f));
  pcRet(0.0f, 0.0f, 320.0f, 200.0f, 0.0f, PC_C(NV_C_SOLID_INFO), 1.0f);
  if (t1 != 0.0f) {
    pcRet(0.0f, 0.0f, 320.0f, 200.0f, 0.0f, pcCor(pcR(AJ_FUNDO_DIN_COR), PC_C(NV_C_GLASS_FG)), 0.42f);
  }
  pcArte(0.0f, 0.0f, 320.0f, 118.0f, 0.0f, 0, 0.95f, 0);
  pcRet(0.0f, 0.0f, 320.0f, 118.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.25f);
  pcArte(20.0f, 58.0f, 100.0f, 16.0f, 0.0f, 9, 1.0f, 1);
  pcRet(20.0f, 82.0f, 118.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), 0.7f);
  pcRet(20.0f, 90.0f, 86.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), 0.7f);
  pcTexto(20.0f, 126.0f, 170.0f, i18n("Em alta"), 10.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  if (t0) {
    pcArte(20.0f, 142.0f, (t0 ? 68.0f : 43.0f), (t0 ? ((t0 ? 68.0f : 43.0f) * 0.5625f) : ((t0 ? 68.0f : 43.0f) * 1.5f)), 4.0f, (int)(t0 ? 0.0f : 1.0f), 1.0f, 0);
    pcArte((20.0f + (t0 ? 74.0f : 49.0f)), 142.0f, (t0 ? 68.0f : 43.0f), (t0 ? ((t0 ? 68.0f : 43.0f) * 0.5625f) : ((t0 ? 68.0f : 43.0f) * 1.5f)), 4.0f, (int)(t0 ? 7.0f : 2.0f), 1.0f, 0);
    pcArte((20.0f + (2.0f * (t0 ? 74.0f : 49.0f))), 142.0f, (t0 ? 68.0f : 43.0f), (t0 ? ((t0 ? 68.0f : 43.0f) * 0.5625f) : ((t0 ? 68.0f : 43.0f) * 1.5f)), 4.0f, (int)(t0 ? 8.0f : 3.0f), 1.0f, 0);
    pcArte((20.0f + (3.0f * (t0 ? 74.0f : 49.0f))), 142.0f, (t0 ? 68.0f : 43.0f), (t0 ? ((t0 ? 68.0f : 43.0f) * 0.5625f) : ((t0 ? 68.0f : 43.0f) * 1.5f)), 4.0f, (int)(t0 ? 6.0f : 4.0f), 1.0f, 0);
  } else {
    pcArte(20.0f, 142.0f, (t0 ? 68.0f : 43.0f), (t0 ? ((t0 ? 68.0f : 43.0f) * 0.5625f) : ((t0 ? 68.0f : 43.0f) * 1.5f)), 4.0f, (int)(t0 ? 0.0f : 1.0f), 1.0f, 0);
    pcArte((20.0f + (t0 ? 74.0f : 49.0f)), 142.0f, (t0 ? 68.0f : 43.0f), (t0 ? ((t0 ? 68.0f : 43.0f) * 0.5625f) : ((t0 ? 68.0f : 43.0f) * 1.5f)), 4.0f, (int)(t0 ? 7.0f : 2.0f), 1.0f, 0);
    pcArte((20.0f + (2.0f * (t0 ? 74.0f : 49.0f))), 142.0f, (t0 ? 68.0f : 43.0f), (t0 ? ((t0 ? 68.0f : 43.0f) * 0.5625f) : ((t0 ? 68.0f : 43.0f) * 1.5f)), 4.0f, (int)(t0 ? 8.0f : 3.0f), 1.0f, 0);
    pcArte((20.0f + (3.0f * (t0 ? 74.0f : 49.0f))), 142.0f, (t0 ? 68.0f : 43.0f), (t0 ? ((t0 ? 68.0f : 43.0f) * 0.5625f) : ((t0 ? 68.0f : 43.0f) * 1.5f)), 4.0f, (int)(t0 ? 6.0f : 4.0f), 1.0f, 0);
    pcArte((20.0f + (4.0f * (t0 ? 74.0f : 49.0f))), 142.0f, (t0 ? 68.0f : 43.0f), (t0 ? ((t0 ? 68.0f : 43.0f) * 0.5625f) : ((t0 ? 68.0f : 43.0f) * 1.5f)), 4.0f, 5, 1.0f, 0);
    pcArte((20.0f + (5.0f * (t0 ? 74.0f : 49.0f))), 142.0f, (t0 ? 68.0f : 43.0f), (t0 ? ((t0 ? 68.0f : 43.0f) * 0.5625f) : ((t0 ? 68.0f : 43.0f) * 1.5f)), 4.0f, 1, 1.0f, 0);
  }
  if (pcFoco(1, AJ_HOME_LAYOUT)) {
    pcZ(5.0f, 5.0f, 310.0f, 190.0f, 8.0f);
  }
  if (pcFoco(1, AJ_LANDSCAPE)) {
    pcZ(18.0f, 140.0f, 284.0f, (t0 ? 42.0f : 58.0f), 6.0f);
  }
  if (pcFoco(2, AJ_FUNDO_DIN, AJ_FUNDO_DIN_COR)) {
    pcZ(5.0f, 5.0f, 310.0f, 110.0f, 8.0f);
  }
}
static void pc_destaque(void) {
  int t0 = pcV(AJ_HERO_CHEIO) > 0.5f;
  int t1 = pcV(AJ_HERO_SINOPSE_TAM) > 1.0f;
  pcRet(0.0f, 0.0f, 320.0f, 200.0f, 0.0f, PC_C(NV_C_GLASS_SOLID), 1.0f);
  if (t0) {
    pcArte(0.0f, 0.0f, 320.0f, 200.0f, 0.0f, 0, pcV(AJ_HERO), 0);
  } else {
    pcArte(20.0f, 14.0f, 280.0f, 112.0f, 9.0f, 0, pcMi(0.1f, 1.0f, pcV(AJ_HERO)), 0);
  }
  pcRet(0.0f, 0.0f, 320.0f, 200.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t0 ? 0.35f : 0.1f));
  pcArte(32.0f, 60.0f, pcMi(90.0f, 140.0f, pcCl((pcV(AJ_HERO_TAMANHO) / 2.0f))), 20.0f, 0.0f, 9, pcV(AJ_HERO), 1);
  if (t1) {
    pcRet(32.0f, 90.0f, 170.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), (0.75f * pcV(AJ_HERO)));
    pcRet(32.0f, 98.0f, 150.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), (0.75f * pcV(AJ_HERO)));
    pcRet(32.0f, 106.0f, 120.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), (0.75f * pcV(AJ_HERO)));
  } else {
    pcRet(32.0f, 90.0f, 150.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), (0.75f * pcV(AJ_HERO)));
    pcRet(32.0f, 98.0f, 110.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), (0.75f * pcV(AJ_HERO)));
  }
  pcDisco(146.0f, 120.0f, 1.8f, PC_C(NV_C_GLASS_FG), (0.4f * pcV(AJ_HERO)));
  pcDisco(154.0f, 120.0f, 2.6f, PC_C(NV_C_GLASS_FG), pcV(AJ_HERO));
  pcDisco(162.0f, 120.0f, 1.8f, PC_C(NV_C_GLASS_FG), (0.4f * pcV(AJ_HERO)));
  pcDisco(170.0f, 120.0f, 1.8f, PC_C(NV_C_GLASS_FG), (0.4f * pcV(AJ_HERO)));
  pcDisco(178.0f, 120.0f, 1.8f, PC_C(NV_C_GLASS_FG), (0.4f * pcV(AJ_HERO)));
  pcArte(20.0f, 140.0f, 43.0f, 64.5f, 4.0f, 2, 1.0f, 0);
  pcArte(69.0f, 140.0f, 43.0f, 64.5f, 4.0f, 3, 1.0f, 0);
  pcArte(118.0f, 140.0f, 43.0f, 64.5f, 4.0f, 4, 1.0f, 0);
  pcArte(167.0f, 140.0f, 43.0f, 64.5f, 4.0f, 5, 1.0f, 0);
  pcArte(216.0f, 140.0f, 43.0f, 64.5f, 4.0f, 1, 1.0f, 0);
  pcArte(265.0f, 140.0f, 43.0f, 64.5f, 4.0f, 2, 1.0f, 0);
  if (pcFoco(1, AJ_HERO)) {
    pcZ(20.0f, 14.0f, 280.0f, 112.0f, 9.0f);
  }
  if (pcFoco(1, AJ_HERO_CHEIO)) {
    pcZ(5.0f, 5.0f, 310.0f, 190.0f, 8.0f);
  }
  if (pcFoco(1, AJ_HERO_TAMANHO)) {
    pcZ(30.0f, 56.0f, 140.0f, 26.0f, 6.0f);
  }
  if (pcFoco(1, AJ_HERO_SINOPSE_TAM)) {
    pcZ(30.0f, 87.0f, 174.0f, 26.0f, 6.0f);
  }
  if (pcFoco(3, AJ_HERO_LISTA, AJ_HERO_TRANSICAO, AJ_HERO_CATALOGOS)) {
    pcZ(140.0f, 115.0f, 46.0f, 10.0f, 6.0f);
  }
}
static void pc_dadosdestaque(void) {
  int t0 = pcV(AJ_HERO_PASTA_DETALHES) > 0.5f;
  pcArte(0.0f, 0.0f, 320.0f, 200.0f, 0.0f, 0, 1.0f, 0);
  pcRet(0.0f, 0.0f, 320.0f, 200.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.5f);
  pcArte(24.0f, 36.0f, 170.0f, 28.0f, 0.0f, 9, 1.0f, 1);
  pcTexto(24.0f, 80.0f, 96.0f, i18n("Ficção científica"), 11.0f, PC_C(NV_C_GLASS_FG), pcMi(0.12f, 1.0f, pcV(AJ_HERO_GENERO)), 600, 0, NULL);
  pcTexto(126.0f, 80.0f, 34.0f, "2024", 11.0f, PC_C(NV_C_GLASS_FG), pcMi(0.12f, 1.0f, pcV(AJ_HERO_ANO)), 600, 0, NULL);
  pcTexto(160.0f, 80.0f, 70.0f, i18n("2 h 46 min"), 11.0f, PC_C(NV_C_GLASS_FG), pcMi(0.12f, 1.0f, pcV(AJ_HERO_DURACAO)), 600, 0, NULL);
  pcTexto(228.0f, 80.0f, 60.0f, "IMDb 8,5", 11.0f, PC_C(NV_C_GLASS_FG), pcMi(0.12f, 1.0f, pcV(AJ_HERO_NOTAS)), 700, 0, NULL);
  pcRet(24.0f, 104.0f, 232.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), pcMi(0.12f, 0.8f, pcV(AJ_HERO_SINOPSE)));
  pcRet(24.0f, 112.0f, 214.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), pcMi(0.12f, 0.8f, pcV(AJ_HERO_SINOPSE)));
  pcRet(24.0f, 120.0f, 150.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), pcMi(0.12f, 0.8f, pcV(AJ_HERO_SINOPSE)));
  if (t0) {
    pcDisco(28.0f, 154.0f, 2.8f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  } else {
    pcAnel(28.0f, 154.0f, 2.4f, PC_C(NV_C_GLASS_FG), 1.2f, 0.5f);
  }
  pcTexto(36.0f, 149.0f, 126.0f, i18n("Pasta · 18 títulos"), 9.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 600.0f : 500.0f), 0, NULL);
  if (pcFoco(1, AJ_HERO_GENERO)) {
    pcZ(22.0f, 78.0f, 92.0f, 16.0f, 6.0f);
  }
  if (pcFoco(1, AJ_HERO_ANO)) {
    pcZ(124.0f, 78.0f, 28.0f, 16.0f, 6.0f);
  }
  if (pcFoco(1, AJ_HERO_DURACAO)) {
    pcZ(158.0f, 78.0f, 62.0f, 16.0f, 6.0f);
  }
  if (pcFoco(1, AJ_HERO_NOTAS)) {
    pcZ(226.0f, 78.0f, 54.0f, 16.0f, 6.0f);
  }
  if (pcFoco(1, AJ_HERO_SINOPSE)) {
    pcZ(22.0f, 101.0f, 236.0f, 26.0f, 6.0f);
  }
  if (pcFoco(1, AJ_HERO_PASTA_DETALHES)) {
    pcZ(24.0f, 146.0f, 106.0f, 16.0f, 8.0f);
  }
}
static void pc_fileiras(void) {
  float t0 = pcMi(2.0f, 11.0f, pcV(AJ_ESPACO_FILEIRAS));
  float t1 = pcMi(3.0f, 14.0f, pcV(AJ_ESPACO_TITULOS));
  float t2 = (12.0f + (54.0f + t0));
  float t3 = (12.0f + (2.0f * (54.0f + t0)));
  pcTexto(20.0f, 24.0f, 14.0f, "1", 13.0f, PC_C(NV_C_GLASS_FG), 0.5f, 700, 0, NULL);
  pcTexto(40.0f, 10.0f, 170.0f, i18n("Continuar assistindo"), 9.5f, PC_C(NV_C_GLASS_FG), 0.95f, 700, 0, NULL);
  pcArte(40.0f, 24.0f, 34.0f, 40.0f, 4.0f, 1, 1.0f, 0);
  pcArte((40.0f + (34.0f + t1)), 24.0f, 34.0f, 40.0f, 4.0f, 2, 1.0f, 0);
  pcArte((40.0f + (2.0f * (34.0f + t1))), 24.0f, 34.0f, 40.0f, 4.0f, 3, 1.0f, 0);
  pcArte((40.0f + (3.0f * (34.0f + t1))), 24.0f, 34.0f, 40.0f, 4.0f, 4, 1.0f, 0);
  pcArte((40.0f + (4.0f * (34.0f + t1))), 24.0f, 34.0f, 40.0f, 4.0f, 5, 1.0f, 0);
  pcArte((40.0f + (5.0f * (34.0f + t1))), 24.0f, 34.0f, 40.0f, 4.0f, 1, 1.0f, 0);
  pcArte((40.0f + (6.0f * (34.0f + t1))), 24.0f, 34.0f, 40.0f, 4.0f, 2, 1.0f, 0);
  if (pcFoco(1, AJ_ESPACO_FILEIRAS)) {
    pcZ(40.0f, 65.0f, 250.0f, (t0 - 2.0f), 6.0f);
  }
  pcTexto(20.0f, (t2 + 12.0f), 14.0f, "2", 13.0f, PC_C(NV_C_GLASS_FG), 0.5f, 700, 0, NULL);
  pcTexto(40.0f, (t2 - 2.0f), 170.0f, i18n("Em alta"), 9.5f, PC_C(NV_C_GLASS_FG), 0.95f, 700, 0, NULL);
  pcArte(40.0f, (t2 + 12.0f), 34.0f, 40.0f, 4.0f, 3, 1.0f, 0);
  pcArte((40.0f + (34.0f + t1)), (t2 + 12.0f), 34.0f, 40.0f, 4.0f, 4, 1.0f, 0);
  pcArte((40.0f + (2.0f * (34.0f + t1))), (t2 + 12.0f), 34.0f, 40.0f, 4.0f, 5, 1.0f, 0);
  pcArte((40.0f + (3.0f * (34.0f + t1))), (t2 + 12.0f), 34.0f, 40.0f, 4.0f, 1, 1.0f, 0);
  pcArte((40.0f + (4.0f * (34.0f + t1))), (t2 + 12.0f), 34.0f, 40.0f, 4.0f, 2, 1.0f, 0);
  pcArte((40.0f + (5.0f * (34.0f + t1))), (t2 + 12.0f), 34.0f, 40.0f, 4.0f, 3, 1.0f, 0);
  pcArte((40.0f + (6.0f * (34.0f + t1))), (t2 + 12.0f), 34.0f, 40.0f, 4.0f, 4, 1.0f, 0);
  if (pcFoco(1, AJ_ESPACO_FILEIRAS)) {
    pcZ(40.0f, (t2 + 53.0f), 250.0f, (t0 - 2.0f), 6.0f);
  }
  pcTexto(20.0f, (t3 + 12.0f), 14.0f, "3", 13.0f, PC_C(NV_C_GLASS_FG), 0.5f, 700, 0, NULL);
  pcTexto(40.0f, (t3 - 2.0f), 170.0f, i18n("Minha lista"), 9.5f, PC_C(NV_C_GLASS_FG), 0.95f, 700, 0, NULL);
  pcArte(40.0f, (t3 + 12.0f), 34.0f, 40.0f, 4.0f, 5, 1.0f, 0);
  pcArte((40.0f + (34.0f + t1)), (t3 + 12.0f), 34.0f, 40.0f, 4.0f, 1, 1.0f, 0);
  pcArte((40.0f + (2.0f * (34.0f + t1))), (t3 + 12.0f), 34.0f, 40.0f, 4.0f, 2, 1.0f, 0);
  pcArte((40.0f + (3.0f * (34.0f + t1))), (t3 + 12.0f), 34.0f, 40.0f, 4.0f, 3, 1.0f, 0);
  pcArte((40.0f + (4.0f * (34.0f + t1))), (t3 + 12.0f), 34.0f, 40.0f, 4.0f, 4, 1.0f, 0);
  pcArte((40.0f + (5.0f * (34.0f + t1))), (t3 + 12.0f), 34.0f, 40.0f, 4.0f, 5, 1.0f, 0);
  pcArte((40.0f + (6.0f * (34.0f + t1))), (t3 + 12.0f), 34.0f, 40.0f, 4.0f, 1, 1.0f, 0);
  if (pcFoco(2, AJ_FIL_ORDEM, AJ_FIL_LIMITE)) {
    pcZ(17.0f, 20.0f, 16.0f, 150.0f, 6.0f);
  }
  if (pcFoco(1, AJ_ESPACO_TITULOS)) {
    pcZ(74.0f, 26.0f, t1, 40.0f, 6.0f);
  }
  if (pcFoco(1, AJ_ITENS_FILEIRA)) {
    pcZ(40.0f, 26.0f, 262.0f, 40.0f, 6.0f);
  }
  if (pcFoco(2, AJ_TITULO_FIL, AJ_ABAS_ESTILO)) {
    pcZ(38.0f, 11.0f, 108.0f, 13.0f, 6.0f);
  }
  if (pcFoco(1, AJ_PALCO_FUNDO)) {
    pcZ(5.0f, 5.0f, 310.0f, 190.0f, 8.0f);
  }
}
static void pc_oqueentra(void) {
  int t0 = pcV(AJ_OCULTAR_NLANC) > 0.5f;
  int t1 = pcV(AJ_OCULTAR_FILMES_VISTOS) > 0.5f;
  int t2 = (1.0f - pcV(AJ_BIB_HOME)) > 0.5f;
  pcTexto(24.0f, 14.0f, 272.0f, i18n("O que aparece na Tela inicial"), 10.0f, PC_C(NV_C_GLASS_FG), 0.7f, 600, 0, NULL);
  pcArte(24.0f, 38.0f, 62.0f, 93.0f, 6.0f, 1, pcMi(1.0f, 0.12f, pcV(AJ_OCULTAR_NLANC)), 0);
  if (t0) {
    pcBorda(24.0f, 38.0f, 62.0f, 93.0f, 6.0f, PC_C(NV_C_GLASS_FG), 1.0f, 0.35f);
    pcIcone("aj_eye-off", 46.0f, 75.0f, 18.0f, PC_C(NV_C_GLASS_FG), 0.8f);
  } else {
    pcDisco(76.0f, 120.0f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
    pcTraco("M73 120L75 122.6L79.4 117.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  }
  pcTexto(20.0f, 140.0f, 70.0f, i18n("Não lançado"), 9.0f, PC_C(NV_C_GLASS_FG), pcMi(1.0f, 0.55f, pcV(AJ_OCULTAR_NLANC)), 600, 1, NULL);
  if (pcFoco(1, AJ_OCULTAR_NLANC)) {
    pcZ(24.0f, 38.0f, 62.0f, 93.0f, 6.0f);
  }
  pcArte(94.0f, 38.0f, 62.0f, 93.0f, 6.0f, 2, pcMi(1.0f, 0.12f, pcV(AJ_OCULTAR_FILMES_VISTOS)), 0);
  if (t1) {
    pcBorda(94.0f, 38.0f, 62.0f, 93.0f, 6.0f, PC_C(NV_C_GLASS_FG), 1.0f, 0.35f);
    pcIcone("aj_eye-off", 116.0f, 75.0f, 18.0f, PC_C(NV_C_GLASS_FG), 0.8f);
  } else {
    pcDisco(146.0f, 120.0f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
    pcTraco("M143 120L145 122.6L149.4 117.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  }
  pcTexto(90.0f, 140.0f, 70.0f, i18n("Já assistido"), 9.0f, PC_C(NV_C_GLASS_FG), pcMi(1.0f, 0.55f, pcV(AJ_OCULTAR_FILMES_VISTOS)), 600, 1, NULL);
  if (pcFoco(1, AJ_OCULTAR_FILMES_VISTOS)) {
    pcZ(94.0f, 38.0f, 62.0f, 93.0f, 6.0f);
  }
  pcArte(164.0f, 38.0f, 62.0f, 93.0f, 6.0f, 4, pcMi(1.0f, 0.12f, (1.0f - pcV(AJ_BIB_HOME))), 0);
  if (t2) {
    pcBorda(164.0f, 38.0f, 62.0f, 93.0f, 6.0f, PC_C(NV_C_GLASS_FG), 1.0f, 0.35f);
    pcIcone("aj_eye-off", 186.0f, 75.0f, 18.0f, PC_C(NV_C_GLASS_FG), 0.8f);
  } else {
    pcDisco(216.0f, 120.0f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
    pcTraco("M213 120L215 122.6L219.4 117.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  }
  pcTexto(160.0f, 140.0f, 70.0f, i18n("Da Biblioteca"), 9.0f, PC_C(NV_C_GLASS_FG), pcMi(1.0f, 0.55f, (1.0f - pcV(AJ_BIB_HOME))), 600, 1, NULL);
  if (pcFoco(1, AJ_BIB_HOME)) {
    pcZ(164.0f, 38.0f, 62.0f, 93.0f, 6.0f);
  }
  pcArte(234.0f, 38.0f, 62.0f, 93.0f, 6.0f, 5, 1.0f, 0);
  pcDisco(286.0f, 120.0f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  pcTraco("M283 120L285 122.6L289.4 117.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  pcTexto(230.0f, 140.0f, 70.0f, i18n("Dos amigos"), 9.0f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 1, NULL);
  if (pcFoco(1, AJ_AMIGOS_ESTILO)) {
    pcZ(234.0f, 38.0f, 62.0f, 93.0f, 6.0f);
  }
  if (pcFoco(1, AJ_CURADORIA_URL)) {
    pcZ(24.0f, 12.0f, 160.0f, 15.0f, 6.0f);
  }
}
static void pc_nocartaz(void) {
  int t0 = pcV(AJ_NOME_ADDON) > 0.5f;
  int t1 = pcV(AJ_SUFIXO_TIPO) > 0.5f;
  int t2 = pcV(AJ_NOTAS_HOME) == 0.0f;
  int t3 = pcV(AJ_SELO_VISTO) != 1.0f;
  int t4 = pcV(AJ_ROTULOS) > 0.5f;
  pcTexto(24.0f, 16.0f, 60.0f, i18n("Em alta"), 14.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcTexto(80.0f, 19.0f, 90.0f, (t0 ? "· AIOMetadata" : ""), 10.0f, PC_C(NV_C_GLASS_FG), 0.65f, 500, 0, NULL);
  pcTexto(158.0f, 19.0f, 170.0f, (t1 ? pcJ(3, "· ", i18n("Filmes"), "") : ""), 10.0f, PC_C(NV_C_GLASS_FG), 0.65f, 500, 0, NULL);
  pcArte(24.0f, 42.0f, 88.0f, 132.0f, 8.0f, 1, 1.0f, 0);
  pcArte(122.0f, 42.0f, 88.0f, 132.0f, 8.0f, 2, 0.5f, 0);
  pcArte(220.0f, 42.0f, 88.0f, 132.0f, 8.0f, 3, 0.5f, 0);
  if (t2) {
    pcRet(30.0f, 48.0f, 38.0f, 17.0f, 5.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.8f);
    pcTexto(30.0f, 51.5f, 38.0f, "★ 8,5", 9.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  }
  if (t3) {
    pcDisco(101.0f, 53.0f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
    pcTraco("M98 53L100 55.6L104.4 50.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  }
  if (t4) {
    pcTexto(24.0f, 179.0f, 100.0f, i18n("Duna: Parte Dois"), 9.5f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 0, NULL);
  }
  if (pcFoco(1, AJ_ROTULOS)) {
    pcZ(24.0f, 177.0f, 86.0f, 15.0f, 6.0f);
  }
  if (pcFoco(1, AJ_NOME_ADDON)) {
    pcZ(78.0f, 16.0f, 78.0f, 16.0f, 6.0f);
  }
  if (pcFoco(1, AJ_SUFIXO_TIPO)) {
    pcZ(156.0f, 16.0f, 42.0f, 16.0f, 6.0f);
  }
  if (pcFoco(1, AJ_NOTAS_HOME)) {
    pcZ(30.0f, 48.0f, 38.0f, 17.0f, 5.0f);
  }
  if (pcFoco(1, AJ_SELO_VISTO)) {
    pcZ(94.0f, 46.0f, 14.0f, 14.0f, 7.0f);
  }
}
static void pc_colecoes(void) {
  pcRet(24.0f, 24.0f, 124.0f, 120.0f, 6.0f, PC_C(NV_C_GLASS_FG), 0.042f);
  pcArte(40.0f, 50.0f, 44.0f, 66.0f, 5.0f, 1, 0.55f, 0);
  pcArte(64.0f, 45.0f, 44.0f, 66.0f, 5.0f, 2, 0.8f, 0);
  pcArte(88.0f, 40.0f, 44.0f, 66.0f, 5.0f, 5, 1.0f, 0);
  pcTexto(38.0f, 122.0f, 108.0f, i18n("Ficção científica"), 10.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcRet(172.0f, 24.0f, 124.0f, 120.0f, 6.0f, PC_C(NV_C_GLASS_FG), 0.042f);
  pcArte(188.0f, 50.0f, 44.0f, 66.0f, 5.0f, 3, 0.55f, 0);
  pcArte(212.0f, 45.0f, 44.0f, 66.0f, 5.0f, 4, 0.8f, 0);
  pcArte(236.0f, 40.0f, 44.0f, 66.0f, 5.0f, 1, 1.0f, 0);
  pcTexto(186.0f, 122.0f, 108.0f, i18n("Heróis"), 10.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcTexto(24.0f, 162.0f, 272.0f, pcJ(2, pcJ(3, "", i18n("Exibição"), ": "), pcX(AJ_COLECAO_EXIBICAO)), 9.5f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 0, NULL);
  if (pcFoco(1, AJ_COLECAO_EXIBICAO)) {
    pcZ(22.0f, 160.0f, 200.0f, 15.0f, 6.0f);
  }
  if (pcFoco(2, AJ_KIT_HOME, AJ_KIT_HOME_REMOVER)) {
    pcZ(24.0f, 24.0f, 272.0f, 120.0f, 9.0f);
  }
}
static void pc_continuar(void) {
  float t0 = pcV(AJ_CW_LIGADO);
  int t1 = pcV(AJ_CW_THUMB) > 0.5f;
  int t2 = pcV(AJ_CW_BLUR_PROX) > 0.5f;
  pcTexto(24.0f, 14.0f, 170.0f, i18n("Continuar assistindo"), 12.0f, PC_C(NV_C_GLASS_FG), pcMi(0.3f, 1.0f, t0), 700, 0, NULL);
  if (t1) {
    pcArte(24.0f, 38.0f, 124.0f, 70.0f, 7.0f, 6, t0, 0);
  } else {
    pcRet(24.0f, 38.0f, 124.0f, 70.0f, 7.0f, PC_C(NV_C_GLASS_FG), (0.1f * t0));
    pcArte(44.0f, 54.0f, 84.0f, 34.0f, 0.0f, 10, t0, 1);
  }
  pcRet(32.0f, 98.0f, 108.0f, 3.5f, 1.7f, PC_C(NV_C_GLASS_FG), (0.35f * t0));
  pcRet(32.0f, 98.0f, 59.4f, 3.5f, 1.7f, PC_C(NV_C_ACCENT), t0);
  pcTexto(24.0f, 116.0f, 124.0f, i18n("Ruptura"), 11.0f, PC_C(NV_C_GLASS_FG), pcMi(0.2f, 1.0f, t0), 700, 0, NULL);
  pcTexto(24.0f, 132.0f, 124.0f, i18n("T2:E4 · faltam 21 min"), 9.0f, PC_C(NV_C_GLASS_FG), pcMi(0.15f, 0.65f, t0), 500, 0, NULL);
  if (t1) {
    pcArte(172.0f, 38.0f, 124.0f, 70.0f, 7.0f, 7, (t0 * (t2 ? 0.18f : 1.0f)), 0);
  } else {
    pcRet(172.0f, 38.0f, 124.0f, 70.0f, 7.0f, PC_C(NV_C_GLASS_FG), (0.1f * t0));
    pcArte(192.0f, 54.0f, 84.0f, 34.0f, 0.0f, 11, t0, 1);
  }
  if (t2) {
    pcIcone("aj_eye-off", 224.0f, 63.0f, 20.0f, PC_C(NV_C_GLASS_FG), t0);
  }
  pcTexto(172.0f, 116.0f, 124.0f, "Andor", 11.0f, PC_C(NV_C_GLASS_FG), pcMi(0.2f, 1.0f, t0), 700, 0, NULL);
  pcTexto(172.0f, 132.0f, 124.0f, i18n("Próximo: T2:E1"), 9.0f, PC_C(NV_C_GLASS_FG), pcMi(0.15f, 0.65f, t0), 500, 0, NULL);
  pcIcone("aj_mouse-pointer-click", 24.0f, 160.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.8f);
  pcTexto(46.0f, 162.0f, 250.0f, pcJ(2, pcJ(3, "", i18n("OK"), ": "), pcX(AJ_CW_OK)), 9.5f, PC_C(NV_C_GLASS_FG), 0.85f, 600, 0, NULL);
  if (pcFoco(1, AJ_CW_LIGADO)) {
    pcZ(20.0f, 12.0f, 280.0f, 132.0f, 9.0f);
  }
  if (pcFoco(3, AJ_CW_THUMB, AJ_CW_ESTILO, AJ_CW_ORDEM)) {
    pcZ(24.0f, 38.0f, 124.0f, 70.0f, 7.0f);
  }
  if (pcFoco(1, AJ_CW_BLUR_PROX)) {
    pcZ(172.0f, 38.0f, 124.0f, 70.0f, 7.0f);
  }
  if (pcFoco(1, AJ_CW_OK)) {
    pcZ(22.0f, 158.0f, 200.0f, 17.0f, 6.0f);
  }
}
static void pc_regrascw(void) {
  float t0 = pcMi(24.0f, 72.0f, pcV(AJ_CW_MINIMO));
  float t1 = pcMi(180.0f, 288.0f, pcV(AJ_CW_CONCLUIDO));
  float t2 = pcV(AJ_CW_PROXIMO);
  int t3 = pcV(AJ_CW_NAO_EXIBIDOS) > 0.5f;
  pcTexto(24.0f, 14.0f, 272.0f, i18n("Quanto do vídeo você viu"), 9.5f, PC_C(NV_C_GLASS_FG), 0.65f, 500, 0, NULL);
  pcRet(24.0f, 64.0f, 272.0f, 10.0f, 5.0f, PC_C(NV_C_GLASS_FG), 0.12f);
  pcRet(t0, 64.0f, fmaxf(0.0f, (t1 - t0)), 10.0f, 3.0f, PC_C(NV_C_ACCENT), 0.9f);
  pcRet(t1, 64.0f, fmaxf(0.0f, (296.0f - t1)), 10.0f, 4.0f, PC_C(NV_C_DOCK_ASSISTINDO), 0.8f);
  pcTexto(24.0f, 82.0f, pcOuN(fmaxf((t0 - 24.0f), 50.0f), 170.0f), i18n("não entra"), 9.0f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 0, NULL);
  pcTexto(t0, 82.0f, pcOuN(fmaxf((t1 - t0), 50.0f), 170.0f), i18n("fica em Continuar"), 9.0f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 1, NULL);
  pcTexto((t1 - 20.0f), 82.0f, pcOuN(fmaxf((316.0f - t1), 50.0f), 170.0f), i18n("visto"), 9.0f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 0, NULL);
  pcTexto((t0 - 20.0f), 44.0f, 40.0f, pcOuS(pcX(AJ_CW_MINIMO), "1%"), 10.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcTexto((t1 - 20.0f), 44.0f, 40.0f, pcOuS(pcX(AJ_CW_CONCLUIDO), "90%"), 10.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcRet(24.0f, 164.0f, 86.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), 0.156f);
  pcTexto(34.0f, 128.0f, 40.0f, "E7", 12.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcTexto(34.0f, 146.0f, 74.0f, i18n("visto"), 9.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f, 600, 0, NULL);
  pcRet(117.0f, 164.0f, 86.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), 0.156f);
  pcTexto(127.0f, 128.0f, 40.0f, "E8", 12.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcTexto(127.0f, 146.0f, 74.0f, (t2 != 0.0f ? i18n("próximo") : ""), 9.0f, PC_C(NV_C_ACCENT), 1.0f, 600, 0, NULL);
  pcRet(210.0f, 164.0f, 86.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), fminf(0.3f, (pcMi(0.03f, 0.1f, pcV(AJ_CW_NAO_EXIBIDOS)) * 1.3f)));
  pcTexto(220.0f, 128.0f, 40.0f, "E9", 12.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcTexto(220.0f, 146.0f, 74.0f, (t3 ? i18n("estreia sexta") : i18n("escondido")), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 600, 0, NULL);
  if (pcFoco(1, AJ_CW_MINIMO)) {
    pcZ((t0 - 12.0f), 40.0f, 24.0f, 38.0f, 6.0f);
  }
  if (pcFoco(1, AJ_CW_CONCLUIDO)) {
    pcZ((t1 - 14.0f), 40.0f, 28.0f, 38.0f, 6.0f);
  }
  if (pcFoco(2, AJ_CW_PROXIMO, AJ_CW_FURTHEST)) {
    pcZ(117.0f, 122.0f, 86.0f, 42.0f, 9.0f);
  }
  if (pcFoco(1, AJ_CW_NAO_EXIBIDOS)) {
    pcZ(210.0f, 122.0f, 86.0f, 42.0f, 9.0f);
  }
  if (pcFoco(2, AJ_CW_RETIDO_TAMBEM, AJ_CW_FONTE)) {
    pcZ(24.0f, 122.0f, 86.0f, 42.0f, 9.0f);
  }
}
static void pc_barra(void) {
  int t0 = pcV(AJ_MENU_TOPO) == 1.0f;
  int t1 = pcV(AJ_RAIL_MODERNA) > 0.5f;
  int t2 = pcV(AJ_RAIL) == 0.0f;
  float t3 = (t2 ? 34.0f : 96.0f);
  pcArte(0.0f, 0.0f, 320.0f, 200.0f, 0.0f, 0, 0.8f, 0);
  pcRet(0.0f, 0.0f, 320.0f, 200.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.45f);
  pcArte(150.0f, 60.0f, 120.0f, 19.0f, 0.0f, 9, 1.0f, 1);
  pcArte(128.0f, 140.0f, 36.0f, 54.0f, 4.0f, 1, 1.0f, 0);
  pcArte(170.0f, 140.0f, 36.0f, 54.0f, 4.0f, 2, 1.0f, 0);
  pcArte(212.0f, 140.0f, 36.0f, 54.0f, 4.0f, 3, 1.0f, 0);
  pcArte(254.0f, 140.0f, 36.0f, 54.0f, 4.0f, 4, 1.0f, 0);
  pcArte(296.0f, 140.0f, 36.0f, 54.0f, 4.0f, 5, 1.0f, 0);
  if (t0) {
    pcRet(60.0f, 10.0f, 200.0f, 24.0f, 12.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.85f);
    pcTexto(74.0f, 17.0f, 60.0f, i18n("Início"), 9.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
    pcTexto(136.0f, 17.0f, 60.0f, i18n("Buscar"), 9.5f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 1, NULL);
    pcTexto(198.0f, 17.0f, 60.0f, i18n("Guia TV"), 9.5f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 1, NULL);
  } else {
    pcRet((t1 ? 10.0f : 0.0f), (t1 ? 14.0f : 0.0f), fmaxf(0.0f, t3), fmaxf(0.0f, (t1 ? 172.0f : 200.0f)), (t1 ? 16.0f : 0.0f), PC_C(NV_C_AJ_FOCO_TINTA), (t1 ? 0.7f : 0.92f));
    pcRet(((t1 ? 10.0f : 0.0f) + 6.0f), 30.0f, fmaxf(0.0f, (t3 - 12.0f)), 24.0f, 8.0f, PC_C(NV_C_GLASS_FG), 0.2f);
    pcIcone("aj_house", ((t1 ? 10.0f : 0.0f) + 10.0f), 35.0f, 14.0f, PC_C(NV_C_GLASS_FG), 1.0f);
    if (t3 > 50.0f) {
      pcRet(((t1 ? 10.0f : 0.0f) + 32.0f), 40.0f, 40.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.9f);
    }
    pcIcone("aj_search", ((t1 ? 10.0f : 0.0f) + 10.0f), 66.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.6f);
    if (t3 > 50.0f) {
      pcRet(((t1 ? 10.0f : 0.0f) + 32.0f), 71.0f, 46.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.4f);
    }
    pcIcone("aj_compass", ((t1 ? 10.0f : 0.0f) + 10.0f), 97.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.6f);
    if (t3 > 50.0f) {
      pcRet(((t1 ? 10.0f : 0.0f) + 32.0f), 102.0f, 48.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.4f);
    }
    pcIcone("aj_tv", ((t1 ? 10.0f : 0.0f) + 10.0f), 128.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.6f);
    if (t3 > 50.0f) {
      pcRet(((t1 ? 10.0f : 0.0f) + 32.0f), 133.0f, 38.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.4f);
    }
    pcIcone("aj_library", ((t1 ? 10.0f : 0.0f) + 10.0f), 159.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.6f);
    if (t3 > 50.0f) {
      pcRet(((t1 ? 10.0f : 0.0f) + 32.0f), 164.0f, 50.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.4f);
    }
  }
  if (pcFoco(1, AJ_MENU_TOPO)) {
    pcZ((t0 ? 60.0f : (t1 ? 10.0f : 2.0f)), (t0 ? 10.0f : 14.0f), (t0 ? 200.0f : t3), (t0 ? 24.0f : 172.0f), 12.0f);
  }
  if (pcFoco(3, AJ_RAIL, AJ_RAIL_MODERNA, AJ_RAIL_BLUR)) {
    pcZ((t1 ? 10.0f : 3.0f), 14.0f, t3, 172.0f, 14.0f);
  }
}
static void pc_atalhos(void) {
  float t0 = pcV(AJ_MENU_EXPLORAR);
  float t1 = pcV(AJ_MENU_GUIA);
  float t2 = pcV(AJ_MENU_ESPORTES);
  float t3 = pcV(AJ_MENU_AGENDA);
  float t4 = pcV(AJ_MENU_PERFIL);
  pcArte(0.0f, 0.0f, 320.0f, 200.0f, 0.0f, 0, 0.6f, 0);
  pcRet(0.0f, 0.0f, 320.0f, 200.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.45f);
  pcArte(150.0f, 60.0f, 120.0f, 19.0f, 0.0f, 9, 1.0f, 1);
  pcArte(128.0f, 140.0f, 36.0f, 54.0f, 4.0f, 1, 1.0f, 0);
  pcArte(170.0f, 140.0f, 36.0f, 54.0f, 4.0f, 2, 1.0f, 0);
  pcArte(212.0f, 140.0f, 36.0f, 54.0f, 4.0f, 3, 1.0f, 0);
  pcArte(254.0f, 140.0f, 36.0f, 54.0f, 4.0f, 4, 1.0f, 0);
  pcArte(296.0f, 140.0f, 36.0f, 54.0f, 4.0f, 5, 1.0f, 0);
  pcRet(0.0f, 0.0f, 122.0f, 200.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.9f);
  pcRet(8.0f, 12.0f, 106.0f, 25.0f, 8.0f, PC_C(NV_C_GLASS_FG), 0.18f);
  pcIcone("aj_house", 16.0f, 17.0f, 15.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(40.0f, 19.0f, 78.0f, i18n("Início"), 10.5f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 0, NULL);
  pcIcone("aj_compass", 16.0f, 47.0f, 15.0f, PC_C(NV_C_GLASS_FG), pcMi(0.16f, 1.0f, t0));
  pcTexto(40.0f, 49.0f, 78.0f, i18n("Explorar"), 10.5f, PC_C(NV_C_GLASS_FG), pcMi(0.2f, 1.0f, t0), 600, 0, NULL);
  if (t0 < 0.5f) {
    pcTraco("M40 55H84", PC_C(NV_C_GLASS_FG), 1.2f, 0.4f);
  }
  if (pcFoco(1, AJ_MENU_EXPLORAR)) {
    pcZ(8.0f, 42.0f, 106.0f, 25.0f, 8.0f);
  }
  pcIcone("aj_tv", 16.0f, 77.0f, 15.0f, PC_C(NV_C_GLASS_FG), pcMi(0.16f, 1.0f, t1));
  pcTexto(40.0f, 79.0f, 78.0f, i18n("Guia TV"), 10.5f, PC_C(NV_C_GLASS_FG), pcMi(0.2f, 1.0f, t1), 600, 0, NULL);
  if (t1 < 0.5f) {
    pcTraco("M40 85H78.5", PC_C(NV_C_GLASS_FG), 1.2f, 0.4f);
  }
  if (pcFoco(1, AJ_MENU_GUIA)) {
    pcZ(8.0f, 72.0f, 106.0f, 25.0f, 8.0f);
  }
  pcIcone("aj_trophy", 16.0f, 107.0f, 15.0f, PC_C(NV_C_GLASS_FG), pcMi(0.16f, 1.0f, t2));
  pcTexto(40.0f, 109.0f, 78.0f, i18n("Esportes"), 10.5f, PC_C(NV_C_GLASS_FG), pcMi(0.2f, 1.0f, t2), 600, 0, NULL);
  if (t2 < 0.5f) {
    pcTraco("M40 115H84", PC_C(NV_C_GLASS_FG), 1.2f, 0.4f);
  }
  if (pcFoco(1, AJ_MENU_ESPORTES)) {
    pcZ(8.0f, 102.0f, 106.0f, 25.0f, 8.0f);
  }
  pcIcone("aj_calendar-days", 16.0f, 137.0f, 15.0f, PC_C(NV_C_GLASS_FG), pcMi(0.16f, 1.0f, t3));
  pcTexto(40.0f, 139.0f, 78.0f, i18n("Agenda"), 10.5f, PC_C(NV_C_GLASS_FG), pcMi(0.2f, 1.0f, t3), 600, 0, NULL);
  if (t3 < 0.5f) {
    pcTraco("M40 145H73", PC_C(NV_C_GLASS_FG), 1.2f, 0.4f);
  }
  if (pcFoco(1, AJ_MENU_AGENDA)) {
    pcZ(8.0f, 132.0f, 106.0f, 25.0f, 8.0f);
  }
  pcIcone("aj_chart-column", 16.0f, 167.0f, 15.0f, PC_C(NV_C_GLASS_FG), pcMi(0.16f, 1.0f, t4));
  pcTexto(40.0f, 169.0f, 78.0f, i18n("Perfil e Stats"), 10.5f, PC_C(NV_C_GLASS_FG), pcMi(0.2f, 1.0f, t4), 600, 0, NULL);
  if (t4 < 0.5f) {
    pcTraco("M40 175H117", PC_C(NV_C_GLASS_FG), 1.2f, 0.4f);
  }
  if (pcFoco(1, AJ_MENU_PERFIL)) {
    pcZ(8.0f, 162.0f, 106.0f, 25.0f, 8.0f);
  }
  pcRet(144.0f, 96.0f, 156.0f, 28.0f, 14.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.85f);
  pcIcone("aj_mic", 154.0f, 102.0f, 16.0f, PC_C(NV_C_GLASS_FG), pcMi(0.3f, 1.0f, pcV(AJ_PECA)));
  pcTexto(178.0f, 105.0f, 120.0f, i18n("Um suspense curto"), 10.0f, PC_C(NV_C_GLASS_FG), pcMi(0.35f, 1.0f, pcV(AJ_PECA)), 500, 0, NULL);
  if (pcFoco(3, AJ_PECA, AJ_PECA_PAREAR, AJ_MIC_BUSCA)) {
    pcZ(144.0f, 96.0f, 156.0f, 28.0f, 14.0f);
  }
}
static void pc_perfis(void) {
  int t0 = pcV(AJ_PS_TAMANHO) > 2.0f;
  float t1 = ((const float[]){ 20.0f, 26.0f, 32.0f })[pcI((t0 ? 1.0f : pcV(AJ_PS_TAMANHO)), 3)];
  int t2 = (pcV(AJ_PS_CONTINUAR) > 0.5f && 1);
  int t3 = (pcV(AJ_PS_CONTINUAR) > 0.5f && 0);
  pcArte(0.0f, 0.0f, 320.0f, 200.0f, 0.0f, 7, 0.55f, 0);
  pcRet(0.0f, 0.0f, 320.0f, 200.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.45f);
  pcTexto(24.0f, 28.0f, 272.0f, i18n("Quem está assistindo?"), 15.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcDisco(70.0f, 98.0f, fmaxf(0.0f, t1), PC_C(NV_C_AVATAR_VIOLET), 1.0f);
  pcTexto(40.0f, (98.0f - (t1 * 0.42f)), 60.0f, "M", (t1 * 0.75f), PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcTexto(30.0f, 138.0f, 80.0f, i18n("Marina"), 11.0f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 1, NULL);
  if (t2) {
    pcTexto(20.0f, 156.0f, 100.0f, i18n("Continuar: Duna"), 9.0f, PC_C(NV_C_GLASS_FG), 0.75f, 500, 1, NULL);
  }
  pcDisco(160.0f, 98.0f, fmaxf(0.0f, t1), PC_C(NV_C_PROFILE_3), 1.0f);
  pcTexto(130.0f, (98.0f - (t1 * 0.42f)), 60.0f, "T", (t1 * 0.75f), PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcTexto(120.0f, 138.0f, 80.0f, "Téo", 11.0f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 1, NULL);
  if (t3) {
    pcTexto(110.0f, 156.0f, 100.0f, i18n("Continuar: Duna"), 9.0f, PC_C(NV_C_GLASS_FG), 0.75f, 500, 1, NULL);
  }
  pcDisco(250.0f, 98.0f, fmaxf(0.0f, t1), PC_C(NV_C_PROFILE_4), 1.0f);
  pcTexto(220.0f, (98.0f - (t1 * 0.42f)), 60.0f, "V", (t1 * 0.75f), PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcTexto(210.0f, 138.0f, 80.0f, i18n("Visita"), 11.0f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 1, NULL);
  if (t3) {
    pcTexto(200.0f, 156.0f, 100.0f, i18n("Continuar: Duna"), 9.0f, PC_C(NV_C_GLASS_FG), 0.75f, 500, 1, NULL);
  }
  if (pcFoco(1, AJ_PS_TAMANHO)) {
    pcZ((70.0f - t1), (98.0f - t1), (t1 * 2.0f), (t1 * 2.0f), t1);
  }
  if (pcFoco(1, AJ_PS_CONTINUAR)) {
    pcZ(22.0f, 154.0f, 96.0f, 15.0f, 6.0f);
  }
  if (pcFoco(1, AJ_PS_FUNDO)) {
    pcZ(5.0f, 5.0f, 310.0f, 190.0f, 8.0f);
  }
}
static void pc_cores(void) {
  float t0 = pcOuN((float)(pcV(AJ_VIDRO) == 1.0f), (float)((pcTem(pcR(AJ_VIDRO), "Sólid") || pcTem(pcR(AJ_VIDRO), "Solid"))));
  int t1 = pcV(AJ_FUNDO) == 2.0f;
  int t2 = pcV(AJ_FOCO_ESTILO) > 0.5f;
  pcArte(0.0f, 0.0f, 320.0f, 200.0f, 0.0f, (int)(t1 ? 7.0f : 0.0f), 1.0f, 0);
  pcRet(0.0f, 0.0f, 320.0f, 200.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.25f);
  pcRet(36.0f, 22.0f, 248.0f, 118.0f, 16.0f, PC_C(NV_C_GLASS_SOLID), (t0 != 0.0f ? 1.0f : pcMi(0.45f, 0.85f, pcCl((1.0f - (pcV(AJ_VIDRO_OPAC) / 4.0f))))));
  pcBorda(36.0f, 22.0f, 248.0f, 118.0f, 16.0f, PC_C(NV_C_GLASS_FG), 1.2f, (0.1f + (0.5f * pcV(AJ_VIDRO_CONTORNO))));
  pcTexto(52.0f, 36.0f, 200.0f, i18n("Assim ficam os painéis"), 11.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcRet(48.0f, 58.0f, 224.0f, 26.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t2 ? 0.0f : 0.18f));
  pcTexto(60.0f, 66.0f, 150.0f, i18n("Item em foco"), 10.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcTexto(60.0f, 96.0f, 170.0f, i18n("Outro item"), 10.0f, PC_C(NV_C_GLASS_FG), 0.8f, 500, 0, NULL);
  pcTexto(60.0f, 116.0f, 170.0f, i18n("Mais um item"), 10.0f, PC_C(NV_C_GLASS_FG), 0.8f, 500, 0, NULL);
  pcRet(60.0f, 156.0f, 200.0f, 30.0f, 15.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.75f);
  pcDisco(80.0f, 171.0f, 9.0f, pcCor(pcR(AJ_TEMA), PC_C(NV_C_AJ_PECA_C8A24B)), 1.0f);
  pcAnel(80.0f, 171.0f, 12.0f, PC_C(NV_C_GLASS_FG), 1.6f, 1.0f);
  pcDisco(112.0f, 171.0f, 7.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcDisco(144.0f, 171.0f, 7.0f, PC_C(NV_C_AJ_PECA_1276CE), 1.0f);
  pcDisco(176.0f, 171.0f, 7.0f, PC_C(NV_C_AJ_PECA_9B54C8), 1.0f);
  pcDisco(208.0f, 171.0f, 7.0f, PC_C(NV_C_AJ_PECA_218649), 1.0f);
  pcDisco(240.0f, 171.0f, 7.0f, PC_C(NV_C_AJ_PECA_B85A09), 1.0f);
  if (pcFoco(3, AJ_TEMA, AJ_ARTE_TOM, AJ_COR_LOGO)) {
    pcZ(60.0f, 156.0f, 200.0f, 30.0f, 15.0f);
  }
  if (pcFoco(5, AJ_VIDRO, AJ_VIDRO_CONTORNO, AJ_VIDRO_OPAC, AJ_VIDRO_FOSCO, AJ_VIDRO_QUALIDADE)) {
    pcZ(36.0f, 22.0f, 248.0f, 118.0f, 16.0f);
  }
  if (pcFoco(1, AJ_FOCO_ESTILO)) {
    pcZ(48.0f, 58.0f, 224.0f, 26.0f, 8.0f);
  }
  if (pcFoco(2, AJ_FUNDO, AJ_SUAVIZAR_DEGRADES)) {
    pcZ(5.0f, 5.0f, 310.0f, 190.0f, 8.0f);
  }
}
static void pc_texto(void) {
  int t0 = pcV(AJ_DET_ESPACO) > 2.0f;
  pcTexto(24.0f, 12.0f, 110.0f, "Aa", 62.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, pcR(AJ_FONTE_UI));
  pcTexto(130.0f, 28.0f, 170.0f, i18n("Fonte"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 0, NULL);
  pcTexto(130.0f, 41.0f, 160.0f, pcOuS(pcX(AJ_FONTE_UI), "Inter"), 15.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcTexto(130.0f, 64.0f, 170.0f, pcOuS(pcX(AJ_ESCALA_TEXTO), "100%"), 10.0f, PC_C(NV_C_GLASS_FG), 0.7f, 500, 0, NULL);
  pcRet(24.0f, 96.0f, 272.0f, 84.0f, 6.0f, PC_C(NV_C_GLASS_FG), 0.0336f);
  pcTexto(36.0f, 104.0f, 200.0f, i18n("Um título na tela"), 13.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcTexto(36.0f, 124.0f, 236.0f, i18n("Texto de apoio, do jeito que você vai ler do sofá."), 9.5f, PC_C(NV_C_GLASS_FG), 0.75f, 500, 0, NULL);
  pcRet(36.0f, 148.0f, 76.0f, fmaxf(0.0f, (((const float[]){ 8.0f, 12.0f, 16.0f })[pcI((t0 ? 1.0f : pcV(AJ_DET_ESPACO)), 3)] + 8.0f)), 5.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcRet(118.0f, 148.0f, 76.0f, fmaxf(0.0f, (((const float[]){ 8.0f, 12.0f, 16.0f })[pcI((t0 ? 1.0f : pcV(AJ_DET_ESPACO)), 3)] + 8.0f)), 5.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcRet(200.0f, 148.0f, 76.0f, fmaxf(0.0f, (((const float[]){ 8.0f, 12.0f, 16.0f })[pcI((t0 ? 1.0f : pcV(AJ_DET_ESPACO)), 3)] + 8.0f)), 5.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  if (pcFoco(1, AJ_FONTE_UI)) {
    pcZ(22.0f, 14.0f, 274.0f, 66.0f, 6.0f);
  }
  if (pcFoco(1, AJ_ESCALA_TEXTO)) {
    pcZ(128.0f, 62.0f, 40.0f, 14.0f, 6.0f);
  }
  if (pcFoco(3, AJ_TAMANHO_UI, AJ_TAMANHO_AJUSTES, AJ_LAYOUT_AJUSTES)) {
    pcZ(24.0f, 96.0f, 272.0f, 84.0f, 9.0f);
  }
  if (pcFoco(1, AJ_DET_ESPACO)) {
    pcZ(34.0f, 144.0f, 246.0f, 30.0f, 6.0f);
  }
}
static void pc_movimento(void) {
  int t0 = (pcTem(pcR(AJ_ANIM), "Reduz") || pcTem(pcR(AJ_ANIM), "Deslig"));
  float t1 = (t0 ? 0.0f : 1.0f);
  float t2 = (1.0f - expf((-5.0f * fmodf((pcFase * 1.6f), 1.0f))));
  int t3 = pcV(AJ_RELOGIO) > 0.5f;
  float t4 = pcV(AJ_RELOGIO_12H);
  pcArte(0.0f, 0.0f, 320.0f, 200.0f, 0.0f, 0, 0.6f, 0);
  pcRet(0.0f, 0.0f, 320.0f, 200.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.45f);
  if (t3) {
    pcRet(218.0f, 14.0f, 86.0f, 30.0f, 15.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.85f);
    pcTexto(218.0f, 21.0f, 86.0f, (t4 != 0.0f ? "9:20 PM" : "21:20"), 14.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  } else {
    pcBorda(218.0f, 14.0f, 86.0f, 30.0f, 15.0f, PC_C(NV_C_GLASS_FG), 1.0f, 0.25f);
  }
  pcTexto(24.0f, 70.0f, 170.0f, pcJ(2, pcJ(3, "", i18n("Animações"), ": "), pcX(AJ_ANIM)), 10.0f, PC_C(NV_C_GLASS_FG), 0.85f, 600, 0, NULL);
  pcRet(24.0f, 104.0f, 272.0f, 44.0f, 12.0f, PC_C(NV_C_GLASS_FG), 0.08f);
  if (t1 != 0.0f) {
    pcRet((30.0f + (fmaxf(0.0f, t2) * 196.0f)), 110.0f, 64.0f, 32.0f, 8.0f, PC_C(NV_C_GLASS_FG), 0.9f);
    pcRet((30.0f + (fmaxf(0.0f, (t2 - 0.06f)) * 196.0f)), 110.0f, 64.0f, 32.0f, 8.0f, PC_C(NV_C_GLASS_FG), 0.25f);
    pcRet((30.0f + (fmaxf(0.0f, (t2 - 0.12f)) * 196.0f)), 110.0f, 64.0f, 32.0f, 8.0f, PC_C(NV_C_GLASS_FG), 0.14f);
    pcRet((30.0f + (fmaxf(0.0f, (t2 - 0.18f)) * 196.0f)), 110.0f, 64.0f, 32.0f, 8.0f, PC_C(NV_C_GLASS_FG), 0.07f);
  } else {
    pcRet(226.0f, 110.0f, 64.0f, 32.0f, 8.0f, PC_C(NV_C_GLASS_FG), 0.9f);
  }
  pcTexto(24.0f, 160.0f, 272.0f, (t1 != 0.0f ? i18n("o foco desliza até o próximo item") : i18n("o foco pula direto para o próximo item")), 9.5f, PC_C(NV_C_GLASS_FG), 0.7f, 500, 0, NULL);
  if (pcFoco(2, AJ_RELOGIO, AJ_RELOGIO_12H)) {
    pcZ(218.0f, 14.0f, 86.0f, 30.0f, 15.0f);
  }
  if (pcFoco(1, AJ_ANIM)) {
    pcZ(24.0f, 104.0f, 272.0f, 44.0f, 12.0f);
  }
}
static void pc_estilopagina(void) {
  int t0 = pcV(AJ_DET_BLUR_NAO_VISTOS) > 0.5f;
  pcArte(0.0f, 0.0f, 320.0f, 116.0f, 0.0f, 0, 1.0f, 0);
  pcRet(0.0f, 0.0f, 320.0f, 116.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.3f);
  pcArte(20.0f, 46.0f, 120.0f, 18.0f, 0.0f, 9, 1.0f, 1);
  pcTexto(20.0f, 72.0f, 170.0f, pcJ(2, pcJ(3, "", i18n("Estilo"), ": "), pcX(AJ_PAGINA_ESTILO)), 9.5f, PC_C(NV_C_GLASS_FG), 0.85f, 600, 0, NULL);
  pcArte(20.0f, 126.0f, 88.0f, 50.0f, 6.0f, 8, 1.0f, 0);
  pcDisco(99.0f, 135.0f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  pcTraco("M96 135L98 137.6L102.4 132.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  pcTexto(20.0f, 181.0f, 90.0f, i18n("E1 · O início"), 9.0f, PC_C(NV_C_GLASS_FG), 0.85f, 600, 0, NULL);
  pcArte(116.0f, 126.0f, 88.0f, 50.0f, 6.0f, 6, (t0 ? 0.12f : 1.0f), 0);
  if (t0) {
    pcIcone("aj_eye-off", 151.0f, 142.0f, 18.0f, PC_C(NV_C_GLASS_FG), 0.85f);
  }
  pcTexto(116.0f, 181.0f, 90.0f, pcJ(2, "E2", (t0 ? pcJ(3, " · ", i18n("Episódio 2"), "") : pcJ(3, " · ", i18n("A carta"), ""))), 9.0f, PC_C(NV_C_GLASS_FG), 0.85f, 600, 0, NULL);
  pcArte(212.0f, 126.0f, 88.0f, 50.0f, 6.0f, 7, (t0 ? 0.12f : 1.0f), 0);
  if (t0) {
    pcIcone("aj_eye-off", 247.0f, 142.0f, 18.0f, PC_C(NV_C_GLASS_FG), 0.85f);
  }
  pcTexto(212.0f, 181.0f, 90.0f, pcJ(2, "E3", (t0 ? pcJ(3, " · ", i18n("Episódio 3"), "") : pcJ(3, " · ", i18n("O cerco"), ""))), 9.0f, PC_C(NV_C_GLASS_FG), 0.85f, 600, 0, NULL);
  pcRet(180.0f, 96.0f, 120.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.2f);
  pcRet(180.0f, 96.0f, 42.0f, 5.0f, 2.5f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  pcTexto(180.0f, 82.0f, 120.0f, i18n("3 de 9 episódios"), 8.5f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 0, NULL);
  if (pcFoco(1, AJ_DET_BLUR_NAO_VISTOS)) {
    pcZ(116.0f, 126.0f, 184.0f, 50.0f, 6.0f);
  }
  if (pcFoco(1, AJ_PAGINA_ESTILO)) {
    pcZ(5.0f, 5.0f, 310.0f, 108.0f, 8.0f);
  }
  if (pcFoco(1, AJ_DET_PROG_TRILHA)) {
    pcZ(178.0f, 80.0f, 124.0f, 24.0f, 6.0f);
  }
}
static void pc_logo(void) {
  int t0 = pcIgual(pcR(AJ_ABERTURA), "Direto");
  float t1 = pcV(AJ_LOGO_APP);
  pcRet(24.0f, 34.0f, 82.0f, 56.0f, 6.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f);
  pcRet(51.0f, 46.0f, 28.0f, 28.0f, 7.0f, PC_C(NV_C_AJ_PECA_26272E), 1.0f);
  pcTexto(51.0f, 56.0f, 28.0f, i18n("Nuvio"), 8.0f, PC_C(NV_C_GLASS_FG), 1.0f, 800, 1, NULL);
  pcTexto(14.0f, 98.0f, 102.0f, i18n("Abre o app"), 9.0f, PC_C(NV_C_GLASS_FG), 0.75f, 600, 1, NULL);
  pcTraco("M108 62H117", PC_C(NV_C_GLASS_FG), 1.6f, 0.5f);
  pcTraco("M113 58L117 62L113 66", PC_C(NV_C_GLASS_FG), 1.6f, 0.5f);
  pcRet(119.0f, 34.0f, 82.0f, 56.0f, 6.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f);
  pcTexto(119.0f, 53.0f, 82.0f, i18n("Nuvio"), 16.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.15f : 1.0f), (int)(t1 != 0.0f ? 500.0f : 800.0f), 1, NULL);
  pcTexto(109.0f, 98.0f, 102.0f, i18n("Marca aparece"), 9.0f, PC_C(NV_C_GLASS_FG), 0.75f, 600, 1, NULL);
  pcTraco("M203 62H212", PC_C(NV_C_GLASS_FG), 1.6f, 0.5f);
  pcTraco("M208 58L212 62L208 66", PC_C(NV_C_GLASS_FG), 1.6f, 0.5f);
  pcRet(214.0f, 34.0f, 82.0f, 56.0f, 6.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f);
  pcArte(214.0f, 34.0f, 82.0f, 56.0f, 6.0f, 0, 1.0f, 0);
  pcTexto(204.0f, 98.0f, 102.0f, i18n("Tela inicial"), 9.0f, PC_C(NV_C_GLASS_FG), 0.75f, 600, 1, NULL);
  pcTexto(24.0f, 128.0f, 170.0f, i18n("Na lista de aplicativos"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 0, NULL);
  pcRet(24.0f, 144.0f, 40.0f, 40.0f, 10.0f, PC_C(NV_C_GLASS_FG), 0.12f);
  pcRet(76.0f, 144.0f, 40.0f, 40.0f, 10.0f, PC_C(NV_C_AJ_PECA_26272E), 1.0f);
  pcBorda(76.0f, 144.0f, 40.0f, 40.0f, 10.0f, PC_C(NV_C_GLASS_FG), 1.2f, 0.5f);
  pcTexto(76.0f, 158.5f, 40.0f, i18n("Nuvio"), 11.0f, PC_C(NV_C_GLASS_FG), 1.0f, 800, 1, NULL);
  pcRet(128.0f, 144.0f, 40.0f, 40.0f, 10.0f, PC_C(NV_C_GLASS_FG), 0.12f);
  pcRet(180.0f, 144.0f, 40.0f, 40.0f, 10.0f, PC_C(NV_C_GLASS_FG), 0.12f);
  pcRet(232.0f, 144.0f, 40.0f, 40.0f, 10.0f, PC_C(NV_C_GLASS_FG), 0.12f);
  if (pcFoco(1, AJ_ABERTURA)) {
    pcZ(22.0f, 32.0f, 274.0f, 60.0f, 8.0f);
  }
  if (pcFoco(1, AJ_LOGO_APP)) {
    pcZ(119.0f, 34.0f, 82.0f, 56.0f, 6.0f);
  }
  if (pcFoco(1, AJ_ICONE_APP)) {
    pcZ(76.0f, 144.0f, 40.0f, 40.0f, 10.0f);
  }
}
static void pc_descanso(void) {
  float t0 = pcV(AJ_ESMAECER);
  int t1 = pcV(AJ_DESCANSO_ESTILO) == 0.0f;
  int t2 = pcV(AJ_DESCANSO_ESTILO) == 1.0f;
  int t3 = (t0 != 0.0f && (pcV(AJ_DESCANSO_ESTILO) == 0.0f));
  pcRet(21.0f, 13.0f, 136.0f, 80.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcArte(24.0f, 16.0f, 130.0f, 74.0f, 5.0f, 0, 1.0f, 0);
  pcTexto(24.0f, 98.0f, 130.0f, i18n("parada"), 9.5f, PC_C(NV_C_GLASS_FG), 0.7f, 500, 1, NULL);
  pcTraco("M162 52H180", PC_C(NV_C_GLASS_FG), 1.6f, 0.7f);
  pcTraco("M176 48L180 52L176 56", PC_C(NV_C_GLASS_FG), 1.6f, 0.7f);
  pcTexto(150.0f, 60.0f, 42.0f, (t0 != 0.0f ? pcX(AJ_ESMAECER) : i18n("nunca")), 9.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcRet(187.0f, 13.0f, 116.0f, 80.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  if (t1) {
    pcArte(190.0f, 16.0f, 110.0f, 74.0f, 5.0f, 8, (t0 != 0.0f ? 0.8f : 0.2f), 0);
    pcTexto(200.0f, 72.0f, 170.0f, "21:20", 11.0f, PC_C(NV_C_GLASS_FG), (t0 != 0.0f ? 1.0f : 0.3f), 700, 0, NULL);
  } else {
    if (t2) {
      pcRet(190.0f, 16.0f, 110.0f, 74.0f, 5.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f);
      pcTexto(190.0f, 40.0f, 110.0f, "21:20", 22.0f, PC_C(NV_C_GLASS_FG), (t0 != 0.0f ? 1.0f : 0.3f), 700, 1, NULL);
    } else {
      pcRet(190.0f, 16.0f, 110.0f, 74.0f, 5.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f);
    }
  }
  pcTexto(187.0f, 98.0f, 116.0f, i18n("descansando"), 9.5f, PC_C(NV_C_GLASS_FG), 0.7f, 500, 1, NULL);
  pcTexto(24.0f, 126.0f, 272.0f, pcJ(2, pcJ(3, "", i18n("Mostra"), ": "), pcX(AJ_DESCANSO_FONTE)), 10.0f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 0, NULL);
  pcArte(24.0f, 142.0f, 40.0f, 48.0f, 4.0f, 1, (t3 ? 1.0f : 0.25f), 0);
  pcArte(70.0f, 142.0f, 40.0f, 48.0f, 4.0f, 2, (t3 ? 1.0f : 0.25f), 0);
  pcArte(116.0f, 142.0f, 40.0f, 48.0f, 4.0f, 3, (t3 ? 1.0f : 0.25f), 0);
  pcArte(162.0f, 142.0f, 40.0f, 48.0f, 4.0f, 4, (t3 ? 1.0f : 0.25f), 0);
  pcArte(208.0f, 142.0f, 40.0f, 48.0f, 4.0f, 5, (t3 ? 1.0f : 0.25f), 0);
  pcArte(254.0f, 142.0f, 40.0f, 48.0f, 4.0f, 1, (t3 ? 1.0f : 0.25f), 0);
  if (pcFoco(1, AJ_ESMAECER)) {
    pcZ(150.0f, 42.0f, 40.0f, 34.0f, 6.0f);
  }
  if (pcFoco(1, AJ_DESCANSO_ESTILO)) {
    pcZ(187.0f, 13.0f, 116.0f, 80.0f, 7.0f);
  }
  if (pcFoco(1, AJ_DESCANSO_FONTE)) {
    pcZ(22.0f, 124.0f, 276.0f, 68.0f, 6.0f);
  }
}
static void pc_modo(void) {
  int t0 = pcV(AJ_INTERFACE_MODO) == 1.0f;
  int t1 = pcV(AJ_INTERFACE_MODO) == 0.0f;
  pcRet(21.0f, 17.0f, 156.0f, 90.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcArte(24.0f, 20.0f, 150.0f, 84.0f, 5.0f, 0, 1.0f, 0);
  pcRet(76.5f, 110.0f, 45.0f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcTexto(24.0f, 118.0f, 150.0f, i18n("TV · controle remoto"), 9.5f, PC_C(NV_C_GLASS_FG), (t0 ? 0.4f : 1.0f), 600, 1, NULL);
  pcRet(222.0f, 14.0f, 50.0f, 92.0f, 9.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcArte(225.0f, 18.0f, 44.0f, 84.0f, 6.0f, 1, (t1 ? 0.35f : 1.0f), 0);
  pcTexto(196.0f, 118.0f, 102.0f, i18n("Celular · toque"), 9.5f, PC_C(NV_C_GLASS_FG), (t1 ? 0.4f : 1.0f), 600, 1, NULL);
  pcRet(40.0f, 142.0f, 21.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.2f);
  pcRet(64.5f, 142.0f, 21.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.2f);
  pcRet(89.0f, 142.0f, 21.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.2f);
  pcRet(113.5f, 142.0f, 21.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.2f);
  pcRet(138.0f, 142.0f, 21.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.2f);
  pcRet(162.5f, 142.0f, 21.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.2f);
  pcRet(187.0f, 142.0f, 21.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.2f);
  pcRet(211.5f, 142.0f, 21.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.2f);
  pcRet(236.0f, 142.0f, 21.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.2f);
  pcRet(260.5f, 142.0f, 21.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.2f);
  pcRet(52.0f, 158.0f, 21.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.2f);
  pcRet(76.5f, 158.0f, 21.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.2f);
  pcRet(101.0f, 158.0f, 21.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.2f);
  pcRet(125.5f, 158.0f, 21.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.2f);
  pcRet(150.0f, 158.0f, 21.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.2f);
  pcRet(174.5f, 158.0f, 21.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.2f);
  pcRet(199.0f, 158.0f, 21.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.2f);
  pcRet(223.5f, 158.0f, 21.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.2f);
  pcRet(248.0f, 158.0f, 21.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.2f);
  pcRet(64.0f, 174.0f, 21.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.2f);
  pcRet(88.5f, 174.0f, 21.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.2f);
  pcRet(113.0f, 174.0f, 21.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.2f);
  pcRet(137.5f, 174.0f, 21.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.2f);
  pcRet(162.0f, 174.0f, 21.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.2f);
  pcRet(186.5f, 174.0f, 21.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.2f);
  pcRet(211.0f, 174.0f, 21.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.2f);
  pcRet(235.5f, 174.0f, 21.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.2f);
  if (pcFoco(1, AJ_INTERFACE_MODO)) {
    pcZ(20.0f, 12.0f, 280.0f, 118.0f, 9.0f);
  }
  if (pcFoco(1, AJ_TECLADO_ANDROID)) {
    pcZ(38.0f, 139.0f, 246.0f, 50.0f, 6.0f);
  }
}
static void pc_pagtitulo(void) {
  float t0 = fminf(2.0f, pcV(AJ_EP_TAMANHO));
  int t1 = pcV(AJ_DET_DATA_CHEIA) > 0.5f;
  int t2 = pcV(AJ_DET_ELENCO_VISTO) > 0.5f;
  pcArte(0.0f, 0.0f, 320.0f, 122.0f, 0.0f, 0, 1.0f, 0);
  pcRet(0.0f, 0.0f, 320.0f, 122.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), (0.75f * pcV(AJ_DET_VEU)));
  pcArte(20.0f, 30.0f, 120.0f, 18.0f, 0.0f, 9, 1.0f, 1);
  pcTexto(20.0f, 58.0f, 170.0f, (t1 ? i18n("29 de fevereiro de 2024") : "2024"), 10.5f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 0, NULL);
  pcTexto(20.0f, 84.0f, 170.0f, pcX(AJ_DET_TOPO), 9.5f, PC_C(NV_C_GLASS_FG), 0.85f, 600, 0, NULL);
  if (t0 < 0.5f) {
    pcArte(20.0f, 130.0f, (t0 < 0.5f ? 52.0f : (t0 < 1.5f ? 64.0f : 94.0f)), ((t0 < 0.5f ? 52.0f : (t0 < 1.5f ? 64.0f : 94.0f)) * 0.56f), 5.0f, 8, 1.0f, 0);
    pcArte((20.0f + ((t0 < 0.5f ? 52.0f : (t0 < 1.5f ? 64.0f : 94.0f)) + 6.0f)), 130.0f, (t0 < 0.5f ? 52.0f : (t0 < 1.5f ? 64.0f : 94.0f)), ((t0 < 0.5f ? 52.0f : (t0 < 1.5f ? 64.0f : 94.0f)) * 0.56f), 5.0f, 6, 1.0f, 0);
    pcArte((20.0f + (2.0f * ((t0 < 0.5f ? 52.0f : (t0 < 1.5f ? 64.0f : 94.0f)) + 6.0f))), 130.0f, (t0 < 0.5f ? 52.0f : (t0 < 1.5f ? 64.0f : 94.0f)), ((t0 < 0.5f ? 52.0f : (t0 < 1.5f ? 64.0f : 94.0f)) * 0.56f), 5.0f, 7, 1.0f, 0);
  } else {
    if (t0 < 1.5f) {
      pcArte(20.0f, 130.0f, (t0 < 0.5f ? 52.0f : (t0 < 1.5f ? 64.0f : 94.0f)), ((t0 < 0.5f ? 52.0f : (t0 < 1.5f ? 64.0f : 94.0f)) * 0.56f), 5.0f, 8, 1.0f, 0);
      pcArte((20.0f + ((t0 < 0.5f ? 52.0f : (t0 < 1.5f ? 64.0f : 94.0f)) + 6.0f)), 130.0f, (t0 < 0.5f ? 52.0f : (t0 < 1.5f ? 64.0f : 94.0f)), ((t0 < 0.5f ? 52.0f : (t0 < 1.5f ? 64.0f : 94.0f)) * 0.56f), 5.0f, 6, 1.0f, 0);
      pcArte((20.0f + (2.0f * ((t0 < 0.5f ? 52.0f : (t0 < 1.5f ? 64.0f : 94.0f)) + 6.0f))), 130.0f, (t0 < 0.5f ? 52.0f : (t0 < 1.5f ? 64.0f : 94.0f)), ((t0 < 0.5f ? 52.0f : (t0 < 1.5f ? 64.0f : 94.0f)) * 0.56f), 5.0f, 7, 1.0f, 0);
    } else {
      pcArte(20.0f, 130.0f, (t0 < 0.5f ? 52.0f : (t0 < 1.5f ? 64.0f : 94.0f)), ((t0 < 0.5f ? 52.0f : (t0 < 1.5f ? 64.0f : 94.0f)) * 0.56f), 5.0f, 8, 1.0f, 0);
      pcArte((20.0f + ((t0 < 0.5f ? 52.0f : (t0 < 1.5f ? 64.0f : 94.0f)) + 6.0f)), 130.0f, (t0 < 0.5f ? 52.0f : (t0 < 1.5f ? 64.0f : 94.0f)), ((t0 < 0.5f ? 52.0f : (t0 < 1.5f ? 64.0f : 94.0f)) * 0.56f), 5.0f, 6, 1.0f, 0);
    }
  }
  pcDisco(270.0f, 142.0f, 13.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcIcone("aj_user", 263.0f, 135.0f, 14.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f);
  pcTexto(228.0f, 160.0f, 84.0f, (t2 ? i18n("em 3 que você viu") : ""), 8.5f, PC_C(NV_C_GLASS_FG), 0.85f, 600, 0, NULL);
  if (pcFoco(1, AJ_DET_DATA_CHEIA)) {
    pcZ(18.0f, 56.0f, 132.0f, 16.0f, 6.0f);
  }
  if (pcFoco(1, AJ_DET_ELENCO_VISTO)) {
    pcZ(228.0f, 126.0f, 82.0f, 46.0f, 6.0f);
  }
  if (pcFoco(1, AJ_DET_VEU)) {
    pcZ(5.0f, 5.0f, 310.0f, 112.0f, 8.0f);
  }
  if (pcFoco(1, AJ_EP_TAMANHO)) {
    pcZ(20.0f, 130.0f, (t0 < 0.5f ? 52.0f : (t0 < 1.5f ? 64.0f : 94.0f)), ((t0 < 0.5f ? 52.0f : (t0 < 1.5f ? 64.0f : 94.0f)) * 0.56f), 5.0f);
  }
  if (pcFoco(1, AJ_DET_TOPO)) {
    pcZ(20.0f, 80.0f, pcPw(pcX(AJ_DET_TOPO)), 16.0f, 8.0f);
  }
}
static void pc_notas(void) {
  float t0 = pcV(AJ_NT_IMDB);
  float t1 = pcV(AJ_NT_TOMATES);
  float t2 = pcV(AJ_NT_AUDIENCIA);
  float t3 = pcV(AJ_NT_META);
  float t4 = pcV(AJ_NT_METAUSER);
  float t5 = pcV(AJ_NT_TRAKT);
  float t6 = pcV(AJ_NT_TMDB);
  float t7 = pcV(AJ_NT_LETTER);
  float t8 = pcV(AJ_NT_MAL);
  float t9 = pcV(AJ_NT_EBERT);
  float t10 = pcV(AJ_NT_SCORE);
  pcArte(0.0f, 0.0f, 320.0f, 78.0f, 0.0f, 0, 1.0f, 0);
  pcRet(0.0f, 0.0f, 320.0f, 78.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.35f);
  pcArte(20.0f, 22.0f, 120.0f, 18.0f, 0.0f, 9, 1.0f, 1);
  pcTexto(20.0f, 52.0f, 200.0f, i18n("Exemplo da linha de notas"), 9.0f, PC_C(NV_C_GLASS_FG), 0.8f, 500, 0, NULL);
  pcRet(16.0f, 119.0f, 69.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), fminf(0.3f, (pcMi(0.03f, 0.13f, t0) * 1.3f)));
  pcRet(23.0f, 95.0f, 3.0f, 17.0f, 1.5f, PC_C(NV_C_AJ_PECA_F5C518), pcMi(0.2f, 1.0f, t0));
  pcTexto(31.0f, 93.0f, 52.0f, i18n("IMDb"), 8.5f, PC_C(NV_C_GLASS_FG), pcMi(0.3f, 0.7f, t0), 600, 0, NULL);
  pcTexto(31.0f, 104.0f, 52.0f, "8,5", 10.5f, PC_C(NV_C_GLASS_FG), pcMi(0.25f, 1.0f, t0), 700, 0, NULL);
  if (pcFoco(1, AJ_NT_IMDB)) {
    pcZ(16.0f, 88.0f, 69.0f, 31.0f, 9.0f);
  }
  pcRet(89.0f, 119.0f, 69.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), fminf(0.3f, (pcMi(0.03f, 0.13f, t1) * 1.3f)));
  pcRet(96.0f, 95.0f, 3.0f, 17.0f, 1.5f, PC_C(NV_C_AJ_PECA_FA320A), pcMi(0.2f, 1.0f, t1));
  pcTexto(104.0f, 93.0f, 52.0f, "RT", 8.5f, PC_C(NV_C_GLASS_FG), pcMi(0.3f, 0.7f, t1), 600, 0, NULL);
  pcTexto(104.0f, 104.0f, 52.0f, "92%", 10.5f, PC_C(NV_C_GLASS_FG), pcMi(0.25f, 1.0f, t1), 700, 0, NULL);
  if (pcFoco(1, AJ_NT_TOMATES)) {
    pcZ(89.0f, 88.0f, 69.0f, 31.0f, 9.0f);
  }
  pcRet(162.0f, 119.0f, 69.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), fminf(0.3f, (pcMi(0.03f, 0.13f, t2) * 1.3f)));
  pcRet(169.0f, 95.0f, 3.0f, 17.0f, 1.5f, PC_C(NV_C_AJ_PECA_FA320A), pcMi(0.2f, 1.0f, t2));
  pcTexto(177.0f, 93.0f, 52.0f, i18n("Público"), 8.5f, PC_C(NV_C_GLASS_FG), pcMi(0.3f, 0.7f, t2), 600, 0, NULL);
  pcTexto(177.0f, 104.0f, 52.0f, "95%", 10.5f, PC_C(NV_C_GLASS_FG), pcMi(0.25f, 1.0f, t2), 700, 0, NULL);
  if (pcFoco(1, AJ_NT_AUDIENCIA)) {
    pcZ(162.0f, 88.0f, 69.0f, 31.0f, 9.0f);
  }
  pcRet(235.0f, 119.0f, 69.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), fminf(0.3f, (pcMi(0.03f, 0.13f, t3) * 1.3f)));
  pcRet(242.0f, 95.0f, 3.0f, 17.0f, 1.5f, PC_C(NV_C_AJ_PECA_FFCC00), pcMi(0.2f, 1.0f, t3));
  pcTexto(250.0f, 93.0f, 52.0f, "Meta", 8.5f, PC_C(NV_C_GLASS_FG), pcMi(0.3f, 0.7f, t3), 600, 0, NULL);
  pcTexto(250.0f, 104.0f, 52.0f, "79", 10.5f, PC_C(NV_C_GLASS_FG), pcMi(0.25f, 1.0f, t3), 700, 0, NULL);
  if (pcFoco(1, AJ_NT_META)) {
    pcZ(235.0f, 88.0f, 69.0f, 31.0f, 9.0f);
  }
  pcRet(16.0f, 155.0f, 69.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), fminf(0.3f, (pcMi(0.03f, 0.13f, t4) * 1.3f)));
  pcRet(23.0f, 131.0f, 3.0f, 17.0f, 1.5f, PC_C(NV_C_AJ_PECA_FFCC00), pcMi(0.2f, 1.0f, t4));
  pcTexto(31.0f, 129.0f, 52.0f, "Meta ★", 8.5f, PC_C(NV_C_GLASS_FG), pcMi(0.3f, 0.7f, t4), 600, 0, NULL);
  pcTexto(31.0f, 140.0f, 52.0f, "8,6", 10.5f, PC_C(NV_C_GLASS_FG), pcMi(0.25f, 1.0f, t4), 700, 0, NULL);
  if (pcFoco(1, AJ_NT_METAUSER)) {
    pcZ(16.0f, 124.0f, 69.0f, 31.0f, 9.0f);
  }
  pcRet(89.0f, 155.0f, 69.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), fminf(0.3f, (pcMi(0.03f, 0.13f, t5) * 1.3f)));
  pcRet(96.0f, 131.0f, 3.0f, 17.0f, 1.5f, PC_C(NV_C_AJ_MARCA_TRAKT), pcMi(0.2f, 1.0f, t5));
  pcTexto(104.0f, 129.0f, 52.0f, i18n("Trakt"), 8.5f, PC_C(NV_C_GLASS_FG), pcMi(0.3f, 0.7f, t5), 600, 0, NULL);
  pcTexto(104.0f, 140.0f, 52.0f, "86%", 10.5f, PC_C(NV_C_GLASS_FG), pcMi(0.25f, 1.0f, t5), 700, 0, NULL);
  if (pcFoco(1, AJ_NT_TRAKT)) {
    pcZ(89.0f, 124.0f, 69.0f, 31.0f, 9.0f);
  }
  pcRet(162.0f, 155.0f, 69.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), fminf(0.3f, (pcMi(0.03f, 0.13f, t6) * 1.3f)));
  pcRet(169.0f, 131.0f, 3.0f, 17.0f, 1.5f, PC_C(NV_C_AJ_PECA_01B4E4), pcMi(0.2f, 1.0f, t6));
  pcTexto(177.0f, 129.0f, 52.0f, i18n("TMDB"), 8.5f, PC_C(NV_C_GLASS_FG), pcMi(0.3f, 0.7f, t6), 600, 0, NULL);
  pcTexto(177.0f, 140.0f, 52.0f, "8,2", 10.5f, PC_C(NV_C_GLASS_FG), pcMi(0.25f, 1.0f, t6), 700, 0, NULL);
  if (pcFoco(1, AJ_NT_TMDB)) {
    pcZ(162.0f, 124.0f, 69.0f, 31.0f, 9.0f);
  }
  pcRet(235.0f, 155.0f, 69.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), fminf(0.3f, (pcMi(0.03f, 0.13f, t7) * 1.3f)));
  pcRet(242.0f, 131.0f, 3.0f, 17.0f, 1.5f, PC_C(NV_C_AJ_PECA_00E054), pcMi(0.2f, 1.0f, t7));
  pcTexto(250.0f, 129.0f, 52.0f, "Lttrbxd", 8.5f, PC_C(NV_C_GLASS_FG), pcMi(0.3f, 0.7f, t7), 600, 0, NULL);
  pcTexto(250.0f, 140.0f, 52.0f, "4,4", 10.5f, PC_C(NV_C_GLASS_FG), pcMi(0.25f, 1.0f, t7), 700, 0, NULL);
  if (pcFoco(1, AJ_NT_LETTER)) {
    pcZ(235.0f, 124.0f, 69.0f, 31.0f, 9.0f);
  }
  pcRet(16.0f, 191.0f, 69.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), fminf(0.3f, (pcMi(0.03f, 0.13f, t8) * 1.3f)));
  pcRet(23.0f, 167.0f, 3.0f, 17.0f, 1.5f, PC_C(NV_C_BLUE), pcMi(0.2f, 1.0f, t8));
  pcTexto(31.0f, 165.0f, 52.0f, "MAL", 8.5f, PC_C(NV_C_GLASS_FG), pcMi(0.3f, 0.7f, t8), 600, 0, NULL);
  pcTexto(31.0f, 176.0f, 52.0f, "–", 10.5f, PC_C(NV_C_GLASS_FG), pcMi(0.25f, 1.0f, t8), 700, 0, NULL);
  if (pcFoco(1, AJ_NT_MAL)) {
    pcZ(16.0f, 160.0f, 69.0f, 31.0f, 9.0f);
  }
  pcRet(89.0f, 191.0f, 69.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), fminf(0.3f, (pcMi(0.03f, 0.13f, t9) * 1.3f)));
  pcRet(96.0f, 167.0f, 3.0f, 17.0f, 1.5f, PC_C(NV_C_EO_TEXT_MUTED), pcMi(0.2f, 1.0f, t9));
  pcTexto(104.0f, 165.0f, 52.0f, "Ebert", 8.5f, PC_C(NV_C_GLASS_FG), pcMi(0.3f, 0.7f, t9), 600, 0, NULL);
  pcTexto(104.0f, 176.0f, 52.0f, "3,0", 10.5f, PC_C(NV_C_GLASS_FG), pcMi(0.25f, 1.0f, t9), 700, 0, NULL);
  if (pcFoco(1, AJ_NT_EBERT)) {
    pcZ(89.0f, 160.0f, 69.0f, 31.0f, 9.0f);
  }
  pcRet(162.0f, 191.0f, 69.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), fminf(0.3f, (pcMi(0.03f, 0.13f, t10) * 1.3f)));
  pcRet(169.0f, 167.0f, 3.0f, 17.0f, 1.5f, PC_C(NV_C_AJ_PECA_4284CA), pcMi(0.2f, 1.0f, t10));
  pcTexto(177.0f, 165.0f, 52.0f, i18n("MDBList"), 8.5f, PC_C(NV_C_GLASS_FG), pcMi(0.3f, 0.7f, t10), 600, 0, NULL);
  pcTexto(177.0f, 176.0f, 52.0f, "88", 10.5f, PC_C(NV_C_GLASS_FG), pcMi(0.25f, 1.0f, t10), 700, 0, NULL);
  if (pcFoco(1, AJ_NT_SCORE)) {
    pcZ(162.0f, 160.0f, 69.0f, 31.0f, 9.0f);
  }
}
static void pc_ordemnotas(void) {
  int t0 = pcV(AJ_NT_EP) == 4.0f;
  int t1 = pcV(AJ_NT_EP) == 2.0f;
  pcTexto(24.0f, 14.0f, 272.0f, i18n("A primeira é a que mais aparece"), 9.5f, PC_C(NV_C_GLASS_FG), 0.65f, 500, 0, NULL);
  pcRet(24.0f, 78.0f, 86.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), 0.234f);
  pcTexto(32.0f, 39.0f, 170.0f, "1º", 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 700, 0, NULL);
  pcTexto(32.0f, 54.0f, 76.0f, "IMDb 8,5", 11.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcRet(117.0f, 78.0f, 86.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), 0.104f);
  pcTexto(125.0f, 39.0f, 170.0f, "2º", 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 700, 0, NULL);
  pcTexto(125.0f, 54.0f, 76.0f, "RT 92%", 11.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcRet(210.0f, 78.0f, 86.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), 0.104f);
  pcTexto(218.0f, 39.0f, 170.0f, "3º", 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 700, 0, NULL);
  pcTexto(218.0f, 54.0f, 76.0f, "TMDB 8,2", 11.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcTexto(24.0f, 98.0f, 170.0f, i18n("No episódio"), 9.5f, PC_C(NV_C_GLASS_FG), 0.65f, 500, 0, NULL);
  pcArte(24.0f, 114.0f, 108.0f, 62.0f, 6.0f, 8, 1.0f, 0);
  pcRet(30.0f, 120.0f, 58.0f, 17.0f, 6.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.8f);
  pcTexto(30.0f, 124.0f, 58.0f, (t0 ? "" : (t1 ? "TMDB 8,9" : "IMDb 9,1")), 9.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcTexto(146.0f, 120.0f, 170.0f, i18n("Chave do MDBList"), 9.5f, PC_C(NV_C_GLASS_FG), 0.65f, 500, 0, NULL);
  pcTexto(146.0f, 134.0f, 170.0f, pcX(AJ_MDB_CHAVE), 11.0f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 0, NULL);
  if (pcFoco(1, AJ_NT_ORDEM)) {
    pcZ(24.0f, 32.0f, 272.0f, 46.0f, 9.0f);
  }
  if (pcFoco(1, AJ_NT_EP)) {
    pcZ(30.0f, 120.0f, 58.0f, 17.0f, 6.0f);
  }
  if (pcFoco(1, AJ_MDB_CHAVE)) {
    pcZ(144.0f, 118.0f, 130.0f, 32.0f, 6.0f);
  }
}
static void pc_mdblist(void) {
  float t0 = (pcV(AJ_MDB_IMDB) * pcV(AJ_MDB_LIGADO));
  float t1 = (pcV(AJ_MDB_TRAKT) * pcV(AJ_MDB_LIGADO));
  float t2 = (pcV(AJ_MDB_TMDB) * pcV(AJ_MDB_LIGADO));
  float t3 = (pcV(AJ_MDB_TOMATES) * pcV(AJ_MDB_LIGADO));
  float t4 = (pcV(AJ_MDB_AUDIENCIA) * pcV(AJ_MDB_LIGADO));
  float t5 = (pcV(AJ_MDB_META) * pcV(AJ_MDB_LIGADO));
  float t6 = (pcV(AJ_MDB_LETTER) * pcV(AJ_MDB_LIGADO));
  float t7 = (pcV(AJ_MDB_MAL) * pcV(AJ_MDB_LIGADO));
  pcDisco(160.0f, 100.0f, 27.0f, PC_C(NV_C_AJ_PECA_4284CA), pcMi(0.25f, 1.0f, pcV(AJ_MDB_LIGADO)));
  pcTexto(125.0f, 94.0f, 70.0f, i18n("MDBList"), 10.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcTraco("M94 31C120 31 120 100 133 100", PC_C(NV_C_AJ_PECA_F5C518), 1.6f, pcMi(0.12f, 0.8f, t0));
  pcRet(20.0f, 46.0f, 74.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), fminf(0.3f, (pcMi(0.04f, 0.14f, t0) * 1.3f)));
  pcRet(28.0f, 24.0f, 3.0f, 14.0f, 1.5f, PC_C(NV_C_AJ_PECA_F5C518), pcMi(0.2f, 1.0f, t0));
  pcTexto(37.0f, 26.0f, 56.0f, i18n("IMDb"), 10.0f, PC_C(NV_C_GLASS_FG), pcMi(0.35f, 1.0f, t0), 600, 0, NULL);
  if (pcFoco(1, AJ_MDB_IMDB)) {
    pcZ(20.0f, 16.0f, 74.0f, 30.0f, 9.0f);
  }
  pcTraco("M94 76C120 76 120 100 133 100", PC_C(NV_C_AJ_MARCA_TRAKT), 1.6f, pcMi(0.12f, 0.8f, t1));
  pcRet(20.0f, 91.0f, 74.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), fminf(0.3f, (pcMi(0.04f, 0.14f, t1) * 1.3f)));
  pcRet(28.0f, 69.0f, 3.0f, 14.0f, 1.5f, PC_C(NV_C_AJ_MARCA_TRAKT), pcMi(0.2f, 1.0f, t1));
  pcTexto(37.0f, 71.0f, 56.0f, i18n("Trakt"), 10.0f, PC_C(NV_C_GLASS_FG), pcMi(0.35f, 1.0f, t1), 600, 0, NULL);
  if (pcFoco(1, AJ_MDB_TRAKT)) {
    pcZ(20.0f, 61.0f, 74.0f, 30.0f, 9.0f);
  }
  pcTraco("M94 121C120 121 120 100 133 100", PC_C(NV_C_AJ_PECA_01B4E4), 1.6f, pcMi(0.12f, 0.8f, t2));
  pcRet(20.0f, 136.0f, 74.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), fminf(0.3f, (pcMi(0.04f, 0.14f, t2) * 1.3f)));
  pcRet(28.0f, 114.0f, 3.0f, 14.0f, 1.5f, PC_C(NV_C_AJ_PECA_01B4E4), pcMi(0.2f, 1.0f, t2));
  pcTexto(37.0f, 116.0f, 56.0f, i18n("TMDB"), 10.0f, PC_C(NV_C_GLASS_FG), pcMi(0.35f, 1.0f, t2), 600, 0, NULL);
  if (pcFoco(1, AJ_MDB_TMDB)) {
    pcZ(20.0f, 106.0f, 74.0f, 30.0f, 9.0f);
  }
  pcTraco("M94 166C120 166 120 100 133 100", PC_C(NV_C_AJ_PECA_FA320A), 1.6f, pcMi(0.12f, 0.8f, t3));
  pcRet(20.0f, 181.0f, 74.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), fminf(0.3f, (pcMi(0.04f, 0.14f, t3) * 1.3f)));
  pcRet(28.0f, 159.0f, 3.0f, 14.0f, 1.5f, PC_C(NV_C_AJ_PECA_FA320A), pcMi(0.2f, 1.0f, t3));
  pcTexto(37.0f, 161.0f, 56.0f, "RT", 10.0f, PC_C(NV_C_GLASS_FG), pcMi(0.35f, 1.0f, t3), 600, 0, NULL);
  if (pcFoco(1, AJ_MDB_TOMATES)) {
    pcZ(20.0f, 151.0f, 74.0f, 30.0f, 9.0f);
  }
  pcTraco("M226 31C200 31 200 100 187 100", PC_C(NV_C_AJ_PECA_FA320A), 1.6f, pcMi(0.12f, 0.8f, t4));
  pcRet(226.0f, 46.0f, 74.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), fminf(0.3f, (pcMi(0.04f, 0.14f, t4) * 1.3f)));
  pcRet(234.0f, 24.0f, 3.0f, 14.0f, 1.5f, PC_C(NV_C_AJ_PECA_FA320A), pcMi(0.2f, 1.0f, t4));
  pcTexto(243.0f, 26.0f, 56.0f, i18n("Público"), 10.0f, PC_C(NV_C_GLASS_FG), pcMi(0.35f, 1.0f, t4), 600, 0, NULL);
  if (pcFoco(1, AJ_MDB_AUDIENCIA)) {
    pcZ(226.0f, 16.0f, 74.0f, 30.0f, 9.0f);
  }
  pcTraco("M226 76C200 76 200 100 187 100", PC_C(NV_C_AJ_PECA_FFCC00), 1.6f, pcMi(0.12f, 0.8f, t5));
  pcRet(226.0f, 91.0f, 74.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), fminf(0.3f, (pcMi(0.04f, 0.14f, t5) * 1.3f)));
  pcRet(234.0f, 69.0f, 3.0f, 14.0f, 1.5f, PC_C(NV_C_AJ_PECA_FFCC00), pcMi(0.2f, 1.0f, t5));
  pcTexto(243.0f, 71.0f, 56.0f, "Meta", 10.0f, PC_C(NV_C_GLASS_FG), pcMi(0.35f, 1.0f, t5), 600, 0, NULL);
  if (pcFoco(1, AJ_MDB_META)) {
    pcZ(226.0f, 61.0f, 74.0f, 30.0f, 9.0f);
  }
  pcTraco("M226 121C200 121 200 100 187 100", PC_C(NV_C_AJ_PECA_00E054), 1.6f, pcMi(0.12f, 0.8f, t6));
  pcRet(226.0f, 136.0f, 74.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), fminf(0.3f, (pcMi(0.04f, 0.14f, t6) * 1.3f)));
  pcRet(234.0f, 114.0f, 3.0f, 14.0f, 1.5f, PC_C(NV_C_AJ_PECA_00E054), pcMi(0.2f, 1.0f, t6));
  pcTexto(243.0f, 116.0f, 56.0f, "Lttrbxd", 10.0f, PC_C(NV_C_GLASS_FG), pcMi(0.35f, 1.0f, t6), 600, 0, NULL);
  if (pcFoco(1, AJ_MDB_LETTER)) {
    pcZ(226.0f, 106.0f, 74.0f, 30.0f, 9.0f);
  }
  pcTraco("M226 166C200 166 200 100 187 100", PC_C(NV_C_BLUE), 1.6f, pcMi(0.12f, 0.8f, t7));
  pcRet(226.0f, 181.0f, 74.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), fminf(0.3f, (pcMi(0.04f, 0.14f, t7) * 1.3f)));
  pcRet(234.0f, 159.0f, 3.0f, 14.0f, 1.5f, PC_C(NV_C_BLUE), pcMi(0.2f, 1.0f, t7));
  pcTexto(243.0f, 161.0f, 56.0f, "MAL", 10.0f, PC_C(NV_C_GLASS_FG), pcMi(0.35f, 1.0f, t7), 600, 0, NULL);
  if (pcFoco(1, AJ_MDB_MAL)) {
    pcZ(226.0f, 151.0f, 74.0f, 30.0f, 9.0f);
  }
  if (pcFoco(1, AJ_MDB_LIGADO)) {
    pcZ(133.0f, 73.0f, 54.0f, 54.0f, 27.0f);
  }
}
static void pc_dados(void) {
  pcArte(0.0f, 0.0f, 320.0f, 96.0f, 0.0f, 0, pcMi(0.1f, 1.0f, (pcV(AJ_TMDB_ARTE) * pcV(AJ_TMDB_LIGADO))), 0);
  pcRet(0.0f, 0.0f, 320.0f, 96.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.3f);
  pcArte(20.0f, 24.0f, 120.0f, 18.0f, 0.0f, 9, pcMi(0.1f, 1.0f, (pcV(AJ_TMDB_ARTE) * pcV(AJ_TMDB_LIGADO))), 1);
  pcRet(20.0f, 58.0f, 180.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), pcMi(0.1f, 0.9f, (pcV(AJ_TMDB_BASICO) * pcV(AJ_TMDB_LIGADO))));
  pcRet(20.0f, 66.0f, 150.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), pcMi(0.1f, 0.9f, (pcV(AJ_TMDB_BASICO) * pcV(AJ_TMDB_LIGADO))));
  pcTexto(20.0f, 108.0f, 100.0f, i18n("2 h 46 min · EUA"), 10.0f, PC_C(NV_C_GLASS_FG), pcMi(0.1f, 1.0f, (pcV(AJ_TMDB_FICHA) * pcV(AJ_TMDB_LIGADO))), 600, 0, NULL);
  pcTexto(126.0f, 108.0f, 70.0f, i18n("29 fev 2024"), 10.0f, PC_C(NV_C_GLASS_FG), pcMi(0.1f, 1.0f, (pcV(AJ_TMDB_DATAS) * pcV(AJ_TMDB_LIGADO))), 600, 0, NULL);
  pcTexto(20.0f, 130.0f, 170.0f, i18n("Elenco"), 9.5f, PC_C(NV_C_GLASS_FG), pcMi(0.1f, 1.0f, (pcV(AJ_TMDB_ELENCO) * pcV(AJ_TMDB_LIGADO))), 700, 0, NULL);
  pcDisco(33.0f, 158.0f, 13.0f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.1f, 1.0f, (pcV(AJ_TMDB_ELENCO) * pcV(AJ_TMDB_LIGADO))));
  pcIcone("aj_user", 26.0f, 151.0f, 14.0f, PC_C(NV_C_AJ_FOCO_TINTA), pcMi(0.1f, 1.0f, (pcV(AJ_TMDB_ELENCO) * pcV(AJ_TMDB_LIGADO))));
  pcDisco(65.0f, 158.0f, 13.0f, PC_C(NV_C_AJ_MARCA_M3U), pcMi(0.1f, 1.0f, (pcV(AJ_TMDB_ELENCO) * pcV(AJ_TMDB_LIGADO))));
  pcIcone("aj_user", 58.0f, 151.0f, 14.0f, PC_C(NV_C_AJ_FOCO_TINTA), pcMi(0.1f, 1.0f, (pcV(AJ_TMDB_ELENCO) * pcV(AJ_TMDB_LIGADO))));
  pcDisco(97.0f, 158.0f, 13.0f, PC_C(NV_C_DOCK_ASSISTINDO), pcMi(0.1f, 1.0f, (pcV(AJ_TMDB_ELENCO) * pcV(AJ_TMDB_LIGADO))));
  pcIcone("aj_user", 90.0f, 151.0f, 14.0f, PC_C(NV_C_AJ_FOCO_TINTA), pcMi(0.1f, 1.0f, (pcV(AJ_TMDB_ELENCO) * pcV(AJ_TMDB_LIGADO))));
  pcDisco(129.0f, 158.0f, 13.0f, PC_C(NV_C_AJ_MARCA_STALKER), pcMi(0.1f, 1.0f, (pcV(AJ_TMDB_ELENCO) * pcV(AJ_TMDB_LIGADO))));
  pcIcone("aj_user", 122.0f, 151.0f, 14.0f, PC_C(NV_C_AJ_FOCO_TINTA), pcMi(0.1f, 1.0f, (pcV(AJ_TMDB_ELENCO) * pcV(AJ_TMDB_LIGADO))));
  pcDisco(161.0f, 158.0f, 13.0f, PC_C(NV_C_GOLD), pcMi(0.1f, 1.0f, (pcV(AJ_TMDB_ELENCO) * pcV(AJ_TMDB_LIGADO))));
  pcIcone("aj_user", 154.0f, 151.0f, 14.0f, PC_C(NV_C_AJ_FOCO_TINTA), pcMi(0.1f, 1.0f, (pcV(AJ_TMDB_ELENCO) * pcV(AJ_TMDB_LIGADO))));
  pcTexto(204.0f, 130.0f, 170.0f, i18n("Produção"), 9.5f, PC_C(NV_C_GLASS_FG), pcMi(0.1f, 1.0f, (pcV(AJ_TMDB_PROD) * pcV(AJ_TMDB_LIGADO))), 700, 0, NULL);
  pcTexto(204.0f, 144.0f, 100.0f, "Legendary", 10.5f, PC_C(NV_C_GLASS_FG), pcMi(0.1f, 1.0f, (pcV(AJ_TMDB_PROD) * pcV(AJ_TMDB_LIGADO))), 600, 0, NULL);
  pcTexto(204.0f, 164.0f, 100.0f, "Warner Bros.", 10.5f, PC_C(NV_C_GLASS_FG), pcMi(0.1f, 1.0f, (pcV(AJ_TMDB_REDES) * pcV(AJ_TMDB_LIGADO))), 600, 0, NULL);
  if (pcFoco(1, AJ_TMDB_LIGADO)) {
    pcZ(5.0f, 5.0f, 310.0f, 190.0f, 8.0f);
  }
  if (pcFoco(1, AJ_TMDB_ARTE)) {
    pcZ(5.0f, 5.0f, 310.0f, 86.0f, 8.0f);
  }
  if (pcFoco(1, AJ_TMDB_BASICO)) {
    pcZ(18.0f, 55.0f, 186.0f, 18.0f, 6.0f);
  }
  if (pcFoco(1, AJ_TMDB_FICHA)) {
    pcZ(18.0f, 106.0f, 88.0f, 15.0f, 6.0f);
  }
  if (pcFoco(1, AJ_TMDB_DATAS)) {
    pcZ(124.0f, 106.0f, 60.0f, 15.0f, 6.0f);
  }
  if (pcFoco(1, AJ_TMDB_ELENCO)) {
    pcZ(16.0f, 128.0f, 164.0f, 48.0f, 6.0f);
  }
  if (pcFoco(1, AJ_TMDB_PROD)) {
    pcZ(202.0f, 128.0f, 60.0f, 34.0f, 6.0f);
  }
  if (pcFoco(1, AJ_TMDB_REDES)) {
    pcZ(202.0f, 162.0f, 76.0f, 16.0f, 6.0f);
  }
}
static void pc_dadosextra(void) {
  int t0 = pcV(AJ_DET_SO_CINEMETA) > 0.5f;
  int t1 = pcV(AJ_DET_META_EXT) > 0.5f;
  pcTexto(20.0f, 12.0f, 170.0f, i18n("Episódios"), 9.5f, PC_C(NV_C_GLASS_FG), pcMi(0.1f, 1.0f, (pcV(AJ_TMDB_EPS) * pcV(AJ_TMDB_LIGADO))), 700, 0, NULL);
  pcArte(20.0f, 26.0f, 45.0f, 26.0f, 4.0f, 8, pcMi(0.1f, 1.0f, (pcV(AJ_TMDB_EPS) * pcV(AJ_TMDB_LIGADO))), 0);
  pcArte(70.0f, 26.0f, 45.0f, 26.0f, 4.0f, 6, pcMi(0.1f, 1.0f, (pcV(AJ_TMDB_EPS) * pcV(AJ_TMDB_LIGADO))), 0);
  pcArte(120.0f, 26.0f, 45.0f, 26.0f, 4.0f, 7, pcMi(0.1f, 1.0f, (pcV(AJ_TMDB_EPS) * pcV(AJ_TMDB_LIGADO))), 0);
  pcArte(170.0f, 26.0f, 45.0f, 26.0f, 4.0f, 12, pcMi(0.1f, 1.0f, (pcV(AJ_TMDB_EPS) * pcV(AJ_TMDB_LIGADO))), 0);
  pcTexto(228.0f, 12.0f, 170.0f, i18n("Trailers"), 9.5f, PC_C(NV_C_GLASS_FG), pcMi(0.1f, 1.0f, (pcV(AJ_TMDB_TRAILERS) * pcV(AJ_TMDB_LIGADO))), 700, 0, NULL);
  pcArte(228.0f, 26.0f, 72.0f, 42.0f, 5.0f, 0, pcMi(0.1f, 1.0f, (pcV(AJ_TMDB_TRAILERS) * pcV(AJ_TMDB_LIGADO))), 0);
  pcArea("M259 40L270 47L259 54Z", PC_C(NV_C_GLASS_FG), pcMi(0.1f, 1.0f, (pcV(AJ_TMDB_TRAILERS) * pcV(AJ_TMDB_LIGADO))));
  pcTexto(20.0f, 64.0f, 170.0f, i18n("Mais como este"), 9.5f, PC_C(NV_C_GLASS_FG), pcMi(0.1f, 1.0f, (pcV(AJ_TMDB_MAIS) * pcV(AJ_TMDB_LIGADO))), 700, 0, NULL);
  pcArte(20.0f, 78.0f, 31.0f, 46.0f, 4.0f, 2, pcMi(0.1f, 1.0f, (pcV(AJ_TMDB_MAIS) * pcV(AJ_TMDB_LIGADO))), 0);
  pcArte(56.0f, 78.0f, 31.0f, 46.0f, 4.0f, 3, pcMi(0.1f, 1.0f, (pcV(AJ_TMDB_MAIS) * pcV(AJ_TMDB_LIGADO))), 0);
  pcArte(92.0f, 78.0f, 31.0f, 46.0f, 4.0f, 4, pcMi(0.1f, 1.0f, (pcV(AJ_TMDB_MAIS) * pcV(AJ_TMDB_LIGADO))), 0);
  pcArte(128.0f, 78.0f, 31.0f, 46.0f, 4.0f, 5, pcMi(0.1f, 1.0f, (pcV(AJ_TMDB_MAIS) * pcV(AJ_TMDB_LIGADO))), 0);
  pcTexto(180.0f, 80.0f, 170.0f, i18n("Coleção Duna"), 9.5f, PC_C(NV_C_GLASS_FG), pcMi(0.1f, 1.0f, (pcV(AJ_TMDB_COL) * pcV(AJ_TMDB_LIGADO))), 700, 0, NULL);
  pcArte(180.0f, 94.0f, 31.0f, 46.0f, 4.0f, 1, pcMi(0.1f, 1.0f, (pcV(AJ_TMDB_COL) * pcV(AJ_TMDB_LIGADO))), 0);
  pcArte(216.0f, 94.0f, 31.0f, 46.0f, 4.0f, 1, pcMi(0.1f, 1.0f, (pcV(AJ_TMDB_COL) * pcV(AJ_TMDB_LIGADO))), 0);
  pcTexto(20.0f, 140.0f, 170.0f, i18n("Continuar assistindo"), 9.5f, PC_C(NV_C_GLASS_FG), pcMi(0.1f, 1.0f, (pcV(AJ_TMDB_CW) * pcV(AJ_TMDB_LIGADO))), 700, 0, NULL);
  pcRet(20.0f, 155.0f, 134.0f, 30.0f, 6.0f, PC_C(NV_C_GLASS_FG), (0.1f * pcMi(0.1f, 1.0f, (pcV(AJ_TMDB_CW) * pcV(AJ_TMDB_LIGADO)))));
  pcRet(28.0f, 163.0f, 92.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), pcMi(0.1f, 0.7f, (pcV(AJ_TMDB_CW) * pcV(AJ_TMDB_LIGADO))));
  pcRet(28.0f, 171.0f, 64.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), pcMi(0.1f, 0.7f, (pcV(AJ_TMDB_CW) * pcV(AJ_TMDB_LIGADO))));
  pcTexto(180.0f, 152.0f, 130.0f, (t0 ? i18n("Dados do Nuvio") : (t1 ? i18n("Dados externos primeiro") : i18n("Dados do add-on primeiro"))), 9.5f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 0, NULL);
  if (pcFoco(1, AJ_TMDB_EPS)) {
    pcZ(18.0f, 10.0f, 200.0f, 44.0f, 6.0f);
  }
  if (pcFoco(1, AJ_TMDB_TRAILERS)) {
    pcZ(226.0f, 10.0f, 76.0f, 60.0f, 6.0f);
  }
  if (pcFoco(1, AJ_TMDB_MAIS)) {
    pcZ(18.0f, 62.0f, 144.0f, 64.0f, 6.0f);
  }
  if (pcFoco(1, AJ_TMDB_COL)) {
    pcZ(178.0f, 78.0f, 72.0f, 64.0f, 6.0f);
  }
  if (pcFoco(1, AJ_TMDB_CW)) {
    pcZ(18.0f, 138.0f, 138.0f, 49.0f, 6.0f);
  }
  if (pcFoco(2, AJ_DET_META_EXT, AJ_DET_SO_CINEMETA)) {
    pcZ(178.0f, 150.0f, 124.0f, 15.0f, 6.0f);
  }
}
static void pc_cartazfoco(void) {
  int t0 = pcV(AJ_EXPANDIR) > 0.5f;
  float t1 = (t0 ? 142.0f : 66.0f);
  int t2 = pcV(AJ_GRAD_CLASSICO) > 0.5f;
  int t3 = pcV(AJ_MURAL_TITULOS) > 0.5f;
  int t4 = pcV(AJ_MENU_CARTAZ) > 0.5f;
  pcArte(20.0f, 52.0f, 58.0f, 87.0f, 6.0f, 2, 0.5f, 0);
  pcArte(264.0f, 52.0f, 58.0f, 87.0f, 6.0f, 3, 0.5f, 0);
  pcArte((160.0f - (t1 / 2.0f)), 42.0f, t1, (t0 ? 98.0f : 99.0f), 8.0f, (int)(t0 ? 0.0f : 1.0f), 1.0f, 0);
  if (t2) {
    pcRet((160.0f - (t1 / 2.0f)), 102.0f, fmaxf(0.0f, t1), 38.0f, 8.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.6f);
  }
  if (t0) {
    pcArte(100.0f, 112.0f, 90.0f, 14.0f, 0.0f, 9, 1.0f, 1);
  }
  if (t3) {
    pcTexto(100.0f, 148.0f, 120.0f, i18n("Duna: Parte Dois"), 10.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  }
  if (t4) {
    pcTexto(80.0f, 20.0f, 160.0f, i18n("Segurar OK abre o menu"), 9.0f, PC_C(NV_C_GLASS_FG), 0.75f, 600, 1, NULL);
  }
  pcTexto(24.0f, 172.0f, 272.0f, (t0 ? pcJ(2, pcJ(3, "", i18n("abre depois de"), " "), pcX(AJ_EXPANDIR_ATRASO)) : i18n("não abre sozinho")), 9.5f, PC_C(NV_C_GLASS_FG), 0.75f, 500, 1, NULL);
  if (pcFoco(3, AJ_EXPANDIR, AJ_GRAD_CLASSICO, AJ_CARTAO_ACAB)) {
    pcZ((160.0f - (t1 / 2.0f)), 42.0f, t1, 98.0f, 8.0f);
  }
  if (pcFoco(1, AJ_EXPANDIR_ATRASO)) {
    pcZ(96.0f, 170.0f, 128.0f, 15.0f, 6.0f);
  }
  if (pcFoco(1, AJ_MENU_CARTAZ)) {
    pcZ(96.0f, 18.0f, 128.0f, 15.0f, 6.0f);
  }
  if (pcFoco(1, AJ_MURAL_TITULOS)) {
    pcZ(106.0f, 146.0f, 108.0f, 15.0f, 6.0f);
  }
}
static void pc_forma(void) {
  float t0 = pcMi(60.0f, 104.0f, pcV(AJ_LARGURA_DP));
  float t1 = pcMi(0.0f, 24.0f, pcV(AJ_RAIO_DP));
  float t2 = (110.0f - (t0 / 2.0f));
  int t3 = pcV(AJ_PROF) > 0.5f;
  if (t3) {
    pcRet((t2 + 6.0f), 34.0f, fmaxf(0.0f, t0), fmaxf(0.0f, (t0 * 1.42f)), t1, PC_C(NV_C_AJ_FOCO_TINTA), 0.6f);
  }
  pcArte(t2, 26.0f, t0, (t0 * 1.42f), t1, 1, 1.0f, 0);
  if (t3) {
    pcBorda(t2, 26.0f, t0, (t0 * 1.42f), t1, PC_C(NV_C_GLASS_FG), 1.5f, 0.5f);
    pcRet((t2 + 4.0f), 28.0f, fmaxf(0.0f, (t0 - 8.0f)), 16.0f, fmaxf(2.0f, (t1 - 4.0f)), PC_C(NV_C_GLASS_FG), (0.22f * pcV(AJ_PROF_BRILHO)));
  }
  pcTraco(pcD("M%g 186H%gM%g 182V190M%g 182V190", (double)t2, (double)(t2 + t0), (double)t2, (double)(t2 + t0)), PC_C(NV_C_ACCENT), 1.6f, 1.0f);
  pcTexto(190.0f, 34.0f, 170.0f, i18n("Largura"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 0, NULL);
  pcTexto(190.0f, 46.0f, 170.0f, pcOuS(pcX(AJ_LARGURA_DP), "126 dp"), 13.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcTexto(190.0f, 74.0f, 170.0f, i18n("Cantos"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 0, NULL);
  pcTexto(190.0f, 86.0f, 170.0f, pcOuS(pcX(AJ_RAIO_DP), "12 dp"), 13.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcTexto(190.0f, 114.0f, 170.0f, i18n("Relevo"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 0, NULL);
  pcTexto(190.0f, 126.0f, 170.0f, (t3 ? i18n("Ligado") : i18n("Desligado")), 13.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  if (pcFoco(1, AJ_LARGURA_DP)) {
    pcZ(t2, 178.0f, t0, 14.0f, 6.0f);
  }
  if (pcFoco(1, AJ_RAIO_DP)) {
    pcZ(t2, 26.0f, 24.0f, 24.0f, 6.0f);
  }
  if (pcFoco(2, AJ_PROF, AJ_PROF_BRILHO)) {
    pcZ(t2, 26.0f, t0, (t0 * 1.42f), t1);
  }
}
static void pc_camadas(void) {
  int t0 = pcV(AJ_ADDON_FUNDO) > 0.5f;
  int t1 = pcV(AJ_ADDON_LOGO) > 0.5f;
  int t2 = pcV(AJ_ADDON_POSTER) > 0.5f;
  pcArte(24.0f, 14.0f, 150.0f, 84.0f, 7.0f, 0, 1.0f, 0);
  if (pcFoco(3, AJ_ADDON_FUNDO, AJ_HERO_FUNDO, AJ_HERO_ARTE_DIF)) {
    pcZ(24.0f, 14.0f, 150.0f, 84.0f, 7.0f);
  }
  pcArte(38.0f, 66.0f, 120.0f, 18.0f, 0.0f, 9, 1.0f, 1);
  if (pcFoco(1, AJ_ADDON_LOGO)) {
    pcZ(36.0f, 62.0f, 124.0f, 26.0f, 6.0f);
  }
  pcArte(24.0f, 112.0f, 52.0f, 78.0f, 6.0f, 1, 1.0f, 0);
  if (pcFoco(1, AJ_ADDON_POSTER)) {
    pcZ(24.0f, 112.0f, 52.0f, 78.0f, 6.0f);
  }
  pcTraco("M178 48H200", PC_C(NV_C_GLASS_FG), 1.2f, 0.4f);
  pcTexto(206.0f, 38.0f, 90.0f, i18n("Fundo"), 10.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcTexto(206.0f, 51.0f, 90.0f, (t0 ? i18n("do add-on") : i18n("do Nuvio")), 9.0f, PC_C(NV_C_GLASS_FG), 0.65f, 500, 0, NULL);
  pcTraco("M178 80H200", PC_C(NV_C_GLASS_FG), 1.2f, 0.4f);
  pcTexto(206.0f, 70.0f, 90.0f, i18n("Logo"), 10.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcTexto(206.0f, 83.0f, 90.0f, (t1 ? i18n("do add-on") : i18n("do Nuvio")), 9.0f, PC_C(NV_C_GLASS_FG), 0.65f, 500, 0, NULL);
  pcTraco("M80 152H200", PC_C(NV_C_GLASS_FG), 1.2f, 0.4f);
  pcTexto(206.0f, 142.0f, 90.0f, i18n("Pôster"), 10.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcTexto(206.0f, 155.0f, 90.0f, (t2 ? i18n("do add-on") : i18n("do Nuvio")), 9.0f, PC_C(NV_C_GLASS_FG), 0.65f, 500, 0, NULL);
  pcArte(96.0f, 124.0f, 34.0f, 51.0f, 4.0f, 3, pcMi(0.4f, 1.0f, pcV(AJ_COL_ARTE_CONTA)), 0);
  pcArte(108.0f, 130.0f, 34.0f, 51.0f, 4.0f, 4, pcMi(0.4f, 1.0f, pcV(AJ_COL_ARTE_CONTA)), 0);
  pcTexto(150.0f, 186.0f, 170.0f, i18n("Pastas"), 9.0f, PC_C(NV_C_GLASS_FG), 0.0f, 500, 0, NULL);
  if (pcFoco(1, AJ_COL_ARTE_CONTA)) {
    pcZ(94.0f, 122.0f, 50.0f, 61.0f, 5.0f);
  }
}
static void pc_posteres(void) {
  float t0 = pcV(AJ_POSTER_PROV);
  pcTexto(24.0f, 14.0f, 96.0f, i18n("Original"), 9.5f, PC_C(NV_C_GLASS_FG), 0.65f, 600, 1, NULL);
  pcArte(24.0f, 30.0f, 96.0f, 144.0f, 8.0f, 1, 1.0f, 0);
  pcTraco("M132 102H160", PC_C(NV_C_GLASS_FG), 1.6f, 0.7f);
  pcTraco("M156 98L160 102L156 106", PC_C(NV_C_GLASS_FG), 1.6f, 0.7f);
  pcTexto(172.0f, 14.0f, 124.0f, pcX(AJ_POSTER_PROV), 9.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcArte(186.0f, 30.0f, 96.0f, 144.0f, 8.0f, 1, 1.0f, 0);
  pcRet(186.0f, 150.0f, 96.0f, 24.0f, 8.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t0 != 0.0f ? 0.8f : 0.35f));
  pcTexto(186.0f, 157.0f, 96.0f, "IMDb 8,5 · RT 92%", 9.0f, PC_C(NV_C_GLASS_FG), (t0 != 0.0f ? 1.0f : 0.45f), 700, 1, NULL);
  pcIcone("aj_key-round", 137.0f, 120.0f, 16.0f, PC_C(NV_C_GLASS_FG), 0.7f);
  if (pcFoco(2, AJ_POSTER_PROV, AJ_POSTER_TESTAR)) {
    pcZ(186.0f, 30.0f, 96.0f, 144.0f, 8.0f);
  }
  if (pcFoco(3, AJ_FANART_CHAVE, AJ_POSTER_CHAVE, AJ_POSTER_TOKEN)) {
    pcZ(133.0f, 116.0f, 24.0f, 24.0f, 6.0f);
  }
  if (pcFoco(3, AJ_POSTER_INST, AJ_POSTER_EXTRA, AJ_POSTER_MODELO)) {
    pcZ(128.0f, 90.0f, 38.0f, 24.0f, 6.0f);
  }
}
static void pc_trailers(void) {
  int t0 = pcV(AJ_DET_TRAILER) > 0.5f;
  float t1 = pcV(AJ_FOCO_TRAILER);
  int t2 = pcV(AJ_HERO_TRAILER) > 0.5f;
  int t3 = (t1 != 0.0f ? 1.0f : 0.0f) > 0.5f;
  int t4 = pcV(AJ_DET_TRAILER_AUTO) > 0.5f;
  pcRet(16.0f, 26.0f, 92.0f, 60.0f, 7.0f, PC_C(NV_C_SOLID_CHIP), 1.0f);
  pcArte(20.0f, 30.0f, 84.0f, 34.0f, 4.0f, 0, (t2 ? 1.0f : 0.3f), 0);
  pcArea("M58 44L69 50.500L58 57Z", PC_C(NV_C_GLASS_FG), (t2 ? 1.0f : 0.25f));
  pcTexto(16.0f, 94.0f, 92.0f, i18n("No destaque"), 10.5f, PC_C(NV_C_GLASS_FG), (t2 ? 1.0f : 0.6f), 700, 1, NULL);
  pcTexto(16.0f, 109.0f, 92.0f, (t2 ? pcJ(2, pcJ(3, "", i18n("após"), " "), pcX(AJ_HERO_TRAILER_ESPERA)) : i18n("não toca")), 9.0f, PC_C(NV_C_GLASS_FG), 0.65f, 500, 1, NULL);
  if (pcFoco(2, AJ_HERO_TRAILER, AJ_HERO_TRAILER_ESPERA)) {
    pcZ(16.0f, 26.0f, 92.0f, 60.0f, 7.0f);
  }
  pcRet(114.0f, 26.0f, 92.0f, 60.0f, 7.0f, PC_C(NV_C_SOLID_CHIP), 1.0f);
  pcArte(122.0f, 36.0f, 22.0f, 34.0f, 3.0f, 2, 0.4f, 0);
  pcArte(148.0f, 34.0f, 40.0f, 38.0f, 4.0f, 0, (t3 ? 1.0f : 0.3f), 0);
  pcArea("M156 44L167 50.500L156 57Z", PC_C(NV_C_GLASS_FG), (t3 ? 1.0f : 0.25f));
  pcTexto(114.0f, 94.0f, 92.0f, i18n("No cartaz"), 10.5f, PC_C(NV_C_GLASS_FG), (t3 ? 1.0f : 0.6f), 700, 1, NULL);
  pcTexto(114.0f, 109.0f, 92.0f, (t3 ? i18n("toca") : i18n("não toca")), 9.0f, PC_C(NV_C_GLASS_FG), 0.65f, 500, 1, NULL);
  if (pcFoco(1, AJ_FOCO_TRAILER)) {
    pcZ(114.0f, 26.0f, 92.0f, 60.0f, 7.0f);
  }
  pcRet(212.0f, 26.0f, 92.0f, 60.0f, 7.0f, PC_C(NV_C_SOLID_CHIP), 1.0f);
  pcArte(216.0f, 30.0f, 84.0f, 52.0f, 4.0f, 0, (t4 ? 1.0f : 0.3f), 0);
  pcArea("M254 44L265 50.500L254 57Z", PC_C(NV_C_GLASS_FG), (t4 ? 1.0f : 0.25f));
  pcTexto(212.0f, 94.0f, 92.0f, i18n("Na página"), 10.5f, PC_C(NV_C_GLASS_FG), (t4 ? 1.0f : 0.6f), 700, 1, NULL);
  pcTexto(212.0f, 109.0f, 92.0f, (t4 ? i18n("toca") : i18n("não toca")), 9.0f, PC_C(NV_C_GLASS_FG), 0.65f, 500, 1, NULL);
  if (pcFoco(2, AJ_DET_TRAILER_AUTO, AJ_DET_TRAILER)) {
    pcZ(212.0f, 26.0f, 92.0f, 60.0f, 7.0f);
  }
  if (t0) {
    pcDisco(28.0f, 154.0f, 2.8f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
    pcTexto(36.0f, 149.0f, 151.0f, i18n("Botão Trailer na página"), 9.0f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 0, NULL);
  } else {
    pcAnel(28.0f, 154.0f, 2.4f, PC_C(NV_C_GLASS_FG), 1.2f, 0.5f);
    pcTexto(36.0f, 149.0f, 131.0f, i18n("Sem botão na página"), 9.0f, PC_C(NV_C_GLASS_FG), 0.5f, 500, 0, NULL);
  }
  pcTexto(24.0f, 174.0f, 272.0f, pcJ(3, pcX(AJ_TRAILER_QUAL), " · ", pcX(AJ_TRAILER_ASPECTO)), 9.5f, PC_C(NV_C_GLASS_FG), 0.75f, 600, 0, NULL);
  if (pcFoco(2, AJ_TRAILER_QUAL, AJ_TRAILER_ASPECTO)) {
    pcZ(22.0f, 172.0f, 160.0f, 15.0f, 6.0f);
  }
}
static void pc_somtrailer(void) {
  float t0 = pcV(AJ_HERO_TRAILER_SOM);
  int t1 = pcV(AJ_LOGO_TRAILER) < 0.5f;
  pcArte(24.0f, 14.0f, 272.0f, 122.0f, 8.0f, 0, 1.0f, 0);
  if (t1) {
    pcArte(36.0f, 100.0f, 110.0f, 17.0f, 0.0f, 9, 1.0f, 1);
  } else {
    pcBorda(34.0f, 96.0f, 114.0f, 24.0f, 4.0f, PC_C(NV_C_GLASS_FG), 1.0f, 0.4f);
  }
  pcIcone((t0 > 0.5f ? "aj_volume-2" : "aj_volume-x"), 268.0f, 22.0f, 18.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(25.0f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((pcFase * 6.0f)))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((pcFase * 6.0f)))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(31.2f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((0.9f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((0.9f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(37.4f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((1.8f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((1.8f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(43.6f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((2.7f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((2.7f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(49.8f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((3.6f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((3.6f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(56.0f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((4.5f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((4.5f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(62.2f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((5.4f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((5.4f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(68.4f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((6.3f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((6.3f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(74.6f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((7.2f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((7.2f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(80.8f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((8.1f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((8.1f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(87.0f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((9.0f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((9.0f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(93.2f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((9.9f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((9.9f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(99.4f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((10.8f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((10.8f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(105.6f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((11.7f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((11.7f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(111.8f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((12.6f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((12.6f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(118.0f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((13.5f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((13.5f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(124.2f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((14.4f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((14.4f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(130.4f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((15.3f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((15.3f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(136.6f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((16.2f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((16.2f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(142.8f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((17.1f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((17.1f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(149.0f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((18.0f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((18.0f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(155.2f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((18.9f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((18.9f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(161.4f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((19.8f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((19.8f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(167.6f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((20.7f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((20.7f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(173.8f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((21.6f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((21.6f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(180.0f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((22.5f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((22.5f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(186.2f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((23.4f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((23.4f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(192.4f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((24.3f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((24.3f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(198.6f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((25.2f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((25.2f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(204.8f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((26.1f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((26.1f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(211.0f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((27.0f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((27.0f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(217.2f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((27.9f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((27.9f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(223.4f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((28.8f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((28.8f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(229.6f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((29.7f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((29.7f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(235.8f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((30.6f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((30.6f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(242.0f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((31.5f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((31.5f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(248.2f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((32.4f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((32.4f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(254.4f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((33.3f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((33.3f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(260.6f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((34.2f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((34.2f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(266.8f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((35.1f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((35.1f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(273.0f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((36.0f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((36.0f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(279.2f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((36.9f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((36.9f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(285.4f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((37.8f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((37.8f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcRet(291.6f, (156.0f - (pcMi(1.2f, (9.0f * fabsf(sinf((38.7f + (pcFase * 6.0f))))), t0) / 1.0f)), 3.0f, fmaxf(0.0f, pcMi(2.4f, (18.0f * fabsf(sinf((38.7f + (pcFase * 6.0f))))), t0)), 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), pcMi(0.3f, 1.0f, t0));
  pcTexto(24.0f, 178.0f, 272.0f, pcJ(3, pcX(AJ_TRAILER_FONTE), " · ", pcX(AJ_TRAILER_AUDIO)), 9.5f, PC_C(NV_C_GLASS_FG), 0.75f, 600, 0, NULL);
  if (pcFoco(1, AJ_HERO_TRAILER_SOM)) {
    pcZ(24.0f, 144.0f, 272.0f, 24.0f, 6.0f);
  }
  if (pcFoco(1, AJ_LOGO_TRAILER)) {
    pcZ(34.0f, 96.0f, 114.0f, 24.0f, 6.0f);
  }
  if (pcFoco(2, AJ_TRAILER_FONTE, AJ_TRAILER_AUDIO)) {
    pcZ(22.0f, 176.0f, 170.0f, 15.0f, 6.0f);
  }
  if (pcFoco(1, AJ_TRAILER_ZOOM_TPK)) {
    pcZ(24.0f, 14.0f, 272.0f, 122.0f, 8.0f);
  }
}
static void pc_perfil(void) {
  int t0 = pcV(AJ_REMEMBER_PROFILE) > 0.5f;
  int t1 = pcV(AJ_PERFIL_INFANTIL) > 0.5f;
  int t2 = pcV(AJ_PERFIL_LIVETV) > 0.5f;
  pcDisco(64.0f, 56.0f, 30.0f, PC_C(NV_C_AVATAR_VIOLET), 1.0f);
  pcIcone("aj_user", 48.0f, 40.0f, 32.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(108.0f, 34.0f, 170.0f, pcX(AJ_PERFIL_ATIVO), 18.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcTexto(108.0f, 58.0f, 190.0f, (t0 ? i18n("entra direto neste perfil") : i18n("pergunta quem é ao abrir")), 9.5f, PC_C(NV_C_GLASS_FG), 0.7f, 500, 0, NULL);
  if (t1) {
    pcDisco(112.0f, 82.0f, 2.8f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  } else {
    pcAnel(112.0f, 82.0f, 2.4f, PC_C(NV_C_GLASS_FG), 1.2f, 0.5f);
  }
  pcTexto(120.0f, 77.0f, 76.0f, i18n("Infantil"), 9.0f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.5f), (int)(t1 ? 600.0f : 500.0f), 0, NULL);
  if (t2) {
    pcDisco(176.0f, 82.0f, 2.8f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  } else {
    pcAnel(176.0f, 82.0f, 2.4f, PC_C(NV_C_GLASS_FG), 1.2f, 0.5f);
  }
  pcTexto(184.0f, 77.0f, 86.0f, i18n("TV ao vivo"), 9.0f, PC_C(NV_C_GLASS_FG), (t2 ? 1.0f : 0.5f), (int)(t2 ? 600.0f : 500.0f), 0, NULL);
  pcTraco("M64 96V120H56M64 120H264V130", PC_C(NV_C_GLASS_FG), 1.5f, 0.3f);
  pcRet(24.0f, 176.0f, 86.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), 0.13f);
  pcIcone("aj_tv", 34.0f, 145.0f, 16.0f, PC_C(NV_C_GLASS_FG), 0.95f);
  pcTexto(56.0f, 148.0f, 52.0f, i18n("Esta TV"), 9.5f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 0, NULL);
  pcRet(117.0f, 176.0f, 86.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), 0.13f);
  pcIcone("aj_monitor", 127.0f, 145.0f, 16.0f, PC_C(NV_C_GLASS_FG), 0.95f);
  pcTexto(149.0f, 148.0f, 52.0f, i18n("Outra TV"), 9.5f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 0, NULL);
  pcRet(210.0f, 176.0f, 86.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), 0.13f);
  pcIcone("aj_smartphone", 220.0f, 145.0f, 16.0f, PC_C(NV_C_GLASS_FG), 0.95f);
  pcTexto(242.0f, 148.0f, 52.0f, i18n("Celular"), 9.5f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 0, NULL);
  if (pcFoco(1, AJ_REMEMBER_PROFILE)) {
    pcZ(106.0f, 56.0f, 150.0f, 15.0f, 6.0f);
  }
  if (pcFoco(1, AJ_PERFIL_INFANTIL)) {
    pcZ(108.0f, 74.0f, 56.0f, 16.0f, 8.0f);
  }
  if (pcFoco(1, AJ_PERFIL_LIVETV)) {
    pcZ(172.0f, 74.0f, 66.0f, 16.0f, 8.0f);
  }
  if (pcFoco(1, AJ_SYNC)) {
    pcZ(24.0f, 130.0f, 272.0f, 46.0f, 9.0f);
  }
  if (pcFoco(6, AJ_PERFIL_ATIVO, AJ_PERFIL_PESQ, AJ_PERFIL_EDITAR, AJ_AMIGOS_PERFIS, AJ_SAIR, AJ_LOGIN_CODIGO)) {
    pcZ(32.0f, 24.0f, 64.0f, 64.0f, 32.0f);
  }
}
static void pc_trakt(void) {
  int t0 = pcV(AJ_HIST_CONTA) > 0.5f;
  int t1 = pcV(AJ_DIARIO_NUVEM) > 0.5f;
  int t2 = pcV(AJ_SOCIAL) > 0.5f;
  pcRet(113.0f, 67.0f, 94.0f, 56.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcArte(116.0f, 70.0f, 88.0f, 50.0f, 5.0f, 0, 1.0f, 0);
  pcTexto(116.0f, 130.0f, 88.0f, i18n("Esta TV"), 9.5f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 1, NULL);
  pcDisco(55.0f, 86.0f, 17.0f, PC_C(NV_C_AJ_MARCA_TRAKT), 1.0f);
  pcTexto(38.0f, 78.5f, 34.0f, "T", 14.0f, PC_C(NV_C_AC_BRANCO), 1.0f, 800, 1, NULL);
  pcTexto(20.0f, 110.0f, 70.0f, i18n("Trakt"), 11.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  if (pcFoco(1, AJ_TRAKT)) {
    pcZ(30.0f, 66.0f, 50.0f, 60.0f, 10.0f);
  }
  pcDisco(265.0f, 86.0f, 17.0f, PC_C(NV_C_AJ_PECA_E8E8E8), 1.0f);
  pcTexto(248.0f, 78.5f, 34.0f, "S", 14.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f, 800, 1, NULL);
  pcTexto(230.0f, 110.0f, 70.0f, i18n("Simkl"), 11.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  if (pcFoco(1, AJ_SIMKL)) {
    pcZ(240.0f, 66.0f, 50.0f, 60.0f, 10.0f);
  }
  pcTraco("M78 86H108M212 86H242", PC_C(NV_C_GLASS_FG), 1.6f, 0.35f);
  pcTexto(24.0f, 20.0f, 272.0f, i18n("Histórico, listas e notas nos dois sentidos"), 9.5f, PC_C(NV_C_GLASS_FG), 0.65f, 500, 1, NULL);
  if (t0) {
    pcDisco(40.0f, 168.0f, 2.8f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  } else {
    pcAnel(40.0f, 168.0f, 2.4f, PC_C(NV_C_GLASS_FG), 1.2f, 0.5f);
  }
  pcTexto(48.0f, 163.0f, 81.0f, i18n("Histórico"), 9.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 600.0f : 500.0f), 0, NULL);
  if (pcFoco(1, AJ_HIST_CONTA)) {
    pcZ(36.0f, 160.0f, 61.0f, 16.0f, 8.0f);
  }
  if (t1) {
    pcDisco(132.0f, 168.0f, 2.8f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  } else {
    pcAnel(132.0f, 168.0f, 2.4f, PC_C(NV_C_GLASS_FG), 1.2f, 0.5f);
  }
  pcTexto(140.0f, 163.0f, 66.0f, i18n("Diário"), 9.0f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.5f), (int)(t1 ? 600.0f : 500.0f), 0, NULL);
  if (pcFoco(1, AJ_DIARIO_NUVEM)) {
    pcZ(128.0f, 160.0f, 46.0f, 16.0f, 8.0f);
  }
  if (t2) {
    pcDisco(224.0f, 168.0f, 2.8f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  } else {
    pcAnel(224.0f, 168.0f, 2.4f, PC_C(NV_C_GLASS_FG), 1.2f, 0.5f);
  }
  pcTexto(232.0f, 163.0f, 66.0f, i18n("Amigos"), 9.0f, PC_C(NV_C_GLASS_FG), (t2 ? 1.0f : 0.5f), (int)(t2 ? 600.0f : 500.0f), 0, NULL);
  if (pcFoco(1, AJ_SOCIAL)) {
    pcZ(220.0f, 160.0f, 46.0f, 16.0f, 8.0f);
  }
  pcTexto(24.0f, 184.0f, 170.0f, pcJ(2, pcJ(3, "", i18n("Salvos vão para"), ": "), pcX(AJ_SALVOS_DEST)), 9.0f, PC_C(NV_C_GLASS_FG), 0.0f, 500, 0, NULL);
  if (pcFoco(2, AJ_SALVOS_DEST, AJ_DISCORD)) {
    pcZ(116.0f, 70.0f, 88.0f, 50.0f, 6.0f);
  }
}
static void pc_conquistas(void) {
  float t0 = pcV(AJ_CONQ_LIGADO);
  int t1 = pcV(AJ_CONQ_DICAS) > 0.5f;
  pcAnel(70.0f, 62.0f, 31.0f, PC_C(NV_C_GOLD), 3.0f, t0);
  pcDisco(70.0f, 62.0f, 25.0f, PC_C(NV_C_GOLD), (t0 * 0.95f));
  pcIcone("aj_clapperboard", 58.0f, 50.0f, 24.0f, PC_C(NV_C_AJ_FOCO_TINTA), pcMi(0.2f, 1.0f, t0));
  pcTexto(30.0f, 102.0f, 80.0f, i18n("Maratona"), 10.5f, PC_C(NV_C_GLASS_FG), pcMi(0.25f, 1.0f, t0), 700, 1, NULL);
  pcAnel(160.0f, 62.0f, 31.0f, PC_C(NV_C_AJ_MARCA_STALKER), 3.0f, t0);
  pcDisco(160.0f, 62.0f, 25.0f, PC_C(NV_C_AJ_MARCA_STALKER), (t0 * 0.95f));
  pcIcone("aj_moon", 148.0f, 50.0f, 24.0f, PC_C(NV_C_AJ_FOCO_TINTA), pcMi(0.2f, 1.0f, t0));
  pcTexto(120.0f, 102.0f, 80.0f, i18n("Coruja"), 10.5f, PC_C(NV_C_GLASS_FG), pcMi(0.25f, 1.0f, t0), 700, 1, NULL);
  pcAnel(250.0f, 62.0f, 31.0f, PC_C(NV_C_GLASS_FG), 3.0f, (t0 * 0.3f));
  pcDisco(250.0f, 62.0f, 25.0f, PC_C(NV_C_GLASS_FG), (t0 * 0.1f));
  pcIcone("aj_lock", 238.0f, 50.0f, 24.0f, PC_C(NV_C_GLASS_FG), pcMi(0.2f, 1.0f, t0));
  pcTexto(210.0f, 102.0f, 80.0f, i18n("Secreta"), 10.5f, PC_C(NV_C_GLASS_FG), pcMi(0.25f, 1.0f, t0), 700, 1, NULL);
  pcTexto(204.0f, 117.0f, 92.0f, (t1 ? i18n("pista: depois da meia-noite") : "???"), 8.5f, PC_C(NV_C_GLASS_FG), (0.65f * t0), 500, 1, NULL);
  pcRet(70.0f, 152.0f, 180.0f, 30.0f, 15.0f, PC_C(NV_C_GLASS_FG), pcMi(0.03f, 0.14f, (pcV(AJ_CONQ_AVISO) * t0)));
  pcIcone("aj_trophy", 82.0f, 159.0f, 15.0f, PC_C(NV_C_GOLD), pcMi(0.2f, 1.0f, (pcV(AJ_CONQ_AVISO) * t0)));
  pcTexto(104.0f, 161.5f, 144.0f, i18n("Conquista nova, após os créditos"), 9.0f, PC_C(NV_C_GLASS_FG), pcMi(0.2f, 1.0f, (pcV(AJ_CONQ_AVISO) * t0)), 600, 0, NULL);
  if (pcFoco(1, AJ_CONQ_LIGADO)) {
    pcZ(24.0f, 26.0f, 272.0f, 86.0f, 9.0f);
  }
  if (pcFoco(1, AJ_CONQ_DICAS)) {
    pcZ(204.0f, 114.0f, 92.0f, 28.0f, 6.0f);
  }
  if (pcFoco(1, AJ_CONQ_AVISO)) {
    pcZ(70.0f, 152.0f, 180.0f, 30.0f, 15.0f);
  }
}
static void pc_enquete(void) {
  float t0 = pcV(AJ_ENQUETES);
  pcRet(60.0f, 22.0f, 200.0f, 140.0f, 6.0f, PC_C(NV_C_GLASS_FG), (pcMi(0.04f, 0.12f, t0) * 0.42f));
  pcIcone("aj_vote", 74.0f, 36.0f, 18.0f, PC_C(NV_C_GLASS_FG), t0);
  pcTexto(98.0f, 39.0f, 170.0f, i18n("Enquete do Nuvio"), 11.0f, PC_C(NV_C_GLASS_FG), pcMi(0.3f, 1.0f, t0), 700, 0, NULL);
  pcTexto(74.0f, 64.0f, 170.0f, i18n("O que melhorar primeiro?"), 10.0f, PC_C(NV_C_GLASS_FG), pcMi(0.3f, 0.85f, t0), 500, 0, NULL);
  pcAnel(80.0f, 91.0f, 4.0f, PC_C(NV_C_GLASS_FG), 1.3f, pcMi(0.2f, 0.7f, t0));
  pcTexto(92.0f, 85.5f, 170.0f, i18n("Busca"), 10.0f, PC_C(NV_C_GLASS_FG), pcMi(0.25f, 1.0f, t0), 600, 0, NULL);
  pcRet(92.0f, 102.0f, 150.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcAnel(80.0f, 115.0f, 4.0f, PC_C(NV_C_GLASS_FG), 1.3f, pcMi(0.2f, 0.7f, t0));
  pcTexto(92.0f, 109.5f, 170.0f, i18n("Guia de TV"), 10.0f, PC_C(NV_C_GLASS_FG), pcMi(0.25f, 1.0f, t0), 600, 0, NULL);
  pcRet(92.0f, 126.0f, 150.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcAnel(80.0f, 139.0f, 4.0f, PC_C(NV_C_GLASS_FG), 1.3f, pcMi(0.2f, 0.7f, t0));
  pcTexto(92.0f, 133.5f, 170.0f, i18n("Legendas"), 10.0f, PC_C(NV_C_GLASS_FG), pcMi(0.25f, 1.0f, t0), 600, 0, NULL);
  pcTexto(24.0f, 174.0f, 272.0f, (t0 > 0.5f ? i18n("aparece de vez em quando, na Tela inicial") : i18n("nenhuma pergunta aparece")), 9.5f, PC_C(NV_C_GLASS_FG), 0.7f, 500, 1, NULL);
  if (pcFoco(1, AJ_ENQUETES)) {
    pcZ(60.0f, 22.0f, 200.0f, 140.0f, 9.0f);
  }
}
static void pc_celulares(void) {
  pcRet(21.0f, 31.0f, 174.0f, 102.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcArte(24.0f, 34.0f, 168.0f, 96.0f, 5.0f, 0, 1.0f, 0);
  pcRet(82.8f, 136.0f, 50.4f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(44.0f, 100.0f, 128.0f, 18.0f, 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.72f);
  pcTexto(56.0f, 105.0f, 110.0f, i18n("um suspense curto"), 9.5f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 0, NULL);
  pcRet(224.0f, 26.0f, 72.0f, 138.0f, 14.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcRet(228.0f, 30.0f, 64.0f, 130.0f, 11.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f);
  pcTexto(228.0f, 42.0f, 64.0f, i18n("Nuvio"), 9.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcRet(234.0f, 60.0f, 52.0f, 18.0f, 6.0f, PC_C(NV_C_GLASS_FG), 0.12f);
  pcTexto(240.0f, 65.0f, 44.0f, i18n("um suspense curto"), 6.5f, PC_C(NV_C_GLASS_FG), 0.9f, 500, 0, NULL);
  pcRet(234.0f, 90.0f, 7.4f, 8.5f, 2.0f, PC_C(NV_C_GLASS_FG), 0.22f);
  pcRet(242.9f, 90.0f, 7.4f, 8.5f, 2.0f, PC_C(NV_C_GLASS_FG), 0.22f);
  pcRet(251.8f, 90.0f, 7.4f, 8.5f, 2.0f, PC_C(NV_C_GLASS_FG), 0.22f);
  pcRet(260.7f, 90.0f, 7.4f, 8.5f, 2.0f, PC_C(NV_C_GLASS_FG), 0.22f);
  pcRet(269.6f, 90.0f, 7.4f, 8.5f, 2.0f, PC_C(NV_C_GLASS_FG), 0.22f);
  pcRet(278.5f, 90.0f, 7.4f, 8.5f, 2.0f, PC_C(NV_C_GLASS_FG), 0.22f);
  pcRet(234.0f, 101.0f, 7.4f, 8.5f, 2.0f, PC_C(NV_C_GLASS_FG), 0.22f);
  pcRet(242.9f, 101.0f, 7.4f, 8.5f, 2.0f, PC_C(NV_C_GLASS_FG), 0.22f);
  pcRet(251.8f, 101.0f, 7.4f, 8.5f, 2.0f, PC_C(NV_C_GLASS_FG), 0.22f);
  pcRet(260.7f, 101.0f, 7.4f, 8.5f, 2.0f, PC_C(NV_C_GLASS_FG), 0.22f);
  pcRet(269.6f, 101.0f, 7.4f, 8.5f, 2.0f, PC_C(NV_C_GLASS_FG), 0.22f);
  pcRet(278.5f, 101.0f, 7.4f, 8.5f, 2.0f, PC_C(NV_C_GLASS_FG), 0.22f);
  pcRet(234.0f, 112.0f, 7.4f, 8.5f, 2.0f, PC_C(NV_C_GLASS_FG), 0.22f);
  pcRet(242.9f, 112.0f, 7.4f, 8.5f, 2.0f, PC_C(NV_C_GLASS_FG), 0.22f);
  pcRet(251.8f, 112.0f, 7.4f, 8.5f, 2.0f, PC_C(NV_C_GLASS_FG), 0.22f);
  pcRet(260.7f, 112.0f, 7.4f, 8.5f, 2.0f, PC_C(NV_C_GLASS_FG), 0.22f);
  pcRet(269.6f, 112.0f, 7.4f, 8.5f, 2.0f, PC_C(NV_C_GLASS_FG), 0.22f);
  pcRet(278.5f, 112.0f, 7.4f, 8.5f, 2.0f, PC_C(NV_C_GLASS_FG), 0.22f);
  pcRet(234.0f, 128.0f, 52.0f, 14.0f, 7.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcTexto(234.0f, 131.0f, 52.0f, i18n("Enviar"), 7.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcTraco("M222 109H196", PC_C(NV_C_ACCENT), 1.8f, 1.0f);
  pcTraco("M202 103L196 109L202 115", PC_C(NV_C_ACCENT), 1.8f, 1.0f);
  if (pcFoco(1, AJ_CEL_CONECTAR)) {
    pcZ(222.0f, 24.0f, 76.0f, 142.0f, 15.0f);
  }
}
static void pc_sessao(void) {
  pcRet(95.0f, 13.0f, 130.0f, 76.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcArte(98.0f, 16.0f, 124.0f, 70.0f, 5.0f, 0, 1.0f, 0);
  pcRet(141.4f, 92.0f, 37.2f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(36.0f, 126.0f, 28.0f, 48.0f, 6.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcRet(39.0f, 130.0f, 22.0f, 40.0f, 3.0f, PC_C(NV_C_AVATAR_VIOLET), 1.0f);
  pcTraco("M50 122C50 108 160 114 160 100", PC_C(NV_C_GLASS_FG), 1.6f, 0.35f);
  pcTexto(10.0f, 180.0f, 80.0f, i18n("Você"), 9.5f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 1, NULL);
  pcRet(146.0f, 126.0f, 28.0f, 48.0f, 6.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcRet(149.0f, 130.0f, 22.0f, 40.0f, 3.0f, PC_C(NV_C_PROFILE_3), 1.0f);
  pcTraco("M160 122C160 108 160 114 160 100", PC_C(NV_C_GLASS_FG), 1.6f, 0.35f);
  pcTexto(120.0f, 180.0f, 80.0f, i18n("Amigo"), 9.5f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 1, NULL);
  pcRet(256.0f, 126.0f, 28.0f, 48.0f, 6.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcRet(259.0f, 130.0f, 22.0f, 40.0f, 3.0f, PC_C(NV_C_PROFILE_4), 1.0f);
  pcTraco("M270 122C270 108 160 114 160 100", PC_C(NV_C_GLASS_FG), 1.6f, 0.35f);
  pcTexto(230.0f, 180.0f, 80.0f, i18n("Amiga"), 9.5f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 1, NULL);
  if (pcFoco(1, AJ_SESSAO_SALA)) {
    pcZ(34.0f, 120.0f, 252.0f, 58.0f, 8.0f);
  }
}
static void pc_servidor(void) {
  pcRet(21.0f, 55.0f, 102.0f, 60.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcArte(24.0f, 58.0f, 96.0f, 54.0f, 5.0f, 0, 1.0f, 0);
  pcRet(57.6f, 118.0f, 28.8f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcTraco("M130 86H190", PC_C(NV_C_GLASS_FG), 1.8f, 0.5f);
  pcTraco("M184 80L190 86L184 92", PC_C(NV_C_GLASS_FG), 1.8f, 0.5f);
  pcRet(200.0f, 42.0f, 96.0f, 88.0f, 10.0f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcIcone("aj_server", 232.0f, 54.0f, 32.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(200.0f, 100.0f, 96.0f, i18n("Servidor Nuvio"), 9.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcRet(24.0f, 178.0f, 272.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), 0.13f);
  pcTexto(36.0f, 157.0f, 240.0f, "https://…", 11.0f, PC_C(NV_C_GLASS_FG), 0.75f, 600, 0, NULL);
  if (pcFoco(1, AJ_NUVIO_BACKEND_URL)) {
    pcZ(24.0f, 146.0f, 272.0f, 32.0f, 9.0f);
  }
}
static void pc_tela(void) {
  pcArte(24.0f, 29.12f, 268.96f, 150.88f, 5.0f, 0, 0.35f, 0);
  pcBorda(24.0f, 29.12f, 268.96f, 150.88f, 5.0f, PC_C(NV_C_GLASS_FG), 1.2f, 0.7f);
  pcRet(252.96f, 33.12f, 36.0f, 15.0f, 7.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.7f);
  pcTexto(252.96f, 36.62f, 36.0f, "4K", 8.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcArte(24.0f, 73.28f, 190.24f, 106.72f, 5.0f, 0, 0.6f, 0);
  pcBorda(24.0f, 73.28f, 190.24f, 106.72f, 5.0f, PC_C(NV_C_GLASS_FG), 1.2f, 0.7f);
  pcRet(174.24f, 77.28f, 36.0f, 15.0f, 7.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.7f);
  pcTexto(174.24f, 80.78f, 36.0f, "1080p", 8.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcArte(24.0f, 111.92f, 121.36f, 68.08f, 5.0f, 0, 1.0f, 0);
  pcBorda(24.0f, 111.92f, 121.36f, 68.08f, 5.0f, PC_C(NV_C_GLASS_FG), 1.2f, 0.7f);
  pcRet(105.36f, 115.92f, 36.0f, 15.0f, 7.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.7f);
  pcTexto(105.36f, 119.42f, 36.0f, "720p", 8.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcTexto(24.0f, 10.0f, 200.0f, pcJ(2, pcJ(3, "", i18n("Menus em"), " "), pcX(AJ_RESOLUCAO)), 10.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  if (pcFoco(5, AJ_RESOLUCAO, AJ_AMPLIAR_UI, AJ_AMPLIACAO_ALGO, AJ_AMPLIACAO_NITIDEZ, AJ_QUALIDADE_IMG)) {
    pcZ(24.0f, 29.0f, 269.0f, 151.0f, 6.0f);
  }
  if (pcFoco(5, AJ_GPU_EFEITOS, AJ_NAV_RAPIDA, AJ_CALIBRAR, AJ_LUZ_FUNDO, AJ_TEXTO_BRILHO)) {
    pcZ(24.0f, 112.0f, 121.0f, 68.0f, 6.0f);
  }
}
static void pc_diagnostico(void) {
  pcAnel(84.0f, 84.0f, 48.0f, PC_C(NV_C_GLASS_FG), 8.0f, 0.12f);
  pcTraco("M50 118A48 48 0 1 1 118 118", PC_C(NV_C_DOCK_ASSISTINDO), 8.0f, 1.0f);
  pcTexto(44.0f, 66.0f, 80.0f, "92", 30.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcTexto(44.0f, 98.0f, 80.0f, i18n("Mbps · exemplo"), 8.5f, PC_C(NV_C_GLASS_FG), 0.65f, 500, 1, NULL);
  pcTexto(172.0f, 28.0f, 170.0f, i18n("Imagens"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 0, NULL);
  pcRet(172.0f, 42.0f, 124.0f, 8.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.14f);
  pcRet(172.0f, 42.0f, 64.0f, 8.0f, 4.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcTexto(172.0f, 56.0f, 170.0f, pcX(AJ_ESPACO), 9.5f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 0, NULL);
  pcTexto(172.0f, 80.0f, 170.0f, i18n("Limite"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 0, NULL);
  pcTexto(172.0f, 92.0f, 170.0f, pcX(AJ_TEX_MB), 12.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcTexto(172.0f, 118.0f, 170.0f, i18n("Medidor na tela"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 0, NULL);
  pcTexto(172.0f, 130.0f, 170.0f, pcX(AJ_MEDIDOR), 12.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcDisco(36.0f, 172.0f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 0.9f);
  pcTraco("M33 172L35 174.6L39.4 169.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 0.9f);
  pcTexto(48.0f, 167.0f, 70.0f, i18n("Rede"), 10.0f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 0, NULL);
  pcDisco(128.0f, 172.0f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 0.9f);
  pcTraco("M125 172L127 174.6L131.4 169.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 0.9f);
  pcTexto(140.0f, 167.0f, 70.0f, i18n("Vídeo"), 10.0f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 0, NULL);
  pcDisco(220.0f, 172.0f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 0.9f);
  pcTraco("M217 172L219 174.6L223.4 169.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 0.9f);
  pcTexto(232.0f, 167.0f, 70.0f, i18n("Memória"), 10.0f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 0, NULL);
  if (pcFoco(1, AJ_VELOCIDADE)) {
    pcZ(34.0f, 34.0f, 100.0f, 92.0f, 20.0f);
  }
  if (pcFoco(2, AJ_ESPACO, AJ_TV_HOME)) {
    pcZ(170.0f, 26.0f, 128.0f, 42.0f, 6.0f);
  }
  if (pcFoco(1, AJ_TEX_MB)) {
    pcZ(170.0f, 78.0f, 128.0f, 28.0f, 6.0f);
  }
  if (pcFoco(1, AJ_MEDIDOR)) {
    pcZ(170.0f, 116.0f, 128.0f, 28.0f, 6.0f);
  }
  if (pcFoco(1, AJ_DIAGNOSTICO)) {
    pcZ(24.0f, 160.0f, 272.0f, 24.0f, 6.0f);
  }
}
static void pc_ajuda(void) {
  pcRet(24.0f, 24.0f, 86.0f, 90.0f, 6.0f, PC_C(NV_C_GLASS_FG), 0.0504f);
  pcIcone("aj_book-open", 52.0f, 42.0f, 30.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(24.0f, 88.0f, 86.0f, i18n("Guia de uso"), 10.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  if (pcFoco(1, AJ_GUIA)) {
    pcZ(24.0f, 24.0f, 86.0f, 90.0f, 9.0f);
  }
  pcRet(117.0f, 24.0f, 86.0f, 90.0f, 6.0f, PC_C(NV_C_GLASS_FG), 0.0504f);
  pcIcone("aj_gift", 145.0f, 42.0f, 30.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(117.0f, 88.0f, 86.0f, i18n("Novidades"), 10.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  if (pcFoco(1, AJ_NOVIDADES20)) {
    pcZ(117.0f, 24.0f, 86.0f, 90.0f, 9.0f);
  }
  pcRet(210.0f, 24.0f, 86.0f, 90.0f, 6.0f, PC_C(NV_C_GLASS_FG), 0.0504f);
  pcIcone("aj_gamepad-2", 238.0f, 42.0f, 30.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(210.0f, 88.0f, 86.0f, i18n("Controle"), 10.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  if (pcFoco(1, AJ_DICASCONTROLE)) {
    pcZ(210.0f, 24.0f, 86.0f, 90.0f, 9.0f);
  }
  pcRet(24.0f, 170.0f, 133.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), 0.104f);
  pcIcone("aj_heart", 36.0f, 141.0f, 16.0f, PC_C(NV_C_GLASS_FG), 0.9f);
  pcTexto(60.0f, 144.0f, 94.0f, i18n("Apoiar o projeto"), 10.0f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 0, NULL);
  if (pcFoco(1, AJ_APOIAR)) {
    pcZ(24.0f, 128.0f, 133.0f, 42.0f, 9.0f);
  }
  pcRet(163.0f, 170.0f, 133.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), 0.104f);
  pcIcone("aj_scale", 175.0f, 141.0f, 16.0f, PC_C(NV_C_GLASS_FG), 0.9f);
  pcTexto(199.0f, 144.0f, 94.0f, i18n("Aviso legal"), 10.0f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 0, NULL);
  if (pcFoco(1, AJ_AVISO_LEGAL)) {
    pcZ(163.0f, 128.0f, 133.0f, 42.0f, 9.0f);
  }
}
static void pc_farol(void) {
  float t0 = pcV(AJ_FAROL_RECOMENDAR);
  int t1 = pcV(AJ_FAROL_LLM_SO_ESTA_TV) > 0.5f;
  pcTexto(24.0f, 12.0f, 272.0f, i18n("O que você costuma ver"), 9.5f, PC_C(NV_C_GLASS_FG), 0.65f, 500, 0, NULL);
  pcDisco(60.0f, 60.0f, 25.0f, PC_C(NV_C_AJ_MARCA_STALKER), 0.9f);
  pcTexto(30.0f, 55.0f, 60.0f, i18n("Suspense"), 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f, 700, 1, NULL);
  pcDisco(122.0f, 52.0f, 19.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcTexto(92.0f, 47.0f, 60.0f, i18n("Ficção"), 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f, 700, 1, NULL);
  pcDisco(176.0f, 64.0f, 23.0f, PC_C(NV_C_AJ_MARCA_M3U), 0.9f);
  pcTexto(146.0f, 59.0f, 60.0f, i18n("Drama"), 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f, 700, 1, NULL);
  pcDisco(232.0f, 52.0f, 17.0f, PC_C(NV_C_DOCK_ASSISTINDO), 0.9f);
  pcTexto(202.0f, 47.0f, 60.0f, i18n("Anime"), 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f, 700, 1, NULL);
  pcDisco(276.0f, 66.0f, 14.0f, PC_C(NV_C_GOLD), 0.9f);
  pcTexto(246.0f, 61.0f, 60.0f, i18n("Doc"), 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f, 700, 1, NULL);
  pcTraco("M160 94V112M154 107L160 113L166 107", PC_C(NV_C_GLASS_FG), 1.8f, pcMi(0.2f, 0.8f, t0));
  pcTexto(24.0f, 120.0f, 170.0f, i18n("Para você"), 11.0f, PC_C(NV_C_GLASS_FG), pcMi(0.3f, 1.0f, t0), 700, 0, NULL);
  pcArte(24.0f, 137.0f, 40.0f, 54.0f, 4.0f, 1, pcMi(0.12f, 1.0f, t0), 0);
  pcArte(70.0f, 137.0f, 40.0f, 54.0f, 4.0f, 2, pcMi(0.12f, 1.0f, t0), 0);
  pcArte(116.0f, 137.0f, 40.0f, 54.0f, 4.0f, 3, pcMi(0.12f, 1.0f, t0), 0);
  pcArte(162.0f, 137.0f, 40.0f, 54.0f, 4.0f, 4, pcMi(0.12f, 1.0f, t0), 0);
  pcArte(208.0f, 137.0f, 40.0f, 54.0f, 4.0f, 5, pcMi(0.12f, 1.0f, t0), 0);
  pcArte(254.0f, 137.0f, 40.0f, 54.0f, 4.0f, 1, pcMi(0.12f, 1.0f, t0), 0);
  if (t1) {
    pcIcone("aj_lock", 212.0f, 119.0f, 12.0f, PC_C(NV_C_GLASS_FG), 0.9f);
    pcTexto(228.0f, 120.0f, 70.0f, i18n("só nesta TV"), 9.0f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 0, NULL);
  }
  if (pcFoco(2, AJ_FAROL_APRENDEU, AJ_FAROL_ZERAR)) {
    pcZ(30.0f, 30.0f, 264.0f, 62.0f, 12.0f);
  }
  if (pcFoco(3, AJ_FAROL_RECOMENDAR, AJ_FAROL, AJ_FAROL_AVISOS)) {
    pcZ(22.0f, 118.0f, 278.0f, 74.0f, 6.0f);
  }
  if (pcFoco(1, AJ_FAROL_LLM_SO_ESTA_TV)) {
    pcZ(208.0f, 116.0f, 78.0f, 17.0f, 6.0f);
  }
}
static void pc_sense(void) {
  int t0 = pcV(AJ_SENSE_BYOK_PROVEDOR) == 0.0f;
  int t1 = pcV(AJ_SENSE_BYOK_PROVEDOR) == 1.0f;
  int t2 = pcV(AJ_SENSE_BYOK_PROVEDOR) == 2.0f;
  int t3 = pcV(AJ_SENSE_BYOK_PROVEDOR) == 3.0f;
  int t4 = pcV(AJ_SENSE_BYOK_PROVEDOR) == 4.0f;
  pcRet(60.0f, 18.0f, 200.0f, 34.0f, 17.0f, PC_C(NV_C_AJ_PECA_0C0E14), 1.0f);
  pcDisco(80.0f, 35.0f, 8.0f, PC_C(NV_C_SENSE_VIOLET), 1.0f);
  pcAnel(80.0f, 35.0f, (11.0f + (2.0f * pcSen(pcFase, 0.0f))), PC_C(NV_C_SENSE_CYAN), 1.4f, 0.6f);
  pcTexto(98.0f, 30.0f, 156.0f, i18n("Uma comédia curta para hoje?"), 10.0f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 0, NULL);
  pcTraco("M160 58V76", PC_C(NV_C_GLASS_FG), 1.6f, 0.4f);
  pcTexto(24.0f, 84.0f, 272.0f, i18n("Quem responde"), 9.5f, PC_C(NV_C_GLASS_FG), 0.65f, 500, 1, NULL);
  if (t0) {
    pcDisco(40.0f, 110.0f, 2.8f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  } else {
    pcAnel(40.0f, 110.0f, 2.4f, PC_C(NV_C_GLASS_FG), 1.2f, 0.5f);
  }
  pcTexto(48.0f, 105.0f, 106.0f, i18n("Servidor Nuvio"), 9.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 600.0f : 500.0f), 0, NULL);
  if (t1) {
    pcDisco(152.0f, 110.0f, 2.8f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  } else {
    pcAnel(152.0f, 110.0f, 2.4f, PC_C(NV_C_GLASS_FG), 1.2f, 0.5f);
  }
  pcTexto(160.0f, 105.0f, 66.0f, i18n("Gemini"), 9.0f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.5f), (int)(t1 ? 600.0f : 500.0f), 0, NULL);
  if (t2) {
    pcDisco(230.0f, 110.0f, 2.8f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  } else {
    pcAnel(230.0f, 110.0f, 2.4f, PC_C(NV_C_GLASS_FG), 1.2f, 0.5f);
  }
  pcTexto(238.0f, 105.0f, 66.0f, i18n("OpenAI"), 9.0f, PC_C(NV_C_GLASS_FG), (t2 ? 1.0f : 0.5f), (int)(t2 ? 600.0f : 500.0f), 0, NULL);
  if (t3) {
    pcDisco(40.0f, 132.0f, 2.8f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  } else {
    pcAnel(40.0f, 132.0f, 2.4f, PC_C(NV_C_GLASS_FG), 1.2f, 0.5f);
  }
  pcTexto(48.0f, 127.0f, 66.0f, i18n("Claude"), 9.0f, PC_C(NV_C_GLASS_FG), (t3 ? 1.0f : 0.5f), (int)(t3 ? 600.0f : 500.0f), 0, NULL);
  if (t4) {
    pcDisco(152.0f, 132.0f, 2.8f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  } else {
    pcAnel(152.0f, 132.0f, 2.4f, PC_C(NV_C_GLASS_FG), 1.2f, 0.5f);
  }
  pcTexto(160.0f, 127.0f, 56.0f, i18n("Groq"), 9.0f, PC_C(NV_C_GLASS_FG), (t4 ? 1.0f : 0.5f), (int)(t4 ? 600.0f : 500.0f), 0, NULL);
  pcRet(24.0f, 186.0f, 272.0f, 0.8f, 0.4f, PC_C(NV_C_GLASS_FG), 0.13f);
  pcIcone("aj_key-round", 36.0f, 164.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.8f);
  pcTexto(58.0f, 166.0f, 170.0f, pcJ(2, pcJ(3, "", i18n("Chave"), ": "), pcX(AJ_SENSE_BYOK_CHAVE)), 10.0f, PC_C(NV_C_GLASS_FG), 0.75f, 600, 0, NULL);
  if (pcFoco(1, AJ_SENSE_SEGURAR_ILHA)) {
    pcZ(60.0f, 18.0f, 200.0f, 34.0f, 17.0f);
  }
  if (pcFoco(1, AJ_SENSE_BYOK_PROVEDOR)) {
    pcZ(30.0f, 100.0f, 254.0f, 42.0f, 6.0f);
  }
  if (pcFoco(2, AJ_SENSE_BYOK_CHAVE, AJ_SENSE_BYOK_APAGAR)) {
    pcZ(24.0f, 156.0f, 272.0f, 30.0f, 9.0f);
  }
}
static void pc_app(void) {
  pcRet(24.0f, 26.0f, 58.0f, 58.0f, 15.0f, PC_C(NV_C_AJ_PECA_26272E), 1.0f);
  pcBorda(24.0f, 26.0f, 58.0f, 58.0f, 15.0f, PC_C(NV_C_GLASS_FG), 1.2f, 0.4f);
  pcTexto(24.0f, 47.0f, 58.0f, i18n("Nuvio"), 16.0f, PC_C(NV_C_GLASS_FG), 1.0f, 800, 1, NULL);
  pcTexto(98.0f, 34.0f, 170.0f, i18n("Nuvio"), 18.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcTexto(98.0f, 58.0f, 170.0f, pcJ(2, pcJ(3, "", i18n("Versão"), " "), pcX(AJ_VERSAO_I)), 10.5f, PC_C(NV_C_GLASS_FG), 0.75f, 600, 0, NULL);
  pcTraco("M40 124H280", PC_C(NV_C_GLASS_FG), 2.0f, 0.25f);
  pcDisco(60.0f, 124.0f, 5.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(20.0f, 138.0f, 80.0f, "2.0", 10.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 1, NULL);
  pcDisco(160.0f, 124.0f, 8.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcTexto(120.0f, 138.0f, 80.0f, "2.1", 10.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcDisco(260.0f, 124.0f, 5.0f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcTexto(220.0f, 138.0f, 80.0f, i18n("próxima"), 10.0f, PC_C(NV_C_GLASS_FG), 0.6f, 500, 1, NULL);
  pcIcone("aj_bell", 178.0f, 168.0f, 14.0f, PC_C(NV_C_GLASS_FG), pcMi(0.3f, 1.0f, pcV(AJ_UPDATE_NOTIFICATIONS)));
  pcTexto(198.0f, 170.0f, 96.0f, i18n("Avisa quando sair"), 9.5f, PC_C(NV_C_GLASS_FG), pcMi(0.35f, 1.0f, pcV(AJ_UPDATE_NOTIFICATIONS)), 600, 0, NULL);
  if (pcFoco(1, AJ_VERSAO_I)) {
    pcZ(96.0f, 56.0f, 100.0f, 16.0f, 6.0f);
  }
  if (pcFoco(1, AJ_ATUALIZAR)) {
    pcZ(232.0f, 114.0f, 56.0f, 38.0f, 6.0f);
  }
  if (pcFoco(1, AJ_UPDATE_NOTIFICATIONS)) {
    pcZ(170.0f, 162.0f, 126.0f, 26.0f, 13.0f);
  }
}
static void pc_registro(void) {
  int t0 = pcV(AJ_ENVIO_AUTO) > 0.5f;
  int t1 = pcV(AJ_VAITOCAR) > 0.5f;
  pcRet(24.0f, 20.0f, 130.0f, 150.0f, 6.0f, PC_C(NV_C_GLASS_FG), 0.042f);
  pcTexto(36.0f, 30.0f, 170.0f, i18n("Registro"), 10.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcRet(36.0f, 50.0f, 96.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcRet(36.0f, 58.0f, 82.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcRet(36.0f, 66.0f, 100.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcRet(36.0f, 74.0f, 70.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcRet(36.0f, 82.0f, 90.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcRet(36.0f, 90.0f, 60.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcRet(36.0f, 104.0f, 100.0f, 14.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcTexto(42.0f, 107.0f, 98.0f, i18n("sem senhas nem títulos"), 8.5f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 0, NULL);
  pcRet(36.0f, 128.0f, 88.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcRet(36.0f, 136.0f, 96.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcRet(36.0f, 144.0f, 64.0f, 3.4f, 1.7f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcTraco("M164 92H192", PC_C(NV_C_GLASS_FG), 1.6f, pcMi(0.25f, 1.0f, pcV(AJ_ENVIO_AUTO)));
  pcTraco("M188 88L192 92L188 96", PC_C(NV_C_GLASS_FG), 1.6f, pcMi(0.25f, 1.0f, pcV(AJ_ENVIO_AUTO)));
  pcTexto(156.0f, 102.0f, 48.0f, (t0 ? i18n("sozinho") : i18n("só se você enviar")), 8.5f, PC_C(NV_C_GLASS_FG), 0.7f, 500, 1, NULL);
  pcRet(204.0f, 58.0f, 92.0f, 70.0f, 6.0f, PC_C(NV_C_GLASS_FG), 0.0504f);
  pcIcone("aj_users", 236.0f, 70.0f, 28.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(204.0f, 106.0f, 92.0f, i18n("Equipe"), 10.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcTexto(204.0f, 146.0f, 170.0f, pcJ(2, pcJ(3, "", i18n("Vai tocar"), ": "), (t1 ? i18n("compartilha") : i18n("não compartilha"))), 9.0f, PC_C(NV_C_GLASS_FG), 0.0f, 500, 0, NULL);
  if (pcFoco(1, AJ_VER_REGISTRO)) {
    pcZ(24.0f, 20.0f, 130.0f, 150.0f, 9.0f);
  }
  if (pcFoco(3, AJ_ENVIAR_LOG, AJ_ENVIO_AUTO, AJ_BAIXAR_REGISTRO)) {
    pcZ(160.0f, 82.0f, 38.0f, 40.0f, 6.0f);
  }
  if (pcFoco(3, AJ_VAITOCAR, AJ_LOG_REDE, AJ_DIAGNOSTICS_QR)) {
    pcZ(204.0f, 58.0f, 92.0f, 70.0f, 9.0f);
  }
}
static void pc_pin(void) {
  int t0 = pcV(PC_TRI_INFANTIL) > 0.5f;
  int t1 = pcV(PC_TRI_TRAVA) > 0.5f;
  pcDisco(62.0f, 58.0f, 28.0f, PC_C(NV_C_PROFILE_3), 1.0f);
  pcIcone((t0 ? "aj_baby" : "aj_user"), 46.0f, 42.0f, 32.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(20.0f, 94.0f, 84.0f, pcX(PC_TRI_ALVO), 12.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  if (t0) {
    pcDisco(((62.0f - (pcPw((t0 ? i18n("Infantil") : i18n("Comum"))) / 2.0f)) + 4.0f), 120.0f, 2.8f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  } else {
    pcAnel(((62.0f - (pcPw((t0 ? i18n("Infantil") : i18n("Comum"))) / 2.0f)) + 4.0f), 120.0f, 2.4f, PC_C(NV_C_GLASS_FG), 1.2f, 0.5f);
  }
  pcTexto(((62.0f - (pcPw((t0 ? i18n("Infantil") : i18n("Comum"))) / 2.0f)) + 12.0f), 115.0f, (pcPw((t0 ? i18n("Infantil") : i18n("Comum"))) + 20.0f), (t0 ? i18n("Infantil") : i18n("Comum")), 9.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 600.0f : 500.0f), 0, NULL);
  pcRet(130.0f, 16.0f, 166.0f, 168.0f, 6.0f, PC_C(NV_C_GLASS_FG), 0.0336f);
  pcTexto(130.0f, 28.0f, 166.0f, (t1 ? i18n("PIN para abrir os ajustes") : i18n("Ajustes sem PIN")), 9.5f, PC_C(NV_C_GLASS_FG), 0.85f, 600, 1, NULL);
  pcDisco(183.0f, 54.0f, 5.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcDisco(203.0f, 54.0f, 5.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcDisco(223.0f, 54.0f, 5.0f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcDisco(243.0f, 54.0f, 5.0f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(163.0f, 74.0f, 28.0f, 28.0f, 8.0f, PC_C(NV_C_GLASS_FG), 0.13f);
  pcTexto(163.0f, 82.0f, 28.0f, "1", 11.0f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 1, NULL);
  pcRet(199.0f, 74.0f, 28.0f, 28.0f, 8.0f, PC_C(NV_C_GLASS_FG), 0.13f);
  pcTexto(199.0f, 82.0f, 28.0f, "2", 11.0f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 1, NULL);
  pcRet(235.0f, 74.0f, 28.0f, 28.0f, 8.0f, PC_C(NV_C_GLASS_FG), 0.13f);
  pcTexto(235.0f, 82.0f, 28.0f, "3", 11.0f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 1, NULL);
  pcRet(163.0f, 108.0f, 28.0f, 28.0f, 8.0f, PC_C(NV_C_GLASS_FG), 0.13f);
  pcTexto(163.0f, 116.0f, 28.0f, "4", 11.0f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 1, NULL);
  pcRet(199.0f, 108.0f, 28.0f, 28.0f, 8.0f, PC_C(NV_C_GLASS_FG), 0.13f);
  pcTexto(199.0f, 116.0f, 28.0f, "5", 11.0f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 1, NULL);
  pcRet(235.0f, 108.0f, 28.0f, 28.0f, 8.0f, PC_C(NV_C_GLASS_FG), 0.13f);
  pcTexto(235.0f, 116.0f, 28.0f, "6", 11.0f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 1, NULL);
  pcRet(163.0f, 142.0f, 28.0f, 28.0f, 8.0f, PC_C(NV_C_GLASS_FG), 0.13f);
  pcTexto(163.0f, 150.0f, 28.0f, "7", 11.0f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 1, NULL);
  pcRet(199.0f, 142.0f, 28.0f, 28.0f, 8.0f, PC_C(NV_C_GLASS_FG), 0.13f);
  pcTexto(199.0f, 150.0f, 28.0f, "8", 11.0f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 1, NULL);
  pcRet(235.0f, 142.0f, 28.0f, 28.0f, 8.0f, PC_C(NV_C_GLASS_FG), 0.13f);
  pcTexto(235.0f, 150.0f, 28.0f, "9", 11.0f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 1, NULL);
  if (pcFoco(1, PC_TRI_INFANTIL)) {
    pcZ(32.0f, 28.0f, 60.0f, 102.0f, 14.0f);
  }
  if (pcFoco(1, PC_TRI_ALVO)) {
    pcZ(32.0f, 28.0f, 60.0f, 60.0f, 30.0f);
  }
  if (pcFoco(1, PC_TRI_TRAVA)) {
    pcZ(138.0f, 24.0f, 150.0f, 18.0f, 6.0f);
  }
  if (pcFoco(2, PC_TRI_PIN, PC_TRI_PIN_REM)) {
    pcZ(174.0f, 45.0f, 78.0f, 18.0f, 6.0f);
  }
}
static void pc_limites(void) {
  float t0 = pcV(PC_TRI_TEMPO);
  float t1 = ((const float[]){ 1.0f, 0.125f, 0.25f, 0.375f, 0.5f, 0.75f, 0.999f })[pcI(t0, 7)];
  float t2 = (-1.5708f + (((t1 * 3.1416f) * 2.0f) * 0.999f));
  int t3 = 0.0f <= pcV(PC_TRI_CLASSE);
  int t4 = 1.0f <= pcV(PC_TRI_CLASSE);
  int t5 = 2.0f <= pcV(PC_TRI_CLASSE);
  int t6 = 3.0f <= pcV(PC_TRI_CLASSE);
  int t7 = 4.0f <= pcV(PC_TRI_CLASSE);
  int t8 = 5.0f <= pcV(PC_TRI_CLASSE);
  int t9 = pcV(PC_TRI_BUSCA) > 0.5f;
  int t10 = pcV(PC_TRI_BUSCA) < 0.5f;
  int t11 = pcV(PC_TRI_COMPRAS) > 0.5f;
  pcAnel(78.0f, 74.0f, 44.0f, PC_C(NV_C_GLASS_FG), 9.0f, 0.12f);
  pcTraco(pcD("M78 30A44 44 0 %g 1 %g %g", (double)(t1 > 0.5f ? 1.0f : 0.0f), (double)(roundf(((78.0f + (44.0f * cosf(t2))) * 100.0f)) / 100.0f), (double)(roundf(((74.0f + (44.0f * sinf(t2))) * 100.0f)) / 100.0f)), PC_C(NV_C_AJ_MARCA_XTREAM), 9.0f, 1.0f);
  pcTexto(38.0f, 63.0f, 80.0f, (t0 != 0.0f ? pcSem(pcX(PC_TRI_TEMPO), " min") : "∞"), 26.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcTexto(38.0f, 132.0f, 80.0f, (t0 != 0.0f ? i18n("minutos por dia") : i18n("sem limite")), 9.5f, PC_C(NV_C_GLASS_FG), 0.7f, 500, 1, NULL);
  pcRet(158.0f, 34.0f, 38.0f, 36.0f, 8.0f, PC_C(NV_C_DOCK_ASSISTINDO), (t3 ? 1.0f : 0.16f));
  pcTexto(158.0f, 44.0f, 38.0f, "L", 13.0f, ((t3 && 1) ? PC_C(NV_C_AJ_FOCO_TINTA) : PC_C(NV_C_GLASS_FG)), (t3 ? 1.0f : 0.4f), 800, 1, NULL);
  pcRet(204.0f, 34.0f, 38.0f, 36.0f, 8.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t4 ? 1.0f : 0.16f));
  pcTexto(204.0f, 44.0f, 38.0f, "10", 13.0f, ((t4 && 1) ? PC_C(NV_C_AJ_FOCO_TINTA) : PC_C(NV_C_GLASS_FG)), (t4 ? 1.0f : 0.4f), 800, 1, NULL);
  pcRet(250.0f, 34.0f, 38.0f, 36.0f, 8.0f, PC_C(NV_C_GOLD), (t5 ? 1.0f : 0.16f));
  pcTexto(250.0f, 44.0f, 38.0f, "12", 13.0f, ((t5 && 1) ? PC_C(NV_C_AJ_FOCO_TINTA) : PC_C(NV_C_GLASS_FG)), (t5 ? 1.0f : 0.4f), 800, 1, NULL);
  pcRet(158.0f, 78.0f, 38.0f, 36.0f, 8.0f, PC_C(NV_C_AJ_MARCA_M3U), (t6 ? 1.0f : 0.16f));
  pcTexto(158.0f, 88.0f, 38.0f, "14", 13.0f, ((t6 && 1) ? PC_C(NV_C_AJ_FOCO_TINTA) : PC_C(NV_C_GLASS_FG)), (t6 ? 1.0f : 0.4f), 800, 1, NULL);
  pcRet(204.0f, 78.0f, 38.0f, 36.0f, 8.0f, PC_C(NV_C_PRESSURE_CRIT), (t7 ? 1.0f : 0.16f));
  pcTexto(204.0f, 88.0f, 38.0f, "16", 13.0f, ((t7 && 1) ? PC_C(NV_C_AJ_FOCO_TINTA) : PC_C(NV_C_GLASS_FG)), (t7 ? 1.0f : 0.4f), 800, 1, NULL);
  pcRet(250.0f, 78.0f, 38.0f, 36.0f, 8.0f, PC_C(NV_C_AJ_PECA_26272E), (t8 ? 1.0f : 0.16f));
  pcTexto(250.0f, 88.0f, 38.0f, "18", 13.0f, ((t8 && 0) ? PC_C(NV_C_AJ_FOCO_TINTA) : PC_C(NV_C_GLASS_FG)), (t8 ? 1.0f : 0.4f), 800, 1, NULL);
  pcTexto(158.0f, 18.0f, 170.0f, i18n("Pode ver"), 9.5f, PC_C(NV_C_GLASS_FG), 0.65f, 500, 0, NULL);
  if (t10) {
    pcDisco(28.0f, 174.0f, 2.8f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  } else {
    pcAnel(28.0f, 174.0f, 2.4f, PC_C(NV_C_GLASS_FG), 1.2f, 0.5f);
  }
  pcTexto(36.0f, 169.0f, (pcPw((t9 ? i18n("Busca mostra tudo") : i18n("Busca filtrada"))) + 20.0f), (t9 ? i18n("Busca mostra tudo") : i18n("Busca filtrada")), 9.0f, PC_C(NV_C_GLASS_FG), (t10 ? 1.0f : 0.5f), (int)(t10 ? 600.0f : 500.0f), 0, NULL);
  if (t11) {
    pcDisco(162.0f, 174.0f, 2.8f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  } else {
    pcAnel(162.0f, 174.0f, 2.4f, PC_C(NV_C_GLASS_FG), 1.2f, 0.5f);
  }
  pcTexto(170.0f, 169.0f, (pcPw((t11 ? i18n("Compras com PIN") : i18n("Compras liberadas"))) + 20.0f), (t11 ? i18n("Compras com PIN") : i18n("Compras liberadas")), 9.0f, PC_C(NV_C_GLASS_FG), (t11 ? 1.0f : 0.5f), (int)(t11 ? 600.0f : 500.0f), 0, NULL);
  if (pcFoco(1, PC_TRI_TEMPO)) {
    pcZ(28.0f, 24.0f, 100.0f, 100.0f, 50.0f);
  }
  if (pcFoco(2, PC_TRI_CLASSE, PC_TRI_FILMES)) {
    pcZ(156.0f, 32.0f, 136.0f, 84.0f, 9.0f);
  }
  if (pcFoco(1, PC_TRI_BUSCA)) {
    pcZ(24.0f, 166.0f, pcPw((t9 ? i18n("Busca mostra tudo") : i18n("Busca filtrada"))), 16.0f, 8.0f);
  }
  if (pcFoco(1, PC_TRI_COMPRAS)) {
    pcZ(158.0f, 166.0f, pcPw((t11 ? i18n("Compras com PIN") : i18n("Compras liberadas"))), 16.0f, 8.0f);
  }
}
static void pc_armazenamento(void) {
  pcRet(38.0f, 26.0f, 52.0f, 52.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcIcone("aj_usb", 51.0f, 39.0f, 26.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(30.0f, 86.0f, 68.0f, i18n("Pendrive"), 10.0f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 1, NULL);
  pcRet(134.0f, 26.0f, 52.0f, 52.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcIcone("aj_server", 147.0f, 39.0f, 26.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(126.0f, 86.0f, 68.0f, "NAS", 10.0f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 1, NULL);
  pcRet(230.0f, 26.0f, 52.0f, 52.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcIcone("aj_tv", 243.0f, 39.0f, 26.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(222.0f, 86.0f, 68.0f, i18n("Esta TV"), 10.0f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 1, NULL);
  pcRet(24.0f, 124.0f, 272.0f, 20.0f, 6.0f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcRet(24.0f, 124.0f, 76.0f, 20.0f, 6.0f, PC_C(NV_C_GLASS_FG), 0.95f);
  pcRet(102.0f, 124.0f, 17.0f, 20.0f, 2.0f, PC_C(NV_C_AJ_PECA_8FB8FF), 1.0f);
  pcRet(121.0f, 124.0f, 60.0f, 20.0f, 2.0f, PC_C(NV_C_AJ_PECA_B79CFF), 1.0f);
  pcRet(183.0f, 124.0f, 30.0f, 20.0f, 2.0f, PC_C(NV_C_AJ_PECA_5C6270), 1.0f);
  pcTexto(24.0f, 156.0f, 272.0f, i18n("21 GB livres de 64 GB"), 11.0f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 0, NULL);
  if (pcFoco(5, PC_TRI_USB, AJ_P2P_DESTINO, AJ_P2P_LIMITE, AJ_DIRECT_CACHE_USB, AJ_LIMPAR_CACHE)) {
    pcZ(24.0f, 124.0f, 272.0f, 20.0f, 6.0f);
  }
  if (pcFoco(6, AJ_DVR_SMB_ATIVO, AJ_DVR_SMB_HOST, AJ_DVR_SMB_SHARE, AJ_DVR_SMB_USER, AJ_DVR_SMB_PASS, AJ_DVR_SMB_TESTAR)) {
    pcZ(134.0f, 26.0f, 52.0f, 52.0f, 14.0f);
  }
}
static void pc_armusos(void) {
  pcRet(38.0f, 26.0f, 52.0f, 52.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcIcone("aj_usb", 51.0f, 39.0f, 26.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(30.0f, 86.0f, 68.0f, i18n("Pendrive"), 10.0f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 1, NULL);
  pcRet(134.0f, 26.0f, 52.0f, 52.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcIcone("aj_server", 147.0f, 39.0f, 26.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(126.0f, 86.0f, 68.0f, "NAS", 10.0f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 1, NULL);
  pcRet(230.0f, 26.0f, 52.0f, 52.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcIcone("aj_tv", 243.0f, 39.0f, 26.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(222.0f, 86.0f, 68.0f, i18n("Esta TV"), 10.0f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 1, NULL);
  pcRet(24.0f, 124.0f, 272.0f, 20.0f, 6.0f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcRet(24.0f, 124.0f, 76.0f, 20.0f, 6.0f, PC_C(NV_C_GLASS_FG), 0.95f);
  pcRet(102.0f, 124.0f, 17.0f, 20.0f, 2.0f, PC_C(NV_C_AJ_PECA_8FB8FF), 1.0f);
  pcRet(121.0f, 124.0f, 60.0f, 20.0f, 2.0f, PC_C(NV_C_AJ_PECA_B79CFF), 1.0f);
  pcRet(183.0f, 124.0f, 30.0f, 20.0f, 2.0f, PC_C(NV_C_AJ_PECA_5C6270), 1.0f);
  pcTexto(24.0f, 156.0f, 272.0f, i18n("21 GB livres de 64 GB"), 11.0f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 0, NULL);
  if (pcFoco(5, PC_TRI_USB, AJ_P2P_DESTINO, AJ_P2P_LIMITE, AJ_DIRECT_CACHE_USB, AJ_LIMPAR_CACHE)) {
    pcZ(24.0f, 124.0f, 272.0f, 20.0f, 6.0f);
  }
  if (pcFoco(6, AJ_DVR_SMB_ATIVO, AJ_DVR_SMB_HOST, AJ_DVR_SMB_SHARE, AJ_DVR_SMB_USER, AJ_DVR_SMB_PASS, AJ_DVR_SMB_TESTAR)) {
    pcZ(134.0f, 26.0f, 52.0f, 52.0f, 14.0f);
  }
}
static void pc_armliberar(void) {
  pcRet(38.0f, 26.0f, 52.0f, 52.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcIcone("aj_usb", 51.0f, 39.0f, 26.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(30.0f, 86.0f, 68.0f, i18n("Pendrive"), 10.0f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 1, NULL);
  pcRet(134.0f, 26.0f, 52.0f, 52.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcIcone("aj_server", 147.0f, 39.0f, 26.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(126.0f, 86.0f, 68.0f, "NAS", 10.0f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 1, NULL);
  pcRet(230.0f, 26.0f, 52.0f, 52.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcIcone("aj_tv", 243.0f, 39.0f, 26.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(222.0f, 86.0f, 68.0f, i18n("Esta TV"), 10.0f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 1, NULL);
  pcRet(24.0f, 124.0f, 272.0f, 20.0f, 6.0f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcRet(24.0f, 124.0f, 76.0f, 20.0f, 6.0f, PC_C(NV_C_GLASS_FG), 0.95f);
  pcRet(102.0f, 124.0f, 17.0f, 20.0f, 2.0f, PC_C(NV_C_AJ_PECA_8FB8FF), 1.0f);
  pcRet(121.0f, 124.0f, 60.0f, 20.0f, 2.0f, PC_C(NV_C_AJ_PECA_B79CFF), 1.0f);
  pcRet(183.0f, 124.0f, 30.0f, 20.0f, 2.0f, PC_C(NV_C_AJ_PECA_5C6270), 1.0f);
  pcTexto(24.0f, 156.0f, 272.0f, i18n("21 GB livres de 64 GB"), 11.0f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 0, NULL);
  if (pcFoco(5, PC_TRI_USB, AJ_P2P_DESTINO, AJ_P2P_LIMITE, AJ_DIRECT_CACHE_USB, AJ_LIMPAR_CACHE)) {
    pcZ(24.0f, 124.0f, 272.0f, 20.0f, 6.0f);
  }
  if (pcFoco(6, AJ_DVR_SMB_ATIVO, AJ_DVR_SMB_HOST, AJ_DVR_SMB_SHARE, AJ_DVR_SMB_USER, AJ_DVR_SMB_PASS, AJ_DVR_SMB_TESTAR)) {
    pcZ(134.0f, 26.0f, 52.0f, 52.0f, 14.0f);
  }
}
static void pc_equipamentos(void) {
  pcRet(34.0f, 30.0f, 52.0f, 52.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcIcone("aj_file-audio", 47.0f, 43.0f, 26.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(26.0f, 90.0f, 68.0f, i18n("Faixa"), 10.0f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 1, NULL);
  pcRet(134.0f, 30.0f, 52.0f, 52.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcIcone("aj_tv", 147.0f, 43.0f, 26.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(126.0f, 90.0f, 68.0f, i18n("TV"), 10.0f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 1, NULL);
  pcRet(234.0f, 30.0f, 52.0f, 52.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcIcone("aj_speaker", 247.0f, 43.0f, 26.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(226.0f, 90.0f, 68.0f, i18n("Saída"), 10.0f, PC_C(NV_C_GLASS_FG), 0.9f, 600, 1, NULL);
  pcTraco("M92 56H126", PC_C(NV_C_DOCK_ASSISTINDO), 2.2f, 0.9f);
  pcTraco("M192 56H226", PC_C(NV_C_DOCK_ASSISTINDO), 2.2f, 0.9f);
  pcDisco(40.0f, 136.0f, 2.8f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  pcTexto(48.0f, 131.0f, 81.0f, i18n("HDMI eARC"), 9.0f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 0, NULL);
  pcAnel(132.0f, 136.0f, 2.4f, PC_C(NV_C_GLASS_FG), 1.2f, 0.5f);
  pcTexto(140.0f, 131.0f, 66.0f, i18n("4K HDR"), 9.0f, PC_C(NV_C_GLASS_FG), 0.5f, 500, 0, NULL);
  pcAnel(212.0f, 136.0f, 2.4f, PC_C(NV_C_GLASS_FG), 1.2f, 0.5f);
  pcTexto(220.0f, 131.0f, 51.0f, "5.1", 9.0f, PC_C(NV_C_GLASS_FG), 0.5f, 500, 0, NULL);
  pcTexto(24.0f, 158.0f, 272.0f, i18n("Saída, formatos, tela e teste de canais"), 9.5f, PC_C(NV_C_GLASS_FG), 0.72f, 600, 1, NULL);
  if (pcFoco(1, AJ_EQUIPAMENTOS)) {
    pcZ(24.0f, 26.0f, 272.0f, 148.0f, 14.0f);
  }
}
static void pc_c_FONTE_PRAZO(void) {
  int t0 = ((const float[]){ 0.05f, 0.2f, 0.4f, 0.6f, 0.8f, 0.95f, 1.0f })[pcI(pcV(AJ_FONTE_PRAZO), 7)] > 0.125f;
  int t1 = ((const float[]){ 0.05f, 0.2f, 0.4f, 0.6f, 0.8f, 0.95f, 1.0f })[pcI(pcV(AJ_FONTE_PRAZO), 7)] > 0.375f;
  int t2 = ((const float[]){ 0.05f, 0.2f, 0.4f, 0.6f, 0.8f, 0.95f, 1.0f })[pcI(pcV(AJ_FONTE_PRAZO), 7)] > 0.625f;
  int t3 = ((const float[]){ 0.05f, 0.2f, 0.4f, 0.6f, 0.8f, 0.95f, 1.0f })[pcI(pcV(AJ_FONTE_PRAZO), 7)] > 0.875f;
  float t4 = (((const float[]){ 0.0f, 0.12f, 0.2f, 0.32f, 0.5f, 0.75f, 0.999f })[pcI(pcV(AJ_FONTE_PRAZO), 7)] * 6.2832f);
  float t5 = (84.0f + (42.0f * sinf(t4)));
  float t6 = (86.0f - (42.0f * cosf(t4)));
  int t7 = ((const float[]){ 0.0f, 0.12f, 0.2f, 0.32f, 0.5f, 0.75f, 0.999f })[pcI(pcV(AJ_FONTE_PRAZO), 7)] > 0.5f;
  pcDisco(84.0f, 86.0f, 50.0f, PC_C(NV_C_GLASS_FG), 0.05f);
  pcAnel(84.0f, 86.0f, 50.0f, PC_C(NV_C_GLASS_FG), 2.4f, 0.3f);
  pcDisco(84.0f, 43.0f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(105.5f, 48.7609f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(121.2391f, 64.5001f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(127.0f, 86.0002f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(121.239f, 107.5002f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(105.4998f, 123.2392f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(83.9997f, 129.0f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(62.4997f, 123.2389f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(46.7607f, 107.4996f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(41.0f, 85.9995f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(46.7612f, 64.4995f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(62.5005f, 48.7606f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcArea(pcD("M84 86L84 44A42 42 0 %g 1 %g %gZ", (double)(t7 ? 1.0f : 0.0f), (double)t5, (double)t6), PC_C(NV_C_AJ_MARCA_XTREAM), 0.38f);
  pcTraco("M84 86L84 49", PC_C(NV_C_GLASS_FG), 2.4f, 0.45f);
  pcTraco(pcD("M84 86L%g %g", (double)t5, (double)t6), PC_C(NV_C_GLASS_FG), 2.8f, 1.0f);
  pcDisco(84.0f, 86.0f, 4.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(79.0f, 27.0f, 10.0f, 6.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcTexto(14.0f, 147.0f, 140.0f, pcX(AJ_FONTE_PRAZO), 17.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcRet(166.0f, 36.0f, 136.0f, 24.0f, 7.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.14f : 0.05f));
  pcTexto(178.0f, 42.5f, 90.0f, i18n("AIOStreams"), 10.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.45f), 600, 0, NULL);
  if (t0) {
    pcDisco(288.0f, 48.0f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
    pcTraco("M285 48L287 50.6L291.4 45.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  } else {
    pcAnel(288.0f, 48.0f, 6.0f, PC_C(NV_C_GLASS_FG), 1.5f, 0.35f);
  }
  pcRet(166.0f, 66.0f, 136.0f, 24.0f, 7.0f, PC_C(NV_C_GLASS_FG), (t1 ? 0.14f : 0.05f));
  pcTexto(178.0f, 72.5f, 90.0f, i18n("Cinemeta"), 10.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.45f), 600, 0, NULL);
  if (t1) {
    pcDisco(288.0f, 78.0f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
    pcTraco("M285 78L287 80.6L291.4 75.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  } else {
    pcAnel(288.0f, 78.0f, 6.0f, PC_C(NV_C_GLASS_FG), 1.5f, 0.35f);
  }
  pcRet(166.0f, 96.0f, 136.0f, 24.0f, 7.0f, PC_C(NV_C_GLASS_FG), (t2 ? 0.14f : 0.05f));
  pcTexto(178.0f, 102.5f, 90.0f, "AIOMetadata", 10.5f, PC_C(NV_C_GLASS_FG), (t2 ? 1.0f : 0.45f), 600, 0, NULL);
  if (t2) {
    pcDisco(288.0f, 108.0f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
    pcTraco("M285 108L287 110.6L291.4 105.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  } else {
    pcAnel(288.0f, 108.0f, 6.0f, PC_C(NV_C_GLASS_FG), 1.5f, 0.35f);
  }
  pcRet(166.0f, 126.0f, 136.0f, 24.0f, 7.0f, PC_C(NV_C_GLASS_FG), (t3 ? 0.14f : 0.05f));
  pcTexto(178.0f, 132.5f, 90.0f, i18n("Nuvio"), 10.5f, PC_C(NV_C_GLASS_FG), (t3 ? 1.0f : 0.45f), 600, 0, NULL);
  if (t3) {
    pcDisco(288.0f, 138.0f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
    pcTraco("M285 138L287 140.6L291.4 135.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  } else {
    pcAnel(288.0f, 138.0f, 6.0f, PC_C(NV_C_GLASS_FG), 1.5f, 0.35f);
  }
}
static void pc_c_LINK_PRAZO(void) {
  float t0 = (((const float[]){ 0.04f, 0.08f, 0.12f, 0.25f, 0.5f, 0.999f, 0.999f, 0.999f, 0.999f })[pcI(pcV(AJ_LINK_PRAZO), 9)] * 6.2832f);
  float t1 = (84.0f + (42.0f * sinf(t0)));
  float t2 = (86.0f - (42.0f * cosf(t0)));
  int t3 = ((const float[]){ 0.04f, 0.08f, 0.12f, 0.25f, 0.5f, 0.999f, 0.999f, 0.999f, 0.999f })[pcI(pcV(AJ_LINK_PRAZO), 9)] > 0.5f;
  pcDisco(84.0f, 86.0f, 50.0f, PC_C(NV_C_GLASS_FG), 0.05f);
  pcAnel(84.0f, 86.0f, 50.0f, PC_C(NV_C_GLASS_FG), 2.4f, 0.3f);
  pcDisco(84.0f, 43.0f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(105.5f, 48.7609f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(121.2391f, 64.5001f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(127.0f, 86.0002f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(121.239f, 107.5002f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(105.4998f, 123.2392f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(83.9997f, 129.0f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(62.4997f, 123.2389f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(46.7607f, 107.4996f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(41.0f, 85.9995f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(46.7612f, 64.4995f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(62.5005f, 48.7606f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcArea(pcD("M84 86L84 44A42 42 0 %g 1 %g %gZ", (double)(t3 ? 1.0f : 0.0f), (double)t1, (double)t2), PC_C(NV_C_AJ_MARCA_XTREAM), 0.38f);
  pcTraco("M84 86L84 49", PC_C(NV_C_GLASS_FG), 2.4f, 0.45f);
  pcTraco(pcD("M84 86L%g %g", (double)t1, (double)t2), PC_C(NV_C_GLASS_FG), 2.8f, 1.0f);
  pcDisco(84.0f, 86.0f, 4.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(79.0f, 27.0f, 10.0f, 6.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcTexto(14.0f, 147.0f, 140.0f, pcX(AJ_LINK_PRAZO), 17.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcArte(166.0f, 40.0f, 136.0f, 76.0f, 8.0f, 2, 1.0f, 0);
  pcIcone("aj_link", 224.0f, 122.0f, 20.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  pcTexto(166.0f, 147.0f, 136.0f, i18n("Mesmo link"), 11.5f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 1, NULL);
}
static void pc_c_MANTER_PRAZO(void) {
  float t0 = (((const float[]){ 0.04f, 0.1f, 0.18f, 0.5f, 0.999f })[pcI(pcV(AJ_MANTER_PRAZO), 5)] * 6.2832f);
  float t1 = (84.0f + (42.0f * sinf(t0)));
  float t2 = (86.0f - (42.0f * cosf(t0)));
  int t3 = ((const float[]){ 0.04f, 0.1f, 0.18f, 0.5f, 0.999f })[pcI(pcV(AJ_MANTER_PRAZO), 5)] > 0.5f;
  pcDisco(84.0f, 86.0f, 50.0f, PC_C(NV_C_GLASS_FG), 0.05f);
  pcAnel(84.0f, 86.0f, 50.0f, PC_C(NV_C_GLASS_FG), 2.4f, 0.3f);
  pcDisco(84.0f, 43.0f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(105.5f, 48.7609f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(121.2391f, 64.5001f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(127.0f, 86.0002f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(121.239f, 107.5002f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(105.4998f, 123.2392f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(83.9997f, 129.0f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(62.4997f, 123.2389f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(46.7607f, 107.4996f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(41.0f, 85.9995f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(46.7612f, 64.4995f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(62.5005f, 48.7606f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcArea(pcD("M84 86L84 44A42 42 0 %g 1 %g %gZ", (double)(t3 ? 1.0f : 0.0f), (double)t1, (double)t2), PC_C(NV_C_AJ_MARCA_XTREAM), 0.38f);
  pcTraco("M84 86L84 49", PC_C(NV_C_GLASS_FG), 2.4f, 0.45f);
  pcTraco(pcD("M84 86L%g %g", (double)t1, (double)t2), PC_C(NV_C_GLASS_FG), 2.8f, 1.0f);
  pcDisco(84.0f, 86.0f, 4.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(79.0f, 27.0f, 10.0f, 6.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcTexto(14.0f, 147.0f, 140.0f, pcX(AJ_MANTER_PRAZO), 17.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcArte(166.0f, 40.0f, 136.0f, 76.0f, 8.0f, 0, 1.0f, 0);
  pcDisco(234.0f, 78.0f, 17.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.55f);
  pcArea("M229 69L243 78L229 87Z", PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(166.0f, 147.0f, 136.0f, i18n("Vídeo pronto"), 11.5f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 1, NULL);
}
static void pc_c_P2P_PRAZO_META(void) {
  float t0 = (((const float[]){ 0.25f, 0.5f, 0.75f, 0.999f })[pcI(pcV(AJ_P2P_PRAZO_META), 4)] * 6.2832f);
  float t1 = (84.0f + (42.0f * sinf(t0)));
  float t2 = (86.0f - (42.0f * cosf(t0)));
  int t3 = ((const float[]){ 0.25f, 0.5f, 0.75f, 0.999f })[pcI(pcV(AJ_P2P_PRAZO_META), 4)] > 0.5f;
  pcDisco(84.0f, 86.0f, 50.0f, PC_C(NV_C_GLASS_FG), 0.05f);
  pcAnel(84.0f, 86.0f, 50.0f, PC_C(NV_C_GLASS_FG), 2.4f, 0.3f);
  pcDisco(84.0f, 43.0f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(105.5f, 48.7609f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(121.2391f, 64.5001f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(127.0f, 86.0002f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(121.239f, 107.5002f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(105.4998f, 123.2392f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(83.9997f, 129.0f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(62.4997f, 123.2389f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(46.7607f, 107.4996f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(41.0f, 85.9995f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(46.7612f, 64.4995f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(62.5005f, 48.7606f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcArea(pcD("M84 86L84 44A42 42 0 %g 1 %g %gZ", (double)(t3 ? 1.0f : 0.0f), (double)t1, (double)t2), PC_C(NV_C_AJ_MARCA_XTREAM), 0.38f);
  pcTraco("M84 86L84 49", PC_C(NV_C_GLASS_FG), 2.4f, 0.45f);
  pcTraco(pcD("M84 86L%g %g", (double)t1, (double)t2), PC_C(NV_C_GLASS_FG), 2.8f, 1.0f);
  pcDisco(84.0f, 86.0f, 4.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(79.0f, 27.0f, 10.0f, 6.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcTexto(14.0f, 147.0f, 140.0f, pcX(AJ_P2P_PRAZO_META), 17.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcDisco(234.0f, 80.0f, 14.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcTraco("M234 80L190 48", PC_C(NV_C_GLASS_FG), 1.5f, 0.35f);
  pcDisco(190.0f, 48.0f, 8.0f, PC_C(NV_C_GLASS_FG), 0.75f);
  pcTraco("M234 80L280 52", PC_C(NV_C_GLASS_FG), 1.5f, 0.35f);
  pcDisco(280.0f, 52.0f, 8.0f, PC_C(NV_C_GLASS_FG), 0.75f);
  pcTraco("M234 80L186 112", PC_C(NV_C_GLASS_FG), 1.5f, 0.35f);
  pcDisco(186.0f, 112.0f, 8.0f, PC_C(NV_C_GLASS_FG), 0.75f);
  pcTraco("M234 80L284 110", PC_C(NV_C_GLASS_FG), 1.5f, 0.35f);
  pcDisco(284.0f, 110.0f, 8.0f, PC_C(NV_C_GLASS_FG), 0.75f);
  pcTexto(166.0f, 147.0f, 136.0f, "P2P", 11.5f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 1, NULL);
}
static void pc_c_LIVETV_ESPERA(void) {
  float t0 = (((const float[]){ 0.3f, 0.42f, 0.75f })[pcI(pcV(AJ_LIVETV_ESPERA), 3)] * 6.2832f);
  float t1 = (84.0f + (42.0f * sinf(t0)));
  float t2 = (86.0f - (42.0f * cosf(t0)));
  int t3 = ((const float[]){ 0.3f, 0.42f, 0.75f })[pcI(pcV(AJ_LIVETV_ESPERA), 3)] > 0.5f;
  pcDisco(84.0f, 86.0f, 50.0f, PC_C(NV_C_GLASS_FG), 0.05f);
  pcAnel(84.0f, 86.0f, 50.0f, PC_C(NV_C_GLASS_FG), 2.4f, 0.3f);
  pcDisco(84.0f, 43.0f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(105.5f, 48.7609f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(121.2391f, 64.5001f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(127.0f, 86.0002f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(121.239f, 107.5002f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(105.4998f, 123.2392f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(83.9997f, 129.0f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(62.4997f, 123.2389f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(46.7607f, 107.4996f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(41.0f, 85.9995f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(46.7612f, 64.4995f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(62.5005f, 48.7606f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcArea(pcD("M84 86L84 44A42 42 0 %g 1 %g %gZ", (double)(t3 ? 1.0f : 0.0f), (double)t1, (double)t2), PC_C(NV_C_AJ_MARCA_XTREAM), 0.38f);
  pcTraco("M84 86L84 49", PC_C(NV_C_GLASS_FG), 2.4f, 0.45f);
  pcTraco(pcD("M84 86L%g %g", (double)t1, (double)t2), PC_C(NV_C_GLASS_FG), 2.8f, 1.0f);
  pcDisco(84.0f, 86.0f, 4.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(79.0f, 27.0f, 10.0f, 6.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcTexto(14.0f, 147.0f, 140.0f, pcX(AJ_LIVETV_ESPERA), 17.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcRet(166.0f, 42.0f, 136.0f, 78.0f, 8.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcAnel(234.0f, 81.0f, 15.0f, PC_C(NV_C_GLASS_FG), 3.0f, 0.25f);
  pcTraco("M234 66A15 15 0 0 1 249 81", PC_C(NV_C_GLASS_FG), 3.0f, 1.0f);
  pcTexto(166.0f, 147.0f, 136.0f, i18n("Abrindo o canal"), 11.5f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 1, NULL);
}
static void pc_c_PROXIMO_CONTAGEM(void) {
  float t0 = (fminf(0.999f, fmaxf(0.03f, ((pcV(AJ_PROXIMO_CONTAGEM) * 0.95f) + 0.03f))) * 6.2832f);
  float t1 = (84.0f + (42.0f * sinf(t0)));
  float t2 = (86.0f - (42.0f * cosf(t0)));
  int t3 = fminf(0.999f, fmaxf(0.03f, ((pcV(AJ_PROXIMO_CONTAGEM) * 0.95f) + 0.03f))) > 0.5f;
  pcDisco(84.0f, 86.0f, 50.0f, PC_C(NV_C_GLASS_FG), 0.05f);
  pcAnel(84.0f, 86.0f, 50.0f, PC_C(NV_C_GLASS_FG), 2.4f, 0.3f);
  pcDisco(84.0f, 43.0f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(105.5f, 48.7609f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(121.2391f, 64.5001f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(127.0f, 86.0002f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(121.239f, 107.5002f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(105.4998f, 123.2392f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(83.9997f, 129.0f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(62.4997f, 123.2389f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(46.7607f, 107.4996f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(41.0f, 85.9995f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(46.7612f, 64.4995f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(62.5005f, 48.7606f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcArea(pcD("M84 86L84 44A42 42 0 %g 1 %g %gZ", (double)(t3 ? 1.0f : 0.0f), (double)t1, (double)t2), PC_C(NV_C_ACCENT), 0.38f);
  pcTraco("M84 86L84 49", PC_C(NV_C_GLASS_FG), 2.4f, 0.45f);
  pcTraco(pcD("M84 86L%g %g", (double)t1, (double)t2), PC_C(NV_C_GLASS_FG), 2.8f, 1.0f);
  pcDisco(84.0f, 86.0f, 4.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(79.0f, 27.0f, 10.0f, 6.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcTexto(14.0f, 147.0f, 140.0f, pcX(AJ_PROXIMO_CONTAGEM), 17.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcArte(166.0f, 40.0f, 136.0f, 76.0f, 8.0f, 8, 1.0f, 0);
  pcRet(172.0f, 96.0f, 124.0f, 15.0f, 5.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.6f);
  pcTexto(178.0f, 98.5f, 112.0f, i18n("Próximo episódio"), 9.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcTexto(166.0f, 147.0f, 136.0f, i18n("Episódio 2"), 11.5f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 1, NULL);
}
static void pc_c_HERO_TRAILER_ESPERA(void) {
  float t0 = (fminf(0.999f, fmaxf(0.03f, ((pcV(AJ_HERO_TRAILER_ESPERA) * 0.95f) + 0.03f))) * 6.2832f);
  float t1 = (84.0f + (42.0f * sinf(t0)));
  float t2 = (86.0f - (42.0f * cosf(t0)));
  int t3 = fminf(0.999f, fmaxf(0.03f, ((pcV(AJ_HERO_TRAILER_ESPERA) * 0.95f) + 0.03f))) > 0.5f;
  pcDisco(84.0f, 86.0f, 50.0f, PC_C(NV_C_GLASS_FG), 0.05f);
  pcAnel(84.0f, 86.0f, 50.0f, PC_C(NV_C_GLASS_FG), 2.4f, 0.3f);
  pcDisco(84.0f, 43.0f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(105.5f, 48.7609f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(121.2391f, 64.5001f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(127.0f, 86.0002f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(121.239f, 107.5002f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(105.4998f, 123.2392f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(83.9997f, 129.0f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(62.4997f, 123.2389f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(46.7607f, 107.4996f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(41.0f, 85.9995f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(46.7612f, 64.4995f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(62.5005f, 48.7606f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcArea(pcD("M84 86L84 44A42 42 0 %g 1 %g %gZ", (double)(t3 ? 1.0f : 0.0f), (double)t1, (double)t2), PC_C(NV_C_AJ_MARCA_XTREAM), 0.38f);
  pcTraco("M84 86L84 49", PC_C(NV_C_GLASS_FG), 2.4f, 0.45f);
  pcTraco(pcD("M84 86L%g %g", (double)t1, (double)t2), PC_C(NV_C_GLASS_FG), 2.8f, 1.0f);
  pcDisco(84.0f, 86.0f, 4.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(79.0f, 27.0f, 10.0f, 6.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcTexto(14.0f, 147.0f, 140.0f, pcX(AJ_HERO_TRAILER_ESPERA), 17.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcArte(166.0f, 40.0f, 136.0f, 76.0f, 8.0f, 2, 1.0f, 0);
  pcDisco(234.0f, 78.0f, 17.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.55f);
  pcArea("M229 69L243 78L229 87Z", PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(166.0f, 147.0f, 136.0f, i18n("Trailer"), 11.5f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 1, NULL);
}
static void pc_c_EXPANDIR_ATRASO(void) {
  float t0 = (fminf(0.999f, fmaxf(0.03f, ((pcV(AJ_EXPANDIR_ATRASO) * 0.95f) + 0.03f))) * 6.2832f);
  float t1 = (84.0f + (42.0f * sinf(t0)));
  float t2 = (86.0f - (42.0f * cosf(t0)));
  int t3 = fminf(0.999f, fmaxf(0.03f, ((pcV(AJ_EXPANDIR_ATRASO) * 0.95f) + 0.03f))) > 0.5f;
  pcDisco(84.0f, 86.0f, 50.0f, PC_C(NV_C_GLASS_FG), 0.05f);
  pcAnel(84.0f, 86.0f, 50.0f, PC_C(NV_C_GLASS_FG), 2.4f, 0.3f);
  pcDisco(84.0f, 43.0f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(105.5f, 48.7609f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(121.2391f, 64.5001f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(127.0f, 86.0002f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(121.239f, 107.5002f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(105.4998f, 123.2392f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(83.9997f, 129.0f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(62.4997f, 123.2389f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(46.7607f, 107.4996f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(41.0f, 85.9995f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(46.7612f, 64.4995f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(62.5005f, 48.7606f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcArea(pcD("M84 86L84 44A42 42 0 %g 1 %g %gZ", (double)(t3 ? 1.0f : 0.0f), (double)t1, (double)t2), PC_C(NV_C_AJ_MARCA_XTREAM), 0.38f);
  pcTraco("M84 86L84 49", PC_C(NV_C_GLASS_FG), 2.4f, 0.45f);
  pcTraco(pcD("M84 86L%g %g", (double)t1, (double)t2), PC_C(NV_C_GLASS_FG), 2.8f, 1.0f);
  pcDisco(84.0f, 86.0f, 4.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(79.0f, 27.0f, 10.0f, 6.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcTexto(14.0f, 147.0f, 140.0f, pcX(AJ_EXPANDIR_ATRASO), 17.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcArte(166.0f, 46.0f, 42.0f, 63.0f, 6.0f, 1, 1.0f, 0);
  pcTraco("M214 78H226", PC_C(NV_C_GLASS_FG), 1.6f, 0.8f);
  pcTraco("M222 74L226 78L222 82", PC_C(NV_C_GLASS_FG), 1.6f, 0.8f);
  pcArte(232.0f, 50.0f, 72.0f, 56.0f, 6.0f, 0, 1.0f, 0);
}
static void pc_c_ESMAECER(void) {
  float t0 = pcV(AJ_ESMAECER);
  float t1 = (((const float[]){ 0.0f, 0.08f, 0.16f, 0.3f, 0.6f, 0.999f })[pcI(pcV(AJ_ESMAECER), 6)] * 6.2832f);
  float t2 = (84.0f + (42.0f * sinf(t1)));
  float t3 = (86.0f - (42.0f * cosf(t1)));
  int t4 = ((const float[]){ 0.0f, 0.08f, 0.16f, 0.3f, 0.6f, 0.999f })[pcI(pcV(AJ_ESMAECER), 6)] > 0.5f;
  pcDisco(84.0f, 86.0f, 50.0f, PC_C(NV_C_GLASS_FG), 0.05f);
  pcAnel(84.0f, 86.0f, 50.0f, PC_C(NV_C_GLASS_FG), 2.4f, 0.3f);
  pcDisco(84.0f, 43.0f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(105.5f, 48.7609f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(121.2391f, 64.5001f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(127.0f, 86.0002f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(121.239f, 107.5002f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(105.4998f, 123.2392f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(83.9997f, 129.0f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(62.4997f, 123.2389f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(46.7607f, 107.4996f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(41.0f, 85.9995f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(46.7612f, 64.4995f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(62.5005f, 48.7606f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcArea(pcD("M84 86L84 44A42 42 0 %g 1 %g %gZ", (double)(t4 ? 1.0f : 0.0f), (double)t2, (double)t3), PC_C(NV_C_AJ_MARCA_XTREAM), 0.38f);
  pcTraco("M84 86L84 49", PC_C(NV_C_GLASS_FG), 2.4f, 0.45f);
  pcTraco(pcD("M84 86L%g %g", (double)t2, (double)t3), PC_C(NV_C_GLASS_FG), 2.8f, 1.0f);
  pcDisco(84.0f, 86.0f, 4.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(79.0f, 27.0f, 10.0f, 6.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcTexto(14.0f, 147.0f, 140.0f, pcX(AJ_ESMAECER), 17.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcRet(163.0f, 39.0f, 142.0f, 82.0f, 8.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcArte(166.0f, 42.0f, 136.0f, 76.0f, 6.0f, 2, (t0 != 0.0f ? 0.28f : 1.0f), 0);
  if (t0 != 0.0f) {
    pcIcone("aj_moon", 222.0f, 68.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  pcTexto(166.0f, 147.0f, 136.0f, (t0 != 0.0f ? i18n("Tela de descanso") : i18n("Sempre acesa")), 11.5f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 1, NULL);
}
static void pc_c_RELOGIO_12H(void) {
  int t0 = pcV(AJ_RELOGIO_12H) > 0.5f;
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (!(t0) ? 0.2f : 0.035f));
  pcDisco(86.0f, 60.0f, 28.0f, PC_C(NV_C_GLASS_FG), 0.05f);
  pcAnel(86.0f, 60.0f, 28.0f, PC_C(NV_C_GLASS_FG), 2.4f, 0.3f);
  pcDisco(86.0f, 39.0f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(96.5f, 41.8135f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(104.1866f, 49.5f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(107.0f, 60.0001f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(104.1865f, 70.5001f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(96.4999f, 78.1866f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(85.9998f, 81.0f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(75.4998f, 78.1864f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(67.8134f, 70.4998f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(65.0f, 59.9998f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(67.8136f, 49.4998f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(75.5002f, 41.8133f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcArea("M86 60L86 40A20 20 0 0 1 104.5954961830869 67.36257575205856Z", PC_C(NV_C_AJ_MARCA_XTREAM), 0.38f);
  pcTraco("M86 60L86 45", PC_C(NV_C_GLASS_FG), 2.4f, 0.45f);
  pcTraco("M86 60L104.5954961830869 67.36257575205856", PC_C(NV_C_GLASS_FG), 2.8f, 1.0f);
  pcDisco(86.0f, 60.0f, 4.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(81.0f, 23.0f, 10.0f, 6.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcTexto(20.0f, 100.0f, 132.0f, "21:20", 19.0f, PC_C(NV_C_GLASS_FG), (!(t0) ? 1.0f : 0.4f), 700, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("24 horas"), 11.5f, PC_C(NV_C_GLASS_FG), (!(t0) ? 1.0f : 0.5f), (int)(!(t0) ? 700.0f : 500.0f), 1, NULL);
  if (!(t0)) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcDisco(234.0f, 60.0f, 28.0f, PC_C(NV_C_GLASS_FG), 0.05f);
  pcAnel(234.0f, 60.0f, 28.0f, PC_C(NV_C_GLASS_FG), 2.4f, 0.3f);
  pcDisco(234.0f, 39.0f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(244.5f, 41.8135f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(252.1866f, 49.5f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(255.0f, 60.0001f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(252.1865f, 70.5001f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(244.4999f, 78.1866f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(233.9998f, 81.0f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(223.4998f, 78.1864f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(215.8134f, 70.4998f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(213.0f, 59.9998f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(215.8136f, 49.4998f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(223.5002f, 41.8133f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcArea("M234 60L234 40A20 20 0 0 1 252.59549618308688 67.36257575205856Z", PC_C(NV_C_AJ_MARCA_XTREAM), 0.38f);
  pcTraco("M234 60L234 45", PC_C(NV_C_GLASS_FG), 2.4f, 0.45f);
  pcTraco("M234 60L252.59549618308688 67.36257575205856", PC_C(NV_C_GLASS_FG), 2.8f, 1.0f);
  pcDisco(234.0f, 60.0f, 4.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(229.0f, 23.0f, 10.0f, 6.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcTexto(168.0f, 100.0f, 132.0f, "9:20 PM", 19.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 700, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("12 horas"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_AUDIO_OFFSET(void) {
  float t0 = ((pcV(AJ_AUDIO_OFFSET) - 0.5f) * 70.0f);
  pcTexto(24.0f, 34.0f, 170.0f, i18n("Imagem"), 11.0f, PC_C(NV_C_GLASS_FG), 0.7f, 600, 0, NULL);
  pcTexto(24.0f, 136.0f, 170.0f, i18n("Som"), 11.0f, PC_C(NV_C_GLASS_FG), 0.7f, 600, 0, NULL);
  pcRet(24.0f, 54.0f, 272.0f, 24.0f, 7.0f, PC_C(NV_C_GLASS_FG), 0.07f);
  pcRet(24.0f, 106.0f, 272.0f, 24.0f, 7.0f, PC_C(NV_C_GLASS_FG), 0.07f);
  pcRet(60.0f, 58.0f, 44.0f, 16.0f, 5.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet((60.0f + t0), 110.0f, 44.0f, 16.0f, 5.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcTraco(pcD("M60 78L%g 106", (double)(60.0f + t0)), PC_C(NV_C_GLASS_FG), 1.4f, 0.35f);
  pcRet(130.0f, 58.0f, 56.0f, 16.0f, 5.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet((130.0f + t0), 110.0f, 56.0f, 16.0f, 5.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcTraco(pcD("M130 78L%g 106", (double)(130.0f + t0)), PC_C(NV_C_GLASS_FG), 1.4f, 0.35f);
  pcRet(214.0f, 58.0f, 40.0f, 16.0f, 5.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet((214.0f + t0), 110.0f, 40.0f, 16.0f, 5.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcTraco(pcD("M214 78L%g 106", (double)(214.0f + t0)), PC_C(NV_C_GLASS_FG), 1.4f, 0.35f);
  pcTexto(24.0f, 156.0f, 272.0f, pcX(AJ_AUDIO_OFFSET), 18.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_LEG1_ATRASO(void) {
  float t0 = ((pcV(AJ_LEG1_ATRASO) - 0.5f) * 70.0f);
  pcTexto(24.0f, 34.0f, 170.0f, i18n("Fala"), 11.0f, PC_C(NV_C_GLASS_FG), 0.7f, 600, 0, NULL);
  pcTexto(24.0f, 136.0f, 170.0f, i18n("Legenda"), 11.0f, PC_C(NV_C_GLASS_FG), 0.7f, 600, 0, NULL);
  pcRet(24.0f, 54.0f, 272.0f, 24.0f, 7.0f, PC_C(NV_C_GLASS_FG), 0.07f);
  pcRet(24.0f, 106.0f, 272.0f, 24.0f, 7.0f, PC_C(NV_C_GLASS_FG), 0.07f);
  pcRet(60.0f, 58.0f, 44.0f, 16.0f, 5.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet((60.0f + t0), 110.0f, 44.0f, 16.0f, 5.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcTraco(pcD("M60 78L%g 106", (double)(60.0f + t0)), PC_C(NV_C_GLASS_FG), 1.4f, 0.35f);
  pcRet(130.0f, 58.0f, 56.0f, 16.0f, 5.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet((130.0f + t0), 110.0f, 56.0f, 16.0f, 5.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcTraco(pcD("M130 78L%g 106", (double)(130.0f + t0)), PC_C(NV_C_GLASS_FG), 1.4f, 0.35f);
  pcRet(214.0f, 58.0f, 40.0f, 16.0f, 5.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet((214.0f + t0), 110.0f, 40.0f, 16.0f, 5.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcTraco(pcD("M214 78L%g 106", (double)(214.0f + t0)), PC_C(NV_C_GLASS_FG), 1.4f, 0.35f);
  pcTexto(24.0f, 156.0f, 272.0f, pcX(AJ_LEG1_ATRASO), 18.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_LEG2_ATRASO(void) {
  float t0 = ((pcV(AJ_LEG2_ATRASO) - 0.5f) * 70.0f);
  pcTexto(24.0f, 34.0f, 170.0f, i18n("Fala"), 11.0f, PC_C(NV_C_GLASS_FG), 0.7f, 600, 0, NULL);
  pcTexto(24.0f, 136.0f, 170.0f, i18n("Segunda legenda"), 11.0f, PC_C(NV_C_GLASS_FG), 0.7f, 600, 0, NULL);
  pcRet(24.0f, 54.0f, 272.0f, 24.0f, 7.0f, PC_C(NV_C_GLASS_FG), 0.07f);
  pcRet(24.0f, 106.0f, 272.0f, 24.0f, 7.0f, PC_C(NV_C_GLASS_FG), 0.07f);
  pcRet(60.0f, 58.0f, 44.0f, 16.0f, 5.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet((60.0f + t0), 110.0f, 44.0f, 16.0f, 5.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcTraco(pcD("M60 78L%g 106", (double)(60.0f + t0)), PC_C(NV_C_GLASS_FG), 1.4f, 0.35f);
  pcRet(130.0f, 58.0f, 56.0f, 16.0f, 5.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet((130.0f + t0), 110.0f, 56.0f, 16.0f, 5.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcTraco(pcD("M130 78L%g 106", (double)(130.0f + t0)), PC_C(NV_C_GLASS_FG), 1.4f, 0.35f);
  pcRet(214.0f, 58.0f, 40.0f, 16.0f, 5.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet((214.0f + t0), 110.0f, 40.0f, 16.0f, 5.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcTraco(pcD("M214 78L%g 106", (double)(214.0f + t0)), PC_C(NV_C_GLASS_FG), 1.4f, 0.35f);
  pcTexto(24.0f, 156.0f, 272.0f, pcX(AJ_LEG2_ATRASO), 18.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_SEEKR_AJUSTE(void) {
  float t0 = ((pcV(AJ_SEEKR_AJUSTE) - 0.5f) * 70.0f);
  pcTexto(24.0f, 34.0f, 170.0f, i18n("Vídeo"), 11.0f, PC_C(NV_C_GLASS_FG), 0.7f, 600, 0, NULL);
  pcTexto(24.0f, 136.0f, 170.0f, i18n("Miniatura"), 11.0f, PC_C(NV_C_GLASS_FG), 0.7f, 600, 0, NULL);
  pcRet(24.0f, 54.0f, 272.0f, 24.0f, 7.0f, PC_C(NV_C_GLASS_FG), 0.07f);
  pcRet(24.0f, 106.0f, 272.0f, 24.0f, 7.0f, PC_C(NV_C_GLASS_FG), 0.07f);
  pcRet(60.0f, 58.0f, 44.0f, 16.0f, 5.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet((60.0f + t0), 110.0f, 44.0f, 16.0f, 5.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcTraco(pcD("M60 78L%g 106", (double)(60.0f + t0)), PC_C(NV_C_GLASS_FG), 1.4f, 0.35f);
  pcRet(130.0f, 58.0f, 56.0f, 16.0f, 5.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet((130.0f + t0), 110.0f, 56.0f, 16.0f, 5.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcTraco(pcD("M130 78L%g 106", (double)(130.0f + t0)), PC_C(NV_C_GLASS_FG), 1.4f, 0.35f);
  pcRet(214.0f, 58.0f, 40.0f, 16.0f, 5.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet((214.0f + t0), 110.0f, 40.0f, 16.0f, 5.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcTraco(pcD("M214 78L%g 106", (double)(214.0f + t0)), PC_C(NV_C_GLASS_FG), 1.4f, 0.35f);
  pcTexto(24.0f, 156.0f, 272.0f, pcX(AJ_SEEKR_AJUSTE), 18.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_LEG_ESTILO_LIGADO(void) {
  int t0 = !(pcV(AJ_LEG_ESTILO_LIGADO) != 0.0f);
  float t1 = pcV(AJ_LEG_ESTILO_LIGADO);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(34.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t0 ? 1.0f : 0.4f));
  pcArte(36.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t0 ? 1.0f : 0.4f), 0);
  pcTexto(36.0f, 84.0f, 100.0f, "Aa", 11.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 500, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Simples"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(182.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t1 != 0.0f ? 1.0f : 0.4f));
  pcArte(184.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcRet(212.0f, 78.0f, 44.0f, 17.0f, 4.0f, PC_C(NV_C_AJ_FOCO_TINTA), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.7f));
  pcTexto(184.0f, 80.0f, 100.0f, "Aa", 13.0f, PC_C(NV_C_AJ_PECA_LEGENDA_AMARELA), (t1 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Com estilo"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_LEG1_OPACIDADE(void) {
  pcRet(37.0f, 17.0f, 246.0f, 142.0f, 10.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcArte(40.0f, 20.0f, 240.0f, 136.0f, 8.0f, 0, 1.0f, 0);
  pcTexto(40.0f, 122.0f, 240.0f, "We have to go back.", 17.0f, PC_C(NV_C_AC_BRANCO), (pcInt(pcR(AJ_LEG1_OPACIDADE)) / 100.0f), 700, 1, NULL);
  pcTexto(40.0f, 168.0f, 240.0f, pcX(AJ_LEG1_OPACIDADE), 14.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_LEG2_OPACIDADE(void) {
  int t0 = pcV(AJ_LEG2_OPACIDADE) < 0.5f;
  pcRet(37.0f, 17.0f, 246.0f, 142.0f, 10.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcArte(40.0f, 20.0f, 240.0f, 136.0f, 8.0f, 0, 1.0f, 0);
  pcTexto(40.0f, 126.0f, 240.0f, "We have to go back.", 17.0f, PC_C(NV_C_AC_BRANCO), 1.0f, 700, 1, NULL);
  pcTexto(40.0f, 32.0f, 240.0f, "We have to go back.", 13.0f, PC_C(NV_C_AC_BRANCO), (t0 ? 1.0f : (pcInt(pcR(AJ_LEG2_OPACIDADE)) / 100.0f)), 700, 1, NULL);
  pcTexto(40.0f, 168.0f, 240.0f, pcX(AJ_LEG2_OPACIDADE), 14.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_LEG1_FUNDO_OPAC(void) {
  pcRet(37.0f, 17.0f, 246.0f, 142.0f, 10.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcArte(40.0f, 20.0f, 240.0f, 136.0f, 8.0f, 0, 1.0f, 0);
  pcRet(62.0f, 116.0f, 196.0f, 28.0f, 6.0f, PC_C(NV_C_AJ_FOCO_TINTA), pcV(AJ_LEG1_FUNDO_OPAC));
  pcTexto(40.0f, 121.0f, 240.0f, "We have to go back.", 17.0f, PC_C(NV_C_AC_BRANCO), 1.0f, 700, 1, NULL);
  pcTexto(40.0f, 168.0f, 240.0f, pcX(AJ_LEG1_FUNDO_OPAC), 14.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_LEG1_BORDA(void) {
  int t0 = pcV(AJ_LEG1_BORDA) < 0.5f;
  int t1 = pcV(AJ_LEG1_BORDA) < 1.5f;
  pcRet(37.0f, 17.0f, 246.0f, 142.0f, 10.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcArte(40.0f, 20.0f, 240.0f, 136.0f, 8.0f, 0, 1.0f, 0);
  if (!(t0)) {
    if (t1) {
      pcTexto(38.5f, 120.0f, 240.0f, "We have to go back.", 17.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f, 700, 1, NULL);
      pcTexto(41.5f, 120.0f, 240.0f, "We have to go back.", 17.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f, 700, 1, NULL);
      pcTexto(40.0f, 118.5f, 240.0f, "We have to go back.", 17.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f, 700, 1, NULL);
      pcTexto(40.0f, 121.5f, 240.0f, "We have to go back.", 17.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f, 700, 1, NULL);
    } else {
      pcTexto(42.5f, 122.5f, 240.0f, "We have to go back.", 17.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.9f, 700, 1, NULL);
    }
  }
  pcTexto(40.0f, 120.0f, 240.0f, "We have to go back.", 17.0f, PC_C(NV_C_AC_BRANCO), 1.0f, 700, 1, NULL);
  pcTexto(40.0f, 168.0f, 240.0f, pcX(AJ_LEG1_BORDA), 14.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_LEG2_BORDA(void) {
  int t0 = (pcV(AJ_LEG2_BORDA) - 1.0f) < 0.5f;
  int t1 = (pcV(AJ_LEG2_BORDA) - 1.0f) < 1.5f;
  pcRet(37.0f, 17.0f, 246.0f, 142.0f, 10.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcArte(40.0f, 20.0f, 240.0f, 136.0f, 8.0f, 0, 1.0f, 0);
  pcTexto(40.0f, 126.0f, 240.0f, "We have to go back.", 17.0f, PC_C(NV_C_AC_BRANCO), 0.55f, 700, 1, NULL);
  if (!(t0)) {
    if (t1) {
      pcTexto(38.5f, 32.0f, 240.0f, "We have to go back.", 17.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f, 700, 1, NULL);
      pcTexto(41.5f, 32.0f, 240.0f, "We have to go back.", 17.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f, 700, 1, NULL);
      pcTexto(40.0f, 30.5f, 240.0f, "We have to go back.", 17.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f, 700, 1, NULL);
      pcTexto(40.0f, 33.5f, 240.0f, "We have to go back.", 17.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f, 700, 1, NULL);
    } else {
      pcTexto(42.5f, 34.5f, 240.0f, "We have to go back.", 17.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.9f, 700, 1, NULL);
    }
  }
  pcTexto(40.0f, 32.0f, 240.0f, "We have to go back.", 17.0f, PC_C(NV_C_AC_BRANCO), 1.0f, 700, 1, NULL);
  pcTexto(40.0f, 168.0f, 240.0f, pcX(AJ_LEG2_BORDA), 14.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_LEG1_COR_BORDA(void) {
  pcRet(37.0f, 17.0f, 246.0f, 142.0f, 10.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcArte(40.0f, 20.0f, 240.0f, 136.0f, 8.0f, 0, 1.0f, 0);
  pcTexto(38.3f, 120.0f, 240.0f, "We have to go back.", 17.0f, pcCorLeg(pcR(AJ_LEG1_COR_BORDA), PC_C(NV_C_AJ_PECA_LEGENDA_PRETA)), 1.0f, 700, 1, NULL);
  pcTexto(41.7f, 120.0f, 240.0f, "We have to go back.", 17.0f, pcCorLeg(pcR(AJ_LEG1_COR_BORDA), PC_C(NV_C_AJ_PECA_LEGENDA_PRETA)), 1.0f, 700, 1, NULL);
  pcTexto(40.0f, 118.3f, 240.0f, "We have to go back.", 17.0f, pcCorLeg(pcR(AJ_LEG1_COR_BORDA), PC_C(NV_C_AJ_PECA_LEGENDA_PRETA)), 1.0f, 700, 1, NULL);
  pcTexto(40.0f, 121.7f, 240.0f, "We have to go back.", 17.0f, pcCorLeg(pcR(AJ_LEG1_COR_BORDA), PC_C(NV_C_AJ_PECA_LEGENDA_PRETA)), 1.0f, 700, 1, NULL);
  pcTexto(40.0f, 120.0f, 240.0f, "We have to go back.", 17.0f, PC_C(NV_C_AC_BRANCO), 1.0f, 700, 1, NULL);
  pcDisco(134.0f, 176.0f, 6.0f, pcCorLeg(pcR(AJ_LEG1_COR_BORDA), PC_C(NV_C_AJ_PECA_LEGENDA_PRETA)), 1.0f);
  pcTexto(146.0f, 169.0f, 120.0f, pcX(AJ_LEG1_COR_BORDA), 14.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
}
static void pc_c_LEG2_COR_BORDA(void) {
  pcRet(37.0f, 17.0f, 246.0f, 142.0f, 10.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcArte(40.0f, 20.0f, 240.0f, 136.0f, 8.0f, 0, 1.0f, 0);
  pcTexto(40.0f, 126.0f, 240.0f, "We have to go back.", 17.0f, PC_C(NV_C_AC_BRANCO), 0.55f, 700, 1, NULL);
  pcTexto(38.3f, 32.0f, 240.0f, "We have to go back.", 17.0f, pcCorLeg(pcR(AJ_LEG2_COR_BORDA), PC_C(NV_C_AJ_PECA_LEGENDA_PRETA)), 1.0f, 700, 1, NULL);
  pcTexto(41.7f, 32.0f, 240.0f, "We have to go back.", 17.0f, pcCorLeg(pcR(AJ_LEG2_COR_BORDA), PC_C(NV_C_AJ_PECA_LEGENDA_PRETA)), 1.0f, 700, 1, NULL);
  pcTexto(40.0f, 30.3f, 240.0f, "We have to go back.", 17.0f, pcCorLeg(pcR(AJ_LEG2_COR_BORDA), PC_C(NV_C_AJ_PECA_LEGENDA_PRETA)), 1.0f, 700, 1, NULL);
  pcTexto(40.0f, 33.7f, 240.0f, "We have to go back.", 17.0f, pcCorLeg(pcR(AJ_LEG2_COR_BORDA), PC_C(NV_C_AJ_PECA_LEGENDA_PRETA)), 1.0f, 700, 1, NULL);
  pcTexto(40.0f, 32.0f, 240.0f, "We have to go back.", 17.0f, PC_C(NV_C_AC_BRANCO), 1.0f, 700, 1, NULL);
  pcTexto(40.0f, 168.0f, 240.0f, pcX(AJ_LEG2_COR_BORDA), 14.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_LEG_CONTORNO_COR(void) {
  pcRet(37.0f, 17.0f, 246.0f, 142.0f, 10.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcArte(40.0f, 20.0f, 240.0f, 136.0f, 8.0f, 0, 1.0f, 0);
  pcTexto(38.3f, 120.0f, 240.0f, "We have to go back.", 17.0f, pcCorLeg(pcR(AJ_LEG_CONTORNO_COR), PC_C(NV_C_AJ_PECA_LEGENDA_PRETA)), 1.0f, 700, 1, NULL);
  pcTexto(41.7f, 120.0f, 240.0f, "We have to go back.", 17.0f, pcCorLeg(pcR(AJ_LEG_CONTORNO_COR), PC_C(NV_C_AJ_PECA_LEGENDA_PRETA)), 1.0f, 700, 1, NULL);
  pcTexto(40.0f, 118.3f, 240.0f, "We have to go back.", 17.0f, pcCorLeg(pcR(AJ_LEG_CONTORNO_COR), PC_C(NV_C_AJ_PECA_LEGENDA_PRETA)), 1.0f, 700, 1, NULL);
  pcTexto(40.0f, 121.7f, 240.0f, "We have to go back.", 17.0f, pcCorLeg(pcR(AJ_LEG_CONTORNO_COR), PC_C(NV_C_AJ_PECA_LEGENDA_PRETA)), 1.0f, 700, 1, NULL);
  pcTexto(40.0f, 120.0f, 240.0f, "We have to go back.", 17.0f, PC_C(NV_C_AC_BRANCO), 1.0f, 700, 1, NULL);
  pcTexto(40.0f, 168.0f, 240.0f, pcX(AJ_LEG_CONTORNO_COR), 14.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_LEG1_ESPACO(void) {
  pcRet(37.0f, 17.0f, 246.0f, 142.0f, 10.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcArte(40.0f, 20.0f, 240.0f, 136.0f, 8.0f, 0, 1.0f, 0);
  pcTexto(40.0f, 128.0f, 240.0f, "We have to go back.", 17.0f, PC_C(NV_C_AC_BRANCO), 1.0f, 700, 1, NULL);
  pcTexto(40.0f, (108.0f - (pcV(AJ_LEG1_ESPACO) * 22.0f)), 240.0f, "We have to go back.", 17.0f, PC_C(NV_C_AC_BRANCO), 1.0f, 700, 1, NULL);
  pcTexto(40.0f, 168.0f, 240.0f, pcX(AJ_LEG1_ESPACO), 14.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_LEG2_POS(void) {
  int t0 = !(pcV(AJ_LEG2_POS) > 0.5f);
  int t1 = pcV(AJ_LEG2_POS) > 0.5f;
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(34.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t0 ? 1.0f : 0.4f));
  pcArte(36.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t0 ? 1.0f : 0.4f), 0);
  pcRet(56.0f, 45.0f, 60.0f, 6.0f, 3.0f, PC_C(NV_C_AJ_PECA_LEGENDA_AMARELA), (t0 ? 1.0f : 0.4f));
  pcRet(48.0f, 86.0f, 76.0f, 7.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("No topo"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 ? 0.2f : 0.035f));
  pcRet(182.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t1 ? 1.0f : 0.4f));
  pcArte(184.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t1 ? 1.0f : 0.4f), 0);
  pcRet(204.0f, 75.0f, 60.0f, 6.0f, 3.0f, PC_C(NV_C_AJ_PECA_LEGENDA_AMARELA), (t1 ? 1.0f : 0.4f));
  pcRet(196.0f, 86.0f, 76.0f, 7.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.4f));
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Junto da principal"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.5f), (int)(t1 ? 700.0f : 500.0f), 1, NULL);
  if (t1) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_LEG2_POSICAO(void) {
  pcRet(37.0f, 17.0f, 246.0f, 142.0f, 10.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcArte(40.0f, 20.0f, 240.0f, 136.0f, 8.0f, 0, 1.0f, 0);
  pcTexto(40.0f, 134.0f, 240.0f, "We have to go back.", 13.0f, PC_C(NV_C_AC_BRANCO), 0.5f, 700, 1, NULL);
  pcTexto(40.0f, (28.0f + (fmaxf(0.0f, (pcV(AJ_LEG2_POSICAO) - 1.0f)) * 11.0f)), 240.0f, "We have to go back.", 13.0f, PC_C(NV_C_AJ_PECA_LEGENDA_AMARELA), 1.0f, 700, 1, NULL);
  pcTexto(40.0f, 168.0f, 240.0f, pcX(AJ_LEG2_POSICAO), 14.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_LEG_ASS_PESO(void) {
  int t0 = pcV(AJ_LEG_ASS_PESO) < 1.5f;
  int t1 = pcV(AJ_LEG_ASS_PESO) < 0.5f;
  pcRet(37.0f, 17.0f, 246.0f, 142.0f, 10.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcArte(40.0f, 20.0f, 240.0f, 136.0f, 8.0f, 0, 1.0f, 0);
  if (t0) {
    pcTexto(48.0f, 30.0f, 130.0f, "We have", 15.0f, PC_C(NV_C_GOLD), 1.0f, 700, 0, NULL);
    pcTexto(140.0f, 62.0f, 130.0f, "to go", 19.0f, PC_C(NV_C_ACCENT), 1.0f, 700, 0, NULL);
    pcTexto(70.0f, 122.0f, 200.0f, "back.", 22.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 ? 0.8f : 1.0f), 700, 0, NULL);
  } else {
    pcTexto(40.0f, 126.0f, 240.0f, "We have to go back.", 17.0f, PC_C(NV_C_AC_BRANCO), 1.0f, 700, 1, NULL);
  }
  pcTexto(40.0f, 168.0f, 240.0f, pcX(AJ_LEG_ASS_PESO), 14.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_LEG_MOSTRAR(void) {
  int t0 = !(pcV(AJ_LEG_MOSTRAR) > 0.5f);
  int t1 = pcV(AJ_LEG_MOSTRAR) > 0.5f;
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(30.0f, 32.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.28f));
  pcTexto(38.0f, 35.6f, 96.0f, "PT-BR", 9.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(30.0f, 54.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.07f));
  pcTexto(38.0f, 57.6f, 96.0f, "EN", 9.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 0, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Só meus idiomas"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 ? 0.2f : 0.035f));
  pcRet(178.0f, 32.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.28f));
  pcTexto(186.0f, 35.6f, 96.0f, "PT-BR", 9.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(178.0f, 54.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.07f));
  pcTexto(186.0f, 57.6f, 96.0f, "EN", 9.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(178.0f, 76.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.07f));
  pcTexto(186.0f, 79.6f, 96.0f, "ES", 9.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(178.0f, 98.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.07f));
  pcTexto(186.0f, 101.6f, 96.0f, "FR", 9.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.4f), 600, 0, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Todas"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.5f), (int)(t1 ? 700.0f : 500.0f), 1, NULL);
  if (t1) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_LEG_SYNC_AUTO(void) {
  int t0 = !(pcV(AJ_LEG_SYNC_AUTO) != 0.0f);
  float t1 = pcV(AJ_LEG_SYNC_AUTO);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(34.0f, 52.0f, 3.0f, 4.0f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t0 ? 1.0f : 0.4f));
  pcRet(40.0f, 44.9027f, 3.0f, 18.1945f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t0 ? 1.0f : 0.4f));
  pcRet(46.0f, 47.4111f, 3.0f, 13.1779f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t0 ? 1.0f : 0.4f));
  pcRet(52.0f, 47.8699f, 3.0f, 12.2603f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t0 ? 1.0f : 0.4f));
  pcRet(58.0f, 44.7406f, 3.0f, 18.5188f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t0 ? 1.0f : 0.4f));
  pcRet(64.0f, 51.4364f, 3.0f, 5.1273f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t0 ? 1.0f : 0.4f));
  pcRet(70.0f, 45.105f, 3.0f, 17.7899f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t0 ? 1.0f : 0.4f));
  pcRet(76.0f, 46.9782f, 3.0f, 14.0435f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t0 ? 1.0f : 0.4f));
  pcRet(82.0f, 48.352f, 3.0f, 11.296f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t0 ? 1.0f : 0.4f));
  pcRet(88.0f, 44.6195f, 3.0f, 18.761f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t0 ? 1.0f : 0.4f));
  pcRet(94.0f, 50.8759f, 3.0f, 6.2482f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t0 ? 1.0f : 0.4f));
  pcRet(100.0f, 45.3463f, 3.0f, 17.3074f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t0 ? 1.0f : 0.4f));
  pcRet(106.0f, 46.5738f, 3.0f, 14.8524f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t0 ? 1.0f : 0.4f));
  pcRet(112.0f, 48.8548f, 3.0f, 10.2904f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t0 ? 1.0f : 0.4f));
  pcRet(118.0f, 44.5402f, 3.0f, 18.9197f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t0 ? 1.0f : 0.4f));
  pcRet(124.0f, 50.3218f, 3.0f, 7.3563f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t0 ? 1.0f : 0.4f));
  pcRet(130.0f, 45.6252f, 3.0f, 16.7495f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t0 ? 1.0f : 0.4f));
  pcRet(136.0f, 46.2f, 3.0f, 15.5999f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t0 ? 1.0f : 0.4f));
  pcRet(54.0f, 84.0f, 40.0f, 11.0f, 4.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcRet(104.0f, 84.0f, 34.0f, 11.0f, 4.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(182.0f, 52.0f, 3.0f, 4.0f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(188.0f, 44.9027f, 3.0f, 18.1945f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(194.0f, 47.4111f, 3.0f, 13.1779f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(200.0f, 47.8699f, 3.0f, 12.2603f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(206.0f, 44.7406f, 3.0f, 18.5188f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(212.0f, 51.4364f, 3.0f, 5.1273f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(218.0f, 45.105f, 3.0f, 17.7899f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(224.0f, 46.9782f, 3.0f, 14.0435f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(230.0f, 48.352f, 3.0f, 11.296f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(236.0f, 44.6195f, 3.0f, 18.761f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(242.0f, 50.8759f, 3.0f, 6.2482f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(248.0f, 45.3463f, 3.0f, 17.3074f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(254.0f, 46.5738f, 3.0f, 14.8524f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(260.0f, 48.8548f, 3.0f, 10.2904f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(266.0f, 44.5402f, 3.0f, 18.9197f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(272.0f, 50.3218f, 3.0f, 7.3563f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(278.0f, 45.6252f, 3.0f, 16.7495f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(284.0f, 46.2f, 3.0f, 15.5999f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(184.0f, 84.0f, 40.0f, 11.0f, 4.0f, PC_C(NV_C_DOCK_ASSISTINDO), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(234.0f, 84.0f, 34.0f, 11.0f, 4.0f, PC_C(NV_C_DOCK_ASSISTINDO), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_LEG_SYNC_AUDIO(void) {
  int t0 = !(pcV(AJ_LEG_SYNC_AUDIO) != 0.0f);
  float t1 = pcV(AJ_LEG_SYNC_AUDIO);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcIcone("aj_captions", 66.0f, 50.0f, 40.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(26.0f, 111.0f, 120.0f, i18n("Só o tempo do arquivo"), 9.5f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(182.0f, 50.0f, 3.0f, 4.0f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(188.0f, 42.9027f, 3.0f, 18.1945f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(194.0f, 45.4111f, 3.0f, 13.1779f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(200.0f, 45.8699f, 3.0f, 12.2603f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(206.0f, 42.7406f, 3.0f, 18.5188f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(212.0f, 49.4364f, 3.0f, 5.1273f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(218.0f, 43.105f, 3.0f, 17.7899f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(224.0f, 44.9782f, 3.0f, 14.0435f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(230.0f, 46.352f, 3.0f, 11.296f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(236.0f, 42.6195f, 3.0f, 18.761f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(242.0f, 48.8759f, 3.0f, 6.2482f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(248.0f, 43.3463f, 3.0f, 17.3074f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(254.0f, 44.5738f, 3.0f, 14.8524f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(260.0f, 46.8548f, 3.0f, 10.2904f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(266.0f, 42.5402f, 3.0f, 18.9197f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(272.0f, 48.3218f, 3.0f, 7.3563f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(278.0f, 43.6252f, 3.0f, 16.7495f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(284.0f, 44.2f, 3.0f, 15.5999f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcIcone("aj_captions", 221.0f, 72.0f, 26.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(174.0f, 111.0f, 120.0f, i18n("Ouve a fala"), 9.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_LEG_SYNC_AUDIO_MOVEL(void) {
  int t0 = !(pcV(AJ_LEG_SYNC_AUDIO_MOVEL) != 0.0f);
  float t1 = pcV(AJ_LEG_SYNC_AUDIO_MOVEL);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcIcone("aj_wifi", 66.0f, 50.0f, 40.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(26.0f, 111.0f, 120.0f, i18n("Só no Wi-Fi ou cabo"), 9.5f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_wifi", 192.0f, 52.0f, 34.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcIcone("aj_smartphone", 242.0f, 52.0f, 34.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(174.0f, 111.0f, 120.0f, i18n("Até 150 MB"), 9.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_LEG_QUEIMAR(void) {
  int t0 = !(pcV(AJ_LEG_QUEIMAR) != 0.0f);
  float t1 = pcV(AJ_LEG_QUEIMAR);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(34.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t0 ? 1.0f : 0.4f));
  pcArte(36.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t0 ? 1.0f : 0.4f), 0);
  pcRet(50.0f, 106.0f, 72.0f, 10.0f, 4.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(182.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t1 != 0.0f ? 1.0f : 0.4f));
  pcArte(184.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcRet(198.0f, 84.0f, 72.0f, 10.0f, 4.0f, PC_C(NV_C_GOLD), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(174.0f, 111.0f, 120.0f, i18n("Dentro da imagem"), 9.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_AUD_LINGUA(void) {
  pcRet(24.0f, 28.0f, 272.0f, 56.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.09f);
  pcIcone("aj_audio-lines", 40.0f, 43.0f, 26.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(80.0f, 45.0f, 200.0f, pcX(AJ_AUD_LINGUA), 19.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcTexto(24.0f, 104.0f, 272.0f, i18n("No arquivo"), 10.5f, PC_C(NV_C_GLASS_FG), 0.55f, 600, 0, NULL);
  pcRet(24.0f, 122.0f, 84.0f, 34.0f, 9.0f, PC_C(NV_C_GLASS_FG), 0.07f);
  pcTexto(24.0f, 131.0f, 84.0f, "PT-BR", 12.0f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 1, NULL);
  pcRet(118.0f, 122.0f, 84.0f, 34.0f, 9.0f, PC_C(NV_C_GLASS_FG), 0.07f);
  pcTexto(118.0f, 131.0f, 84.0f, "EN", 12.0f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 1, NULL);
  pcRet(212.0f, 122.0f, 84.0f, 34.0f, 9.0f, PC_C(NV_C_GLASS_FG), 0.07f);
  pcTexto(212.0f, 131.0f, 84.0f, "ES", 12.0f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 1, NULL);
}
static void pc_c_LEG_LINGUA(void) {
  pcRet(24.0f, 28.0f, 272.0f, 56.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.09f);
  pcIcone("aj_captions", 40.0f, 43.0f, 26.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(80.0f, 45.0f, 200.0f, pcX(AJ_LEG_LINGUA), 19.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcArte(24.0f, 98.0f, 272.0f, 72.0f, 9.0f, 0, 1.0f, 0);
  pcRet(90.0f, 148.0f, 140.0f, 13.0f, 4.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.6f);
  pcRet(100.0f, 152.0f, 120.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void pc_c_LEG_LINGUA2(void) {
  pcRet(24.0f, 28.0f, 272.0f, 56.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.09f);
  pcIcone("aj_captions", 40.0f, 43.0f, 26.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(80.0f, 45.0f, 200.0f, pcX(AJ_LEG_LINGUA2), 19.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcArte(24.0f, 98.0f, 272.0f, 72.0f, 9.0f, 0, 1.0f, 0);
  pcRet(110.0f, 104.0f, 100.0f, 12.0f, 4.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.6f);
  pcRet(120.0f, 107.5f, 80.0f, 5.0f, 2.5f, PC_C(NV_C_AJ_PECA_LEGENDA_AMARELA), 1.0f);
  pcRet(100.0f, 155.0f, 120.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.6f);
}
static void pc_c_FONTE_IDIOMA_AUDIO(void) {
  int t0 = !(pcV(AJ_FONTE_IDIOMA_AUDIO) != 0.0f);
  float t1 = pcV(AJ_FONTE_IDIOMA_AUDIO);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(30.0f, 32.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.28f));
  pcTexto(38.0f, 35.6f, 96.0f, "4K · EN", 9.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(30.0f, 54.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.07f));
  pcTexto(38.0f, 57.6f, 96.0f, "4K · PT-BR", 9.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(30.0f, 76.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.07f));
  pcTexto(38.0f, 79.6f, 96.0f, "4K · DUAL", 9.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 0, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(178.0f, 32.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.28f));
  pcTexto(186.0f, 35.6f, 96.0f, "4K · PT-BR", 9.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(178.0f, 54.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.07f));
  pcTexto(186.0f, 57.6f, 96.0f, "4K · DUAL", 9.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(178.0f, 76.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.07f));
  pcTexto(186.0f, 79.6f, 96.0f, "4K · EN", 9.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_FOLHA_CLASSICA(void) {
  int t0 = !(pcV(AJ_FOLHA_CLASSICA) > 0.5f);
  int t1 = pcV(AJ_FOLHA_CLASSICA) > 0.5f;
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(34.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t0 ? 1.0f : 0.4f));
  pcArte(36.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t0 ? 1.0f : 0.4f), 0);
  pcRet(86.0f, 43.0f, 46.0f, 54.0f, 6.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t0 ? 1.0f : 0.4f));
  pcRet(91.0f, 50.0f, 36.0f, 8.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.9f));
  pcRet(91.0f, 64.0f, 36.0f, 8.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.3f));
  pcRet(91.0f, 78.0f, 36.0f, 8.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.3f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Nova (ilha)"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 ? 0.2f : 0.035f));
  pcRet(182.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), ((t1 ? 1.0f : 0.4f) * 0.5f));
  pcArte(184.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, ((t1 ? 1.0f : 0.4f) * 0.5f), 0);
  pcRet(190.0f, 46.0f, 88.0f, 9.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.9f));
  pcRet(190.0f, 59.0f, 88.0f, 9.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.3f));
  pcRet(190.0f, 72.0f, 88.0f, 9.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.3f));
  pcRet(190.0f, 85.0f, 88.0f, 9.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.3f));
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Clássica"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.5f), (int)(t1 ? 700.0f : 500.0f), 1, NULL);
  if (t1) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_FONTE_CARGA_BRILHO(void) {
  int t0 = !(pcV(AJ_FONTE_CARGA_BRILHO) > 0.5f);
  int t1 = pcV(AJ_FONTE_CARGA_BRILHO) > 0.5f;
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(34.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), ((t0 ? 1.0f : 0.4f) * 0.5f));
  pcArte(36.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, ((t0 ? 1.0f : 0.4f) * 0.5f), 0);
  pcAnel(86.0f, 70.0f, 11.0f, PC_C(NV_C_GLASS_FG), 2.4f, 0.8f);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Padrão"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 ? 0.2f : 0.035f));
  pcRet(182.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t1 ? 1.0f : 0.4f));
  pcArte(184.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t1 ? 1.0f : 0.4f), 0);
  pcAnel(234.0f, 70.0f, 11.0f, PC_C(NV_C_GLASS_FG), 2.4f, 1.0f);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Mais claro"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.5f), (int)(t1 ? 700.0f : 500.0f), 1, NULL);
  if (t1) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_DET_FONTE_ANTECIP(void) {
  int t0 = !(pcV(AJ_DET_FONTE_ANTECIP) != 0.0f);
  float t1 = pcV(AJ_DET_FONTE_ANTECIP);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(34.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t0 ? 1.0f : 0.4f));
  pcArte(36.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t0 ? 1.0f : 0.4f), 0);
  pcRet(42.0f, 82.0f, 40.0f, 11.0f, 5.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(182.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t1 != 0.0f ? 1.0f : 0.4f));
  pcArte(184.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcRet(190.0f, 82.0f, 40.0f, 11.0f, 5.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(234.0f, 83.5f, 50.0f, "4K WEB-DL", 7.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 700, 0, NULL);
  pcTexto(174.0f, 111.0f, 120.0f, i18n("Melhor fonte"), 9.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_FONTE_OUTROS(void) {
  int t0 = !(pcV(AJ_FONTE_OUTROS) != 0.0f);
  float t1 = pcV(AJ_FONTE_OUTROS);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(30.0f, 36.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.2f));
  pcTexto(38.0f, 39.6f, 96.0f, i18n("AIOStreams"), 9.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 0, NULL);
  pcDisco(130.0f, 45.0f, 7.0f, PC_C(NV_C_PRESSURE_CRIT), (t0 ? 1.0f : 0.4f));
  pcTraco("M127.6 42.6L132.4 47.4M132.4 42.6L127.6 47.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, (t0 ? 1.0f : 0.4f));
  pcTexto(26.0f, 111.0f, 120.0f, i18n("Para aqui"), 9.5f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(178.0f, 36.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.07f));
  pcTexto(186.0f, 39.6f, 96.0f, i18n("AIOStreams"), 9.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcDisco(278.0f, 45.0f, 7.0f, PC_C(NV_C_PRESSURE_CRIT), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTraco("M275.6 42.6L280.4 47.4M280.4 42.6L275.6 47.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(178.0f, 66.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.24f));
  pcTexto(186.0f, 69.6f, 96.0f, i18n("Cinemeta"), 9.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcDisco(278.0f, 75.0f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTraco("M275 75L277 77.6L281.4 72.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, (t1 != 0.0f ? 1.0f : 0.4f));
  pcTraco("M234 56V64", PC_C(NV_C_GLASS_FG), 1.6f, (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_SELOS_PACOTE(void) {
  float t0 = pcV(AJ_SELOS_PACOTE);
  float t1 = fmodf(pcV(AJ_SELOS_PACOTE), 2.0f);
  pcArte(24.0f, 24.0f, 272.0f, 88.0f, 10.0f, 0, 1.0f, 0);
  pcRet(34.0f, 90.0f, 34.0f, 16.0f, (t1 != 0.0f ? 3.0f : 8.0f), (t0 < 0.5f ? PC_C(NV_C_GLASS_FG) : (t0 < 1.5f ? PC_C(NV_C_GOLD) : (t0 < 2.5f ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_DOCK_ASSISTINDO)))), ((t0 < 0.5f ? 1 : ((t0 < 1.5f ? 1 : ((t0 < 2.5f ? 1 : 1))))) ? 1.0f : 0.16f));
  pcTexto(34.0f, 93.0f, 34.0f, "4K", 9.0f, ((t0 < 0.5f ? 1 : ((t0 < 1.5f ? 1 : ((t0 < 2.5f ? 1 : 1))))) ? PC_C(NV_C_AJ_FOCO_TINTA) : PC_C(NV_C_GLASS_FG)), 1.0f, 700, 1, NULL);
  pcRet(76.0f, 90.0f, 50.0f, 16.0f, (t1 != 0.0f ? 3.0f : 8.0f), (t0 < 0.5f ? PC_C(NV_C_GLASS_FG) : (t0 < 1.5f ? PC_C(NV_C_GOLD) : (t0 < 2.5f ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_DOCK_ASSISTINDO)))), ((t0 < 0.5f ? 1 : ((t0 < 1.5f ? 1 : ((t0 < 2.5f ? 1 : 1))))) ? 1.0f : 0.16f));
  pcTexto(76.0f, 93.0f, 50.0f, "HDR10", 9.0f, ((t0 < 0.5f ? 1 : ((t0 < 1.5f ? 1 : ((t0 < 2.5f ? 1 : 1))))) ? PC_C(NV_C_AJ_FOCO_TINTA) : PC_C(NV_C_GLASS_FG)), 1.0f, 700, 1, NULL);
  pcRet(134.0f, 90.0f, 50.0f, 16.0f, (t1 != 0.0f ? 3.0f : 8.0f), (t0 < 0.5f ? PC_C(NV_C_GLASS_FG) : (t0 < 1.5f ? PC_C(NV_C_GOLD) : (t0 < 2.5f ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_DOCK_ASSISTINDO)))), ((t0 < 0.5f ? 1 : ((t0 < 1.5f ? 1 : ((t0 < 2.5f ? 1 : 1))))) ? 1.0f : 0.16f));
  pcTexto(134.0f, 93.0f, 50.0f, "Atmos", 9.0f, ((t0 < 0.5f ? 1 : ((t0 < 1.5f ? 1 : ((t0 < 2.5f ? 1 : 1))))) ? PC_C(NV_C_AJ_FOCO_TINTA) : PC_C(NV_C_GLASS_FG)), 1.0f, 700, 1, NULL);
  pcRet(192.0f, 90.0f, 34.0f, 16.0f, (t1 != 0.0f ? 3.0f : 8.0f), (t0 < 0.5f ? PC_C(NV_C_GLASS_FG) : (t0 < 1.5f ? PC_C(NV_C_GOLD) : (t0 < 2.5f ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_DOCK_ASSISTINDO)))), ((t0 < 0.5f ? 1 : ((t0 < 1.5f ? 1 : ((t0 < 2.5f ? 1 : 1))))) ? 1.0f : 0.16f));
  pcTexto(192.0f, 93.0f, 34.0f, "DV", 9.0f, ((t0 < 0.5f ? 1 : ((t0 < 1.5f ? 1 : ((t0 < 2.5f ? 1 : 1))))) ? PC_C(NV_C_AJ_FOCO_TINTA) : PC_C(NV_C_GLASS_FG)), 1.0f, 700, 1, NULL);
  pcTexto(24.0f, 136.0f, 272.0f, pcX(AJ_SELOS_PACOTE), 17.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_ESTAT_TAMANHO(void) {
  int t0 = 0.0f < ((const float[]){ 34.0f, 100.0f, 34.0f, 8.0f })[pcI(pcV(AJ_ESTAT_TAMANHO), 4)];
  int t1 = pcV(AJ_ESTAT_TAMANHO) > 2.5f;
  int t2 = 17.0f < ((const float[]){ 34.0f, 100.0f, 34.0f, 8.0f })[pcI(pcV(AJ_ESTAT_TAMANHO), 4)];
  int t3 = 34.0f < ((const float[]){ 34.0f, 100.0f, 34.0f, 8.0f })[pcI(pcV(AJ_ESTAT_TAMANHO), 4)];
  int t4 = 51.0f < ((const float[]){ 34.0f, 100.0f, 34.0f, 8.0f })[pcI(pcV(AJ_ESTAT_TAMANHO), 4)];
  int t5 = 68.0f < ((const float[]){ 34.0f, 100.0f, 34.0f, 8.0f })[pcI(pcV(AJ_ESTAT_TAMANHO), 4)];
  int t6 = 85.0f < ((const float[]){ 34.0f, 100.0f, 34.0f, 8.0f })[pcI(pcV(AJ_ESTAT_TAMANHO), 4)];
  pcRet(37.0f, 17.0f, 246.0f, 142.0f, 10.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcArte(40.0f, 20.0f, 240.0f, 136.0f, 8.0f, 0, 1.0f, 0);
  pcRet(48.0f, 28.0f, fmaxf(0.0f, ((const float[]){ 120.0f, 180.0f, 120.0f, 74.0f })[pcI(pcV(AJ_ESTAT_TAMANHO), 4)]), fmaxf(0.0f, ((const float[]){ 52.0f, 108.0f, 52.0f, 20.0f })[pcI(pcV(AJ_ESTAT_TAMANHO), 4)]), 6.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.75f);
  if (t0) {
    pcRet(55.0f, 35.0f, 34.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.5f);
    pcRet(95.0f, 35.0f, fmaxf(0.0f, (44.0f * (t1 ? 0.4f : 1.0f))), 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t2) {
    pcRet(55.0f, 52.0f, 34.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.5f);
    pcRet(95.0f, 52.0f, fmaxf(0.0f, (60.0f * (t1 ? 0.4f : 1.0f))), 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t3) {
    pcRet(55.0f, 69.0f, 34.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.5f);
    pcRet(95.0f, 69.0f, fmaxf(0.0f, (30.0f * (t1 ? 0.4f : 1.0f))), 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t4) {
    pcRet(55.0f, 86.0f, 34.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.5f);
    pcRet(95.0f, 86.0f, fmaxf(0.0f, (52.0f * (t1 ? 0.4f : 1.0f))), 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t5) {
    pcRet(55.0f, 103.0f, 34.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.5f);
    pcRet(95.0f, 103.0f, fmaxf(0.0f, (40.0f * (t1 ? 0.4f : 1.0f))), 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t6) {
    pcRet(55.0f, 120.0f, 34.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.5f);
    pcRet(95.0f, 120.0f, fmaxf(0.0f, (56.0f * (t1 ? 0.4f : 1.0f))), 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  pcTexto(40.0f, 168.0f, 240.0f, pcX(AJ_ESTAT_TAMANHO), 14.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_SHOW_SKIP_RECAP(void) {
  int t0 = !(pcV(AJ_SHOW_SKIP_RECAP) != 0.0f);
  float t1 = pcV(AJ_SHOW_SKIP_RECAP);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(34.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t0 ? 1.0f : 0.4f));
  pcArte(36.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t0 ? 1.0f : 0.4f), 0);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(182.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t1 != 0.0f ? 1.0f : 0.4f));
  pcArte(184.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcRet(228.0f, 80.0f, 52.0f, 14.0f, 5.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(228.0f, 82.5f, 52.0f, i18n("Pular resumo"), 7.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t1 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_SHOW_SKIP_CREDITS(void) {
  int t0 = !(pcV(AJ_SHOW_SKIP_CREDITS) != 0.0f);
  float t1 = pcV(AJ_SHOW_SKIP_CREDITS);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(34.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), ((t0 ? 1.0f : 0.4f) * 0.5f));
  pcArte(36.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, ((t0 ? 1.0f : 0.4f) * 0.5f), 0);
  pcRet(66.0f, 48.0f, 40.0f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.7f));
  pcRet(66.0f, 57.0f, 40.0f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.7f));
  pcRet(66.0f, 66.0f, 40.0f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.7f));
  pcRet(66.0f, 75.0f, 40.0f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.7f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(182.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.5f));
  pcArte(184.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, ((t1 != 0.0f ? 1.0f : 0.4f) * 0.5f), 0);
  pcRet(214.0f, 48.0f, 40.0f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.7f));
  pcRet(214.0f, 57.0f, 40.0f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.7f));
  pcRet(214.0f, 66.0f, 40.0f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.7f));
  pcRet(214.0f, 75.0f, 40.0f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.7f));
  pcRet(226.0f, 82.0f, 54.0f, 14.0f, 5.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(226.0f, 84.5f, 54.0f, i18n("Pular créditos"), 7.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t1 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_PROPORCAO_PADRAO(void) {
  float t0 = pcV(AJ_PROPORCAO_PADRAO);
  pcRet(60.0f, 28.0f, 200.0f, 113.0f, 8.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f);
  pcBorda(60.0f, 28.0f, 200.0f, 113.0f, 8.0f, PC_C(NV_C_GLASS_FG), 2.0f, 0.35f);
  pcArte((60.0f + ((const float[]){ 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 25.0f, 0.0f })[pcI(t0, 9)]), (28.0f + ((const float[]){ 14.0f, 14.0f, 0.0f, 0.0f, 8.0f, 4.0f, 0.0f, 0.0f, 14.0f })[pcI(t0, 9)]), (200.0f - ((const float[]){ 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 50.0f, 0.0f })[pcI(t0, 9)]), (113.0f - ((const float[]){ 28.0f, 28.0f, 0.0f, 0.0f, 16.0f, 8.0f, 0.0f, 0.0f, 28.0f })[pcI(t0, 9)]), 4.0f, (int)((const float[]){ 0.0f, 0.0f, 2.0f, 0.0f, 0.0f, 0.0f, 2.0f, 0.0f, 0.0f })[pcI(t0, 9)], 1.0f, 0);
  pcTexto(40.0f, 158.0f, 240.0f, pcX(AJ_PROPORCAO_PADRAO), 16.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_HDR_UI(void) {
  int t0 = !(pcV(AJ_HDR_UI) < 0.5f);
  int t1 = pcV(AJ_HDR_UI) < 0.5f;
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(34.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t0 ? 1.0f : 0.4f));
  pcArte(36.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t0 ? 1.0f : 0.4f), 0);
  pcRet(48.0f, 54.0f, 76.0f, 34.0f, 7.0f, PC_C(NV_C_AC_BRANCO), ((t0 ? 1.0f : 0.4f) * 0.95f));
  pcRet(56.0f, 63.0f, 50.0f, 5.0f, 2.5f, PC_C(NV_C_AJ_FOCO_TINTA), ((t0 ? 1.0f : 0.4f) * 0.6f));
  pcRet(56.0f, 74.0f, 34.0f, 5.0f, 2.5f, PC_C(NV_C_AJ_FOCO_TINTA), ((t0 ? 1.0f : 0.4f) * 0.4f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 ? 0.2f : 0.035f));
  pcRet(182.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t1 ? 1.0f : 0.4f));
  pcArte(184.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t1 ? 1.0f : 0.4f), 0);
  pcRet(196.0f, 54.0f, 76.0f, 34.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), ((t1 ? 1.0f : 0.4f) * 0.95f));
  pcRet(204.0f, 63.0f, 50.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.8f));
  pcRet(204.0f, 74.0f, 34.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.5f));
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Automático"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.5f), (int)(t1 ? 700.0f : 500.0f), 1, NULL);
  if (t1) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_DV_AUDIO(void) {
  int t0 = pcV(AJ_DV_AUDIO) > 0.5f;
  pcRet(24.0f, 56.0f, 92.0f, 74.0f, 12.0f, PC_C(NV_C_GLASS_FG), 0.08f);
  pcIcone("aj_sparkles", 55.0f, 66.0f, 30.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(24.0f, 104.0f, 92.0f, i18n("Dolby Vision"), 10.5f, PC_C(NV_C_GLASS_FG), 0.85f, 600, 1, NULL);
  pcRet(204.0f, 56.0f, 92.0f, 74.0f, 12.0f, PC_C(NV_C_GLASS_FG), 0.08f);
  pcIcone("aj_speaker", 235.0f, 66.0f, 30.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(204.0f, 104.0f, 92.0f, pcX(AJ_DV_AUDIO), 10.5f, PC_C(NV_C_GLASS_FG), 0.85f, 600, 1, NULL);
  pcTraco("M122 93H196", (t0 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_DOCK_ASSISTINDO)), 2.4f, 1.0f);
  pcTraco("M189 87L196 93L189 99", (t0 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_DOCK_ASSISTINDO)), 2.4f, 1.0f);
  if ((t0 ? 1 : 1)) {
    pcTexto(116.0f, 70.0f, 88.0f, (t0 ? i18n("converte") : i18n("direto")), 10.0f, (t0 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_DOCK_ASSISTINDO)), 1.0f, 700, 1, NULL);
  }
}
static void pc_c_EXT_AUDIO_AVISO(void) {
  int t0 = !(pcV(AJ_EXT_AUDIO_AVISO) != 0.0f);
  float t1 = pcV(AJ_EXT_AUDIO_AVISO);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(34.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t0 ? 1.0f : 0.4f));
  pcArte(36.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t0 ? 1.0f : 0.4f), 0);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(182.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t1 != 0.0f ? 1.0f : 0.4f));
  pcArte(184.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcRet(202.0f, 44.0f, 64.0f, 14.0f, 7.0f, PC_C(NV_C_AJ_FOCO_TINTA), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.8f));
  pcTexto(202.0f, 46.5f, 64.0f, i18n("Áudio ajustado"), 7.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_EXT_AUDIO_GRANDE(void) {
  int t0 = !(pcV(AJ_EXT_AUDIO_GRANDE) != 0.0f);
  float t1 = pcV(AJ_EXT_AUDIO_GRANDE);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcIcone("aj_arrow-down-to-line", 66.0f, 50.0f, 40.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(26.0f, 111.0f, 120.0f, i18n("Baixa direto"), 9.5f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_circle-help", 214.0f, 50.0f, 40.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(174.0f, 111.0f, 120.0f, i18n("2 GB: baixar?"), 9.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_EXT_AUDIO_COPIAS(void) {
  int t0 = !(pcV(AJ_EXT_AUDIO_COPIAS) != 0.0f);
  float t1 = pcV(AJ_EXT_AUDIO_COPIAS);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(30.0f, 32.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.28f));
  pcTexto(38.0f, 35.6f, 96.0f, "PT 5.1", 9.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(30.0f, 54.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.07f));
  pcTexto(38.0f, 57.6f, 96.0f, "PT 5.1", 9.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(30.0f, 76.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.07f));
  pcTexto(38.0f, 79.6f, 96.0f, "EN 2.0", 9.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(30.0f, 98.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.07f));
  pcTexto(38.0f, 101.6f, 96.0f, "PT 5.1", 9.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 0, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(178.0f, 32.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.28f));
  pcTexto(186.0f, 35.6f, 96.0f, "PT 5.1", 9.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(178.0f, 54.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.07f));
  pcTexto(186.0f, 57.6f, 96.0f, "EN 2.0", 9.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_EXT_AUDIO_ORDEM(void) {
  int t0 = !(pcV(AJ_EXT_AUDIO_ORDEM) != 0.0f);
  float t1 = pcV(AJ_EXT_AUDIO_ORDEM);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(30.0f, 32.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.28f));
  pcTexto(38.0f, 35.6f, 96.0f, "PT 5.1", 9.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(30.0f, 54.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.07f));
  pcTexto(38.0f, 57.6f, 96.0f, "PT 2.0", 9.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(30.0f, 76.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.07f));
  pcTexto(38.0f, 79.6f, 96.0f, "EN 5.1", 9.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 0, NULL);
  pcTexto(26.0f, 111.0f, 120.0f, i18n("Por qualidade"), 9.5f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(178.0f, 32.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.28f));
  pcTexto(186.0f, 35.6f, 96.0f, "EN 5.1", 9.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(178.0f, 54.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.07f));
  pcTexto(186.0f, 57.6f, 96.0f, "PT 2.0", 9.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(178.0f, 76.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.07f));
  pcTexto(186.0f, 79.6f, 96.0f, "PT 5.1", 9.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcTexto(174.0f, 111.0f, 120.0f, i18n("Como chegaram"), 9.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_EXT_AUDIO_CACHE(void) {
  int t0 = !(pcV(AJ_EXT_AUDIO_CACHE) > 0.5f);
  int t1 = pcV(AJ_EXT_AUDIO_CACHE) > 0.5f;
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(30.0f, 32.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.24f));
  pcTexto(38.0f, 35.6f, 96.0f, "PT 5.1", 9.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 0, NULL);
  pcDisco(130.0f, 41.0f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), (t0 ? 1.0f : 0.4f));
  pcTraco("M127 41L129 43.6L133.4 38.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, (t0 ? 1.0f : 0.4f));
  pcRet(30.0f, 56.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), (((t0 ? 1.0f : 0.4f) * 0.45f) * 0.1f));
  pcTexto(38.0f, 59.6f, 96.0f, "EN 5.1", 9.5f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.45f), 600, 0, NULL);
  pcRet(30.0f, 80.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), (((t0 ? 1.0f : 0.4f) * 0.45f) * 0.1f));
  pcTexto(38.0f, 83.6f, 96.0f, "ES 2.0", 9.5f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.45f), 600, 0, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Mostrar apagadas"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 ? 0.2f : 0.035f));
  pcRet(178.0f, 32.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.24f));
  pcTexto(186.0f, 35.6f, 96.0f, "PT 5.1", 9.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.4f), 600, 0, NULL);
  pcDisco(278.0f, 41.0f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), (t1 ? 1.0f : 0.4f));
  pcTraco("M275 41L277 43.6L281.4 38.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, (t1 ? 1.0f : 0.4f));
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ocultar"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.5f), (int)(t1 ? 700.0f : 500.0f), 1, NULL);
  if (t1) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_HDR10P_STRIP(void) {
  int t0 = !(pcV(AJ_HDR10P_STRIP) != 0.0f);
  float t1 = pcV(AJ_HDR10P_STRIP);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(34.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t0 ? 1.0f : 0.4f));
  pcArte(36.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t0 ? 1.0f : 0.4f), 0);
  pcRet(56.0f, 108.0f, 60.0f, 16.0f, 8.0f, PC_C(NV_C_GOLD), (t0 ? 1.0f : 0.4f));
  pcTexto(56.0f, 111.0f, 60.0f, "HDR10+", 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t0 ? 1.0f : 0.4f), 700, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(182.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t1 != 0.0f ? 1.0f : 0.4f));
  pcArte(184.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcRet(204.0f, 108.0f, 60.0f, 16.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(204.0f, 111.0f, 60.0f, "HDR10", 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t1 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_TUNNELING(void) {
  int t0 = !(pcV(AJ_TUNNELING) > 0.5f);
  int t1 = pcV(AJ_TUNNELING) > 0.5f;
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcIcone("aj_film", 46.0f, 40.0f, 28.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcIcone("aj_volume-2", 98.0f, 40.0f, 28.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTraco("M60 76V104M112 76V92", PC_C(NV_C_GLASS_FG), 2.4f, (t0 ? 1.0f : 0.4f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 ? 0.2f : 0.035f));
  pcIcone("aj_film", 194.0f, 40.0f, 28.0f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.4f));
  pcIcone("aj_volume-2", 246.0f, 40.0f, 28.0f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.4f));
  pcTraco("M208 76V104H260V76", PC_C(NV_C_DOCK_ASSISTINDO), 2.4f, (t1 ? 1.0f : 0.4f));
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.5f), (int)(t1 ? 700.0f : 500.0f), 1, NULL);
  if (t1) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_DV_MKV(void) {
  int t0 = !(pcV(AJ_DV_MKV) != 0.0f);
  float t1 = pcV(AJ_DV_MKV);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(34.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), ((t0 ? 1.0f : 0.4f) * 0.8f));
  pcArte(36.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, ((t0 ? 1.0f : 0.4f) * 0.8f), 0);
  pcRet(56.0f, 108.0f, 60.0f, 16.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(56.0f, 111.0f, 60.0f, "HDR10", 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t0 ? 1.0f : 0.4f), 700, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(182.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t1 != 0.0f ? 1.0f : 0.4f));
  pcArte(184.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcRet(194.0f, 108.0f, 80.0f, 16.0f, 8.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(194.0f, 111.0f, 80.0f, i18n("Dolby Vision"), 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t1 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_DV7(void) {
  int t0 = !(pcV(AJ_DV7) != 0.0f);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(34.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), ((t0 ? 1.0f : 0.4f) * 0.6f));
  pcArte(36.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, ((t0 ? 1.0f : 0.4f) * 0.6f), 0);
  pcRet(56.0f, 108.0f, 60.0f, 16.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(56.0f, 111.0f, 60.0f, "P7", 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t0 ? 1.0f : 0.4f), 700, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (pcV(AJ_DV7) != 0.0f ? 0.2f : 0.035f));
  pcRet(182.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (pcV(AJ_DV7) != 0.0f ? 1.0f : 0.4f));
  pcArte(184.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (pcV(AJ_DV7) != 0.0f ? 1.0f : 0.4f), 0);
  pcRet(194.0f, 108.0f, 34.0f, 16.0f, 8.0f, PC_C(NV_C_GLASS_FG), ((pcV(AJ_DV7) != 0.0f ? 1.0f : 0.4f) * 0.16f));
  pcTexto(194.0f, 111.0f, 34.0f, "P7", 9.0f, PC_C(NV_C_GLASS_FG), (pcV(AJ_DV7) != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcTraco("M232 116H242", PC_C(NV_C_GLASS_FG), 2.0f, (pcV(AJ_DV7) != 0.0f ? 1.0f : 0.4f));
  pcRet(246.0f, 108.0f, 34.0f, 16.0f, 8.0f, PC_C(NV_C_DOCK_ASSISTINDO), (pcV(AJ_DV7) != 0.0f ? 1.0f : 0.4f));
  pcTexto(246.0f, 111.0f, 34.0f, "P8.1", 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), (pcV(AJ_DV7) != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (pcV(AJ_DV7) != 0.0f ? 1.0f : 0.5f), (int)(pcV(AJ_DV7) != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (pcV(AJ_DV7) != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_DV7_MAPPING(void) {
  int t0 = !(pcV(AJ_DV7_MAPPING) != 0.0f);
  float t1 = pcV(AJ_DV7_MAPPING);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcTraco("M42 96L130 40", PC_C(NV_C_GLASS_FG), 3.0f, (t0 ? 1.0f : 0.4f));
  pcTexto(26.0f, 111.0f, 120.0f, i18n("Curva padrão"), 9.5f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcTraco("M190 96C218 92 224 50 278 40", PC_C(NV_C_AJ_MARCA_XTREAM), 3.0f, (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(174.0f, 111.0f, 120.0f, i18n("Curva original"), 9.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_MP4_BD_TEST(void) {
  int t0 = !(pcV(AJ_MP4_BD_TEST) != 0.0f);
  float t1 = pcV(AJ_MP4_BD_TEST);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcIcone("aj_file-video", 66.0f, 50.0f, 40.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcDisco(112.0f, 88.0f, 7.0f, PC_C(NV_C_PRESSURE_CRIT), (t0 ? 1.0f : 0.4f));
  pcTraco("M109.6 85.6L114.4 90.4M114.4 85.6L109.6 90.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, (t0 ? 1.0f : 0.4f));
  pcTexto(26.0f, 111.0f, 120.0f, "MP4 Dolby Vision", 9.5f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_file-video", 214.0f, 50.0f, 40.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcDisco(260.0f, 88.0f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTraco("M257 88L259 90.6L263.4 85.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(174.0f, 111.0f, 120.0f, "MP4 Dolby Vision", 9.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_RETOMADA_MORNA(void) {
  int t0 = !(pcV(AJ_RETOMADA_MORNA) != 0.0f);
  float t1 = pcV(AJ_RETOMADA_MORNA);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcDisco(86.0f, 66.0f, 28.0f, PC_C(NV_C_GLASS_FG), 0.05f);
  pcAnel(86.0f, 66.0f, 28.0f, PC_C(NV_C_GLASS_FG), 2.4f, 0.3f);
  pcDisco(86.0f, 45.0f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(96.5f, 47.8135f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(104.1866f, 55.5f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(107.0f, 66.0001f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(104.1865f, 76.5001f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(96.4999f, 84.1866f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(85.9998f, 87.0f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(75.4998f, 84.1864f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(67.8134f, 76.4998f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(65.0f, 65.9998f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(67.8136f, 55.4998f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(75.5002f, 47.8133f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcArea("M86 66L86 46A20 20 0 1 1 74.24415231371043 82.18023625219237Z", PC_C(NV_C_AJ_MARCA_XTREAM), 0.38f);
  pcTraco("M86 66L86 51", PC_C(NV_C_GLASS_FG), 2.4f, 0.45f);
  pcTraco("M86 66L74.24415231371043 82.18023625219237", PC_C(NV_C_GLASS_FG), 2.8f, 1.0f);
  pcDisco(86.0f, 66.0f, 4.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(81.0f, 29.0f, 10.0f, 6.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcTexto(26.0f, 111.0f, 120.0f, i18n("Abre do zero"), 9.5f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcDisco(234.0f, 66.0f, 28.0f, PC_C(NV_C_GLASS_FG), 0.05f);
  pcAnel(234.0f, 66.0f, 28.0f, PC_C(NV_C_GLASS_FG), 2.4f, 0.3f);
  pcDisco(234.0f, 45.0f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(244.5f, 47.8135f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(252.1866f, 55.5f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(255.0f, 66.0001f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(252.1865f, 76.5001f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(244.4999f, 84.1866f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(233.9998f, 87.0f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(223.4998f, 84.1864f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(215.8134f, 76.4998f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(213.0f, 65.9998f, 1.7f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(215.8136f, 55.4998f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(223.5002f, 47.8133f, 0.9f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcArea("M234 66L234 46A20 20 0 0 1 243.63509408269434 48.47387772444718Z", PC_C(NV_C_DOCK_ASSISTINDO), 0.38f);
  pcTraco("M234 66L234 51", PC_C(NV_C_GLASS_FG), 2.4f, 0.45f);
  pcTraco("M234 66L243.63509408269434 48.47387772444718", PC_C(NV_C_GLASS_FG), 2.8f, 1.0f);
  pcDisco(234.0f, 66.0f, 4.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  pcRet(229.0f, 29.0f, 10.0f, 6.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcTexto(174.0f, 111.0f, 120.0f, i18n("Já conectado"), 9.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_CACHE_SEEK(void) {
  pcIcone("aj_hard-drive", 136.0f, 26.0f, 48.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(40.0f, 96.0f, 240.0f, 20.0f, 10.0f, PC_C(NV_C_GLASS_FG), 0.12f);
  pcRet(40.0f, 96.0f, fmaxf(0.0f, (240.0f * ((const float[]){ 0.0f, 0.25f, 0.5f, 1.0f })[pcI(pcV(AJ_CACHE_SEEK), 4)])), 20.0f, 10.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcTexto(24.0f, 136.0f, 272.0f, pcX(AJ_CACHE_SEEK), 19.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_P2P_LIMITE(void) {
  pcIcone("aj_hard-drive", 136.0f, 26.0f, 48.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(40.0f, 96.0f, 240.0f, 20.0f, 10.0f, PC_C(NV_C_GLASS_FG), 0.12f);
  pcRet(40.0f, 96.0f, fmaxf(0.0f, (240.0f * ((const float[]){ 0.4f, 0.13f, 0.25f, 0.5f, 1.0f })[pcI(pcV(AJ_P2P_LIMITE), 5)])), 20.0f, 10.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcTexto(24.0f, 136.0f, 272.0f, pcX(AJ_P2P_LIMITE), 19.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_BUFFER(void) {
  pcIcone("aj_memory-stick", 136.0f, 26.0f, 48.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(40.0f, 96.0f, 240.0f, 20.0f, 10.0f, PC_C(NV_C_GLASS_FG), 0.12f);
  pcRet(40.0f, 96.0f, fmaxf(0.0f, (240.0f * ((const float[]){ 0.5f, 0.25f, 0.5f, 1.0f })[pcI(pcV(AJ_BUFFER), 4)])), 20.0f, 10.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcTexto(24.0f, 136.0f, 272.0f, pcX(AJ_BUFFER), 19.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_TEX_MB(void) {
  pcIcone("aj_images", 136.0f, 26.0f, 48.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(40.0f, 96.0f, 240.0f, 20.0f, 10.0f, PC_C(NV_C_GLASS_FG), 0.12f);
  pcRet(40.0f, 96.0f, fmaxf(0.0f, (240.0f * ((const float[]){ 0.5f, 0.19f, 0.31f, 0.47f, 0.59f, 0.78f, 1.0f })[pcI(pcV(AJ_TEX_MB), 7)])), 20.0f, 10.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcTexto(24.0f, 136.0f, 272.0f, pcX(AJ_TEX_MB), 19.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_MINIATURA_RES(void) {
  pcArte((100.0f - (40.0f * pcV(AJ_MINIATURA_RES))), (50.0f - (22.0f * pcV(AJ_MINIATURA_RES))), (120.0f + (80.0f * pcV(AJ_MINIATURA_RES))), (68.0f + (44.0f * pcV(AJ_MINIATURA_RES))), 8.0f, 0, 1.0f, 0);
  pcTexto(24.0f, 154.0f, 272.0f, pcX(AJ_MINIATURA_RES), 17.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_BUFFER_NATIVE_CONNECTIONS(void) {
  int t0 = pcV(AJ_BUFFER_NATIVE_CONNECTIONS) > -0.5f;
  int t1 = pcV(AJ_BUFFER_NATIVE_CONNECTIONS) > 0.5f;
  int t2 = pcV(AJ_BUFFER_NATIVE_CONNECTIONS) > 1.5f;
  int t3 = pcV(AJ_BUFFER_NATIVE_CONNECTIONS) > 2.5f;
  pcIcone("aj_cloud", 30.0f, 64.0f, 40.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcIcone("aj_tv", 250.0f, 64.0f, 40.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  if (t0) {
    pcTraco("M78 48H240", PC_C(NV_C_AJ_MARCA_XTREAM), 5.0f, 1.0f);
    pcDisco(112.0f, 48.0f, 3.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  } else {
    pcTraco("M78 48H240", PC_C(NV_C_GLASS_FG), 2.0f, 0.15f);
  }
  if (t1) {
    pcTraco("M78 72H240", PC_C(NV_C_AJ_MARCA_XTREAM), 5.0f, 1.0f);
    pcDisco(144.0f, 72.0f, 3.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  } else {
    pcTraco("M78 72H240", PC_C(NV_C_GLASS_FG), 2.0f, 0.15f);
  }
  if (t2) {
    pcTraco("M78 96H240", PC_C(NV_C_AJ_MARCA_XTREAM), 5.0f, 1.0f);
    pcDisco(176.0f, 96.0f, 3.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  } else {
    pcTraco("M78 96H240", PC_C(NV_C_GLASS_FG), 2.0f, 0.15f);
  }
  if (t3) {
    pcTraco("M78 120H240", PC_C(NV_C_AJ_MARCA_XTREAM), 5.0f, 1.0f);
    pcDisco(208.0f, 120.0f, 3.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  } else {
    pcTraco("M78 120H240", PC_C(NV_C_GLASS_FG), 2.0f, 0.15f);
  }
  pcTexto(24.0f, 154.0f, 272.0f, pcX(AJ_BUFFER_NATIVE_CONNECTIONS), 19.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_BUFFER_CONVERSION_CONNECTIONS(void) {
  int t0 = pcV(AJ_BUFFER_CONVERSION_CONNECTIONS) > -0.5f;
  int t1 = pcV(AJ_BUFFER_CONVERSION_CONNECTIONS) > 0.5f;
  int t2 = pcV(AJ_BUFFER_CONVERSION_CONNECTIONS) > 1.5f;
  int t3 = pcV(AJ_BUFFER_CONVERSION_CONNECTIONS) > 2.5f;
  pcIcone("aj_cloud", 30.0f, 64.0f, 40.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcIcone("aj_audio-waveform", 250.0f, 64.0f, 40.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  if (t0) {
    pcTraco("M78 48H240", PC_C(NV_C_AJ_MARCA_XTREAM), 5.0f, 1.0f);
    pcDisco(112.0f, 48.0f, 3.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  } else {
    pcTraco("M78 48H240", PC_C(NV_C_GLASS_FG), 2.0f, 0.15f);
  }
  if (t1) {
    pcTraco("M78 72H240", PC_C(NV_C_AJ_MARCA_XTREAM), 5.0f, 1.0f);
    pcDisco(144.0f, 72.0f, 3.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  } else {
    pcTraco("M78 72H240", PC_C(NV_C_GLASS_FG), 2.0f, 0.15f);
  }
  if (t2) {
    pcTraco("M78 96H240", PC_C(NV_C_AJ_MARCA_XTREAM), 5.0f, 1.0f);
    pcDisco(176.0f, 96.0f, 3.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  } else {
    pcTraco("M78 96H240", PC_C(NV_C_GLASS_FG), 2.0f, 0.15f);
  }
  if (t3) {
    pcTraco("M78 120H240", PC_C(NV_C_AJ_MARCA_XTREAM), 5.0f, 1.0f);
    pcDisco(208.0f, 120.0f, 3.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  } else {
    pcTraco("M78 120H240", PC_C(NV_C_GLASS_FG), 2.0f, 0.15f);
  }
  pcTexto(24.0f, 154.0f, 272.0f, pcX(AJ_BUFFER_CONVERSION_CONNECTIONS), 19.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_BUFFER_DADOS(void) {
  int t0 = !(pcV(AJ_BUFFER_DADOS) != 0.0f);
  float t1 = pcV(AJ_BUFFER_DADOS);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(34.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t0 ? 1.0f : 0.4f));
  pcArte(36.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t0 ? 1.0f : 0.4f), 0);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(182.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t1 != 0.0f ? 1.0f : 0.4f));
  pcArte(184.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcRet(188.0f, 44.0f, 56.0f, 26.0f, 4.0f, PC_C(NV_C_AJ_FOCO_TINTA), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.75f));
  pcRet(193.0f, 50.0f, 44.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.3f));
  pcRet(193.0f, 50.0f, 30.0f, 4.0f, 2.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(193.0f, 58.0f, 48.0f, "64 MB · 42 s", 6.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_RAM_OVERLAY(void) {
  int t0 = !(pcV(AJ_RAM_OVERLAY) != 0.0f);
  float t1 = pcV(AJ_RAM_OVERLAY);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(34.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t0 ? 1.0f : 0.4f));
  pcArte(36.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t0 ? 1.0f : 0.4f), 0);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(182.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t1 != 0.0f ? 1.0f : 0.4f));
  pcArte(184.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcRet(234.0f, 44.0f, 46.0f, 24.0f, 4.0f, PC_C(NV_C_AJ_FOCO_TINTA), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.75f));
  pcTexto(238.0f, 47.0f, 40.0f, "RAM", 6.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.7f), 600, 0, NULL);
  pcTexto(238.0f, 56.0f, 40.0f, "214 MB", 8.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 700, 0, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_RAM_VERDE(void) {
  int t0 = !(pcV(AJ_RAM_VERDE) != 0.0f);
  float t1 = pcV(AJ_RAM_VERDE);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(68.0f, 34.0f, 36.0f, 68.0f, 14.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.14f));
  pcRet(77.0f, 72.0f, 18.0f, 8.0f, 4.0f, PC_C(NV_C_DOCK_ASSISTINDO), ((t0 ? 1.0f : 0.4f) * 0.35f));
  pcTexto(26.0f, 111.0f, 120.0f, i18n("Não faz nada"), 9.5f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(186.0f, 34.0f, 36.0f, 68.0f, 14.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.14f));
  pcRet(195.0f, 72.0f, 18.0f, 8.0f, 4.0f, PC_C(NV_C_DOCK_ASSISTINDO), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTraco("M226 68H238", PC_C(NV_C_GLASS_FG), 2.0f, (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(242.0f, 56.0f, 54.0f, "214 MB", 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 700, 0, NULL);
  pcTexto(242.0f, 72.0f, 54.0f, "RAM", 9.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.7f), 600, 0, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_BUFFER_RAM_REDUZ(void) {
  int t0 = !(pcV(AJ_BUFFER_RAM_REDUZ) != 0.0f);
  float t1 = pcV(AJ_BUFFER_RAM_REDUZ);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(42.0f, 40.0f, 24.0f, 58.0f, 5.0f, PC_C(NV_C_PRESSURE_CRIT), ((t0 ? 1.0f : 0.4f) * 0.8f));
  pcRet(74.0f, 40.0f, 24.0f, 58.0f, 5.0f, PC_C(NV_C_PRESSURE_CRIT), ((t0 ? 1.0f : 0.4f) * 0.8f));
  pcRet(106.0f, 40.0f, 24.0f, 58.0f, 5.0f, PC_C(NV_C_PRESSURE_CRIT), ((t0 ? 1.0f : 0.4f) * 0.8f));
  pcTexto(26.0f, 111.0f, 120.0f, i18n("256 MB sempre"), 9.5f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(190.0f, 40.0f, 24.0f, 58.0f, 5.0f, PC_C(NV_C_DOCK_ASSISTINDO), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(222.0f, 69.0f, 24.0f, 29.0f, 5.0f, PC_C(NV_C_DOCK_ASSISTINDO), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(254.0f, 84.0f, 24.0f, 14.0f, 5.0f, PC_C(NV_C_DOCK_ASSISTINDO), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(174.0f, 111.0f, 120.0f, "256 › 128 › 64 MB", 9.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_PLAYER_ANIME(void) {
  int t0 = pcV(AJ_PLAYER_ANIME) > -0.5f;
  float t1 = (t0 ? (float)(pcV(AJ_PLAYER_ANIME) < 0.5f) : 0.0f);
  int t2 = pcV(AJ_PLAYER_ANIME) > 0.5f;
  float t3 = (t2 ? (float)(pcV(AJ_PLAYER_ANIME) < 1.5f) : 0.0f);
  int t4 = pcV(AJ_PLAYER_ANIME) > 1.5f;
  float t5 = (t4 ? (float)(pcV(AJ_PLAYER_ANIME) < 2.5f) : 0.0f);
  pcRet(16.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_circle-play", 42.0f, 48.0f, 40.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(16.0f, 144.0f, 92.0f, i18n("Interno"), 10.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(114.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_arrow-up-right", 140.0f, 48.0f, 40.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.4f));
  pcTexto(114.0f, 144.0f, 92.0f, i18n("Externo"), 10.5f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.5f), (int)(t3 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(212.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_circle-help", 238.0f, 48.0f, 40.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.4f));
  pcTexto(212.0f, 144.0f, 92.0f, i18n("Perguntar sempre"), 10.5f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.5f), (int)(t5 != 0.0f ? 700.0f : 500.0f), 1, NULL);
}
static void pc_c_P2P_DESTINO(void) {
  int t0 = !(pcV(AJ_P2P_DESTINO) > 0.5f);
  int t1 = pcV(AJ_P2P_DESTINO) > 0.5f;
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcIcone("aj_tv", 62.0f, 46.0f, 48.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Interno"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 ? 0.2f : 0.035f));
  pcIcone("aj_usb", 210.0f, 46.0f, 48.0f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.4f));
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Pendrive USB"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.5f), (int)(t1 ? 700.0f : 500.0f), 1, NULL);
  if (t1) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_DIRECT_CACHE_USB(void) {
  int t0 = !(pcV(AJ_DIRECT_CACHE_USB) != 0.0f);
  float t1 = pcV(AJ_DIRECT_CACHE_USB);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcIcone("aj_memory-stick", 66.0f, 50.0f, 40.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(26.0f, 111.0f, 120.0f, i18n("Na memória da TV"), 9.5f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_usb", 214.0f, 50.0f, 40.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(174.0f, 111.0f, 120.0f, i18n("No pendrive"), 9.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_DVR_SMB_ATIVO(void) {
  int t0 = !(pcV(AJ_DVR_SMB_ATIVO) != 0.0f);
  float t1 = pcV(AJ_DVR_SMB_ATIVO);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcIcone("aj_tv", 66.0f, 50.0f, 40.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(26.0f, 111.0f, 120.0f, i18n("Só nesta TV"), 9.5f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_tv", 188.0f, 50.0f, 34.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTraco("M226 68H242", PC_C(NV_C_DOCK_ASSISTINDO), 2.4f, (t1 != 0.0f ? 1.0f : 0.4f));
  pcIcone("aj_server", 248.0f, 50.0f, 34.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(174.0f, 111.0f, 120.0f, i18n("TV e pasta da rede"), 9.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_GUIA_FONTE(void) {
  float t0 = pcOuN((float)(pcV(AJ_GUIA_FONTE) < 0.5f), (float)(pcV(AJ_GUIA_FONTE) == 1.0f));
  float t1 = pcOuN((float)(pcV(AJ_GUIA_FONTE) < 0.5f), (float)(pcV(AJ_GUIA_FONTE) == 2.0f));
  float t2 = pcOuN((float)(pcV(AJ_GUIA_FONTE) < 0.5f), (float)(pcV(AJ_GUIA_FONTE) == 3.0f));
  float t3 = pcOuN((float)(pcV(AJ_GUIA_FONTE) < 0.5f), (float)(pcV(AJ_GUIA_FONTE) == 4.0f));
  pcRet(40.0f, 24.0f, 240.0f, 26.0f, 7.0f, PC_C(NV_C_GLASS_FG), (t0 != 0.0f ? 0.14f : 0.04f));
  pcDisco(56.0f, 37.0f, 5.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t0 != 0.0f ? 1.0f : 0.3f));
  pcTexto(70.0f, 30.5f, 150.0f, i18n("Xtream"), 12.0f, PC_C(NV_C_GLASS_FG), (t0 != 0.0f ? 1.0f : 0.35f), 600, 0, NULL);
  if (t0 != 0.0f) {
    pcDisco(262.0f, 37.0f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
    pcTraco("M259 37L261 39.6L265.4 34.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  }
  pcRet(40.0f, 56.0f, 240.0f, 26.0f, 7.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.14f : 0.04f));
  pcDisco(56.0f, 69.0f, 5.0f, PC_C(NV_C_GOLD), (t1 != 0.0f ? 1.0f : 0.3f));
  pcTexto(70.0f, 62.5f, 150.0f, "M3U", 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.35f), 600, 0, NULL);
  if (t1 != 0.0f) {
    pcDisco(262.0f, 69.0f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
    pcTraco("M259 69L261 71.6L265.4 66.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  }
  pcRet(40.0f, 88.0f, 240.0f, 26.0f, 7.0f, PC_C(NV_C_GLASS_FG), (t2 != 0.0f ? 0.14f : 0.04f));
  pcDisco(56.0f, 101.0f, 5.0f, PC_C(NV_C_AJ_MARCA_STALKER), (t2 != 0.0f ? 1.0f : 0.3f));
  pcTexto(70.0f, 94.5f, 150.0f, i18n("Stalker"), 12.0f, PC_C(NV_C_GLASS_FG), (t2 != 0.0f ? 1.0f : 0.35f), 600, 0, NULL);
  if (t2 != 0.0f) {
    pcDisco(262.0f, 101.0f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
    pcTraco("M259 101L261 103.6L265.4 98.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  }
  pcRet(40.0f, 120.0f, 240.0f, 26.0f, 7.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 0.14f : 0.04f));
  pcDisco(56.0f, 133.0f, 5.0f, PC_C(NV_C_DOCK_ASSISTINDO), (t3 != 0.0f ? 1.0f : 0.3f));
  pcTexto(70.0f, 126.5f, 150.0f, i18n("Add-ons"), 12.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.35f), 600, 0, NULL);
  if (t3 != 0.0f) {
    pcDisco(262.0f, 133.0f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
    pcTraco("M259 133L261 135.6L265.4 130.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  }
  pcTexto(24.0f, 160.0f, 272.0f, pcX(AJ_GUIA_FONTE), 15.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_ABRIR_TOCANDO(void) {
  int t0 = !(pcV(AJ_ABRIR_TOCANDO) != 0.0f);
  float t1 = pcV(AJ_ABRIR_TOCANDO);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcIcone("aj_house", 66.0f, 50.0f, 40.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(26.0f, 111.0f, 120.0f, i18n("Tela inicial"), 9.5f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(182.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t1 != 0.0f ? 1.0f : 0.4f));
  pcArte(184.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcArea("M227 59L245 70L227 81Z", PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(174.0f, 111.0f, 120.0f, i18n("Minha noite"), 9.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_GUIA_PREVIA_DESTACAR(void) {
  int t0 = !(pcV(AJ_GUIA_PREVIA_DESTACAR) > 0.5f);
  int t1 = pcV(AJ_GUIA_PREVIA_DESTACAR) > 0.5f;
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(30.0f, 32.0f, 112.0f, 20.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.28f));
  pcDisco(42.0f, 42.0f, 5.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t0 ? 1.0f : 0.4f));
  pcTexto(52.0f, 36.5f, 84.0f, "Um HD", 9.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(56.0f, 60.0f, 60.0f, 38.0f, 5.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t0 ? 1.0f : 0.4f));
  pcArte(58.0f, 62.0f, 56.0f, 34.0f, 4.0f, 2, (t0 ? 1.0f : 0.4f), 0);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Ao destacar"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 ? 0.2f : 0.035f));
  pcRet(178.0f, 32.0f, 112.0f, 20.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.28f));
  pcDisco(190.0f, 42.0f, 5.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 ? 1.0f : 0.4f));
  pcTexto(200.0f, 36.5f, 84.0f, "Um HD", 9.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.4f), 600, 0, NULL);
  pcDisco(234.0f, 80.0f, 17.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.16f));
  pcTexto(217.0f, 73.0f, 34.0f, i18n("OK"), 12.0f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.4f), 700, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ao selecionar"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.5f), (int)(t1 ? 700.0f : 500.0f), 1, NULL);
  if (t1) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_GUIA_ORDEM(void) {
  int t0 = !(pcV(AJ_GUIA_ORDEM) > 0.5f);
  int t1 = pcV(AJ_GUIA_ORDEM) > 0.5f;
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcTexto(30.0f, 28.0f, 100.0f, i18n("Filmes"), 9.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.7f), 600, 0, NULL);
  pcRet(30.0f, 40.0f, 112.0f, 20.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.07f));
  pcDisco(42.0f, 50.0f, 5.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t0 ? 1.0f : 0.4f));
  pcTexto(52.0f, 44.5f, 84.0f, "Um HD", 9.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 0, NULL);
  pcTexto(30.0f, 68.0f, 100.0f, i18n("Esportes"), 9.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.7f), 600, 0, NULL);
  pcRet(30.0f, 80.0f, 112.0f, 20.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.07f));
  pcDisco(42.0f, 90.0f, 5.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t0 ? 1.0f : 0.4f));
  pcTexto(52.0f, 84.5f, 84.0f, "Dois FHD", 9.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 0, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Categoria"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 ? 0.2f : 0.035f));
  pcTexto(178.0f, 28.0f, 100.0f, i18n("Sala"), 9.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.7f), 600, 0, NULL);
  pcRet(178.0f, 40.0f, 112.0f, 20.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.07f));
  pcDisco(190.0f, 50.0f, 5.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 ? 1.0f : 0.4f));
  pcTexto(200.0f, 44.5f, 84.0f, "Um HD", 9.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.4f), 600, 0, NULL);
  pcTexto(178.0f, 68.0f, 100.0f, i18n("Quarto"), 9.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.7f), 600, 0, NULL);
  pcRet(178.0f, 80.0f, 112.0f, 20.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.07f));
  pcDisco(190.0f, 90.0f, 5.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 ? 1.0f : 0.4f));
  pcTexto(200.0f, 84.5f, 84.0f, "Dois FHD", 9.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.4f), 600, 0, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Conta"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.5f), (int)(t1 ? 700.0f : 500.0f), 1, NULL);
  if (t1) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_GUIA_DIAS(void) {
  float t0 = ((const float[]){ 1.0f, 3.0f, 7.0f })[pcI(pcV(AJ_GUIA_DIAS), 3)];
  pcRet(20.0f, 44.0f, 35.0f, 64.0f, 8.0f, (0.0f < t0 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (0.0f < t0 ? 0.85f : 0.07f));
  pcTexto(20.0f, 54.0f, 35.0f, "S", 11.0f, (0.0f < t0 ? PC_C(NV_C_AJ_FOCO_TINTA) : PC_C(NV_C_GLASS_FG)), (0.0f < t0 ? 0.7f : 0.4f), 600, 1, NULL);
  pcTexto(20.0f, 74.0f, 35.0f, "22", 17.0f, (0.0f < t0 ? PC_C(NV_C_AJ_FOCO_TINTA) : PC_C(NV_C_GLASS_FG)), (0.0f < t0 ? 1.0f : 0.4f), 700, 1, NULL);
  pcRet(61.0f, 44.0f, 35.0f, 64.0f, 8.0f, (1.0f < t0 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (1.0f < t0 ? 0.85f : 0.07f));
  pcTexto(61.0f, 54.0f, 35.0f, "T", 11.0f, (1.0f < t0 ? PC_C(NV_C_AJ_FOCO_TINTA) : PC_C(NV_C_GLASS_FG)), (1.0f < t0 ? 0.7f : 0.4f), 600, 1, NULL);
  pcTexto(61.0f, 74.0f, 35.0f, "23", 17.0f, (1.0f < t0 ? PC_C(NV_C_AJ_FOCO_TINTA) : PC_C(NV_C_GLASS_FG)), (1.0f < t0 ? 1.0f : 0.4f), 700, 1, NULL);
  pcRet(102.0f, 44.0f, 35.0f, 64.0f, 8.0f, (2.0f < t0 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (2.0f < t0 ? 0.85f : 0.07f));
  pcTexto(102.0f, 54.0f, 35.0f, "Q", 11.0f, (2.0f < t0 ? PC_C(NV_C_AJ_FOCO_TINTA) : PC_C(NV_C_GLASS_FG)), (2.0f < t0 ? 0.7f : 0.4f), 600, 1, NULL);
  pcTexto(102.0f, 74.0f, 35.0f, "24", 17.0f, (2.0f < t0 ? PC_C(NV_C_AJ_FOCO_TINTA) : PC_C(NV_C_GLASS_FG)), (2.0f < t0 ? 1.0f : 0.4f), 700, 1, NULL);
  pcRet(143.0f, 44.0f, 35.0f, 64.0f, 8.0f, (3.0f < t0 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (3.0f < t0 ? 0.85f : 0.07f));
  pcTexto(143.0f, 54.0f, 35.0f, "Q", 11.0f, (3.0f < t0 ? PC_C(NV_C_AJ_FOCO_TINTA) : PC_C(NV_C_GLASS_FG)), (3.0f < t0 ? 0.7f : 0.4f), 600, 1, NULL);
  pcTexto(143.0f, 74.0f, 35.0f, "25", 17.0f, (3.0f < t0 ? PC_C(NV_C_AJ_FOCO_TINTA) : PC_C(NV_C_GLASS_FG)), (3.0f < t0 ? 1.0f : 0.4f), 700, 1, NULL);
  pcRet(184.0f, 44.0f, 35.0f, 64.0f, 8.0f, (4.0f < t0 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (4.0f < t0 ? 0.85f : 0.07f));
  pcTexto(184.0f, 54.0f, 35.0f, "S", 11.0f, (4.0f < t0 ? PC_C(NV_C_AJ_FOCO_TINTA) : PC_C(NV_C_GLASS_FG)), (4.0f < t0 ? 0.7f : 0.4f), 600, 1, NULL);
  pcTexto(184.0f, 74.0f, 35.0f, "26", 17.0f, (4.0f < t0 ? PC_C(NV_C_AJ_FOCO_TINTA) : PC_C(NV_C_GLASS_FG)), (4.0f < t0 ? 1.0f : 0.4f), 700, 1, NULL);
  pcRet(225.0f, 44.0f, 35.0f, 64.0f, 8.0f, (5.0f < t0 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (5.0f < t0 ? 0.85f : 0.07f));
  pcTexto(225.0f, 54.0f, 35.0f, "S", 11.0f, (5.0f < t0 ? PC_C(NV_C_AJ_FOCO_TINTA) : PC_C(NV_C_GLASS_FG)), (5.0f < t0 ? 0.7f : 0.4f), 600, 1, NULL);
  pcTexto(225.0f, 74.0f, 35.0f, "27", 17.0f, (5.0f < t0 ? PC_C(NV_C_AJ_FOCO_TINTA) : PC_C(NV_C_GLASS_FG)), (5.0f < t0 ? 1.0f : 0.4f), 700, 1, NULL);
  pcRet(266.0f, 44.0f, 35.0f, 64.0f, 8.0f, (6.0f < t0 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (6.0f < t0 ? 0.85f : 0.07f));
  pcTexto(266.0f, 54.0f, 35.0f, "D", 11.0f, (6.0f < t0 ? PC_C(NV_C_AJ_FOCO_TINTA) : PC_C(NV_C_GLASS_FG)), (6.0f < t0 ? 0.7f : 0.4f), 600, 1, NULL);
  pcTexto(266.0f, 74.0f, 35.0f, "28", 17.0f, (6.0f < t0 ? PC_C(NV_C_AJ_FOCO_TINTA) : PC_C(NV_C_GLASS_FG)), (6.0f < t0 ? 1.0f : 0.4f), 700, 1, NULL);
  pcTexto(24.0f, 136.0f, 272.0f, pcX(AJ_GUIA_DIAS), 18.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_TELA_INICIAL(void) {
  int t0 = !(pcV(AJ_TELA_INICIAL) > 0.5f);
  int t1 = pcV(AJ_TELA_INICIAL) > 0.5f;
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(34.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t0 ? 1.0f : 0.4f));
  pcArte(36.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t0 ? 1.0f : 0.4f), 0);
  pcRet(40.0f, 82.0f, 20.0f, 14.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.7f));
  pcRet(64.0f, 82.0f, 20.0f, 14.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.7f));
  pcRet(88.0f, 82.0f, 20.0f, 14.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.7f));
  pcRet(112.0f, 82.0f, 20.0f, 14.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.7f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Home"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 ? 0.2f : 0.035f));
  pcRet(182.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t1 ? 1.0f : 0.4f));
  pcRet(188.0f, 45.0f, 20.0f, 9.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.5f));
  pcRet(212.0f, 45.0f, 30.0f, 9.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.22f));
  pcRet(246.0f, 45.0f, 34.0f, 9.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.22f));
  pcRet(188.0f, 58.0f, 20.0f, 9.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.5f));
  pcRet(212.0f, 58.0f, 44.0f, 9.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.22f));
  pcRet(258.0f, 58.0f, 20.0f, 9.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.22f));
  pcRet(188.0f, 71.0f, 20.0f, 9.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.5f));
  pcRet(212.0f, 71.0f, 20.0f, 9.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.22f));
  pcRet(246.0f, 71.0f, 34.0f, 9.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.22f));
  pcRet(188.0f, 84.0f, 20.0f, 9.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.5f));
  pcRet(212.0f, 84.0f, 38.0f, 9.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.22f));
  pcRet(258.0f, 84.0f, 20.0f, 9.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.22f));
  pcTraco("M230 42V98", PC_C(NV_C_ACCENT), 1.6f, (t1 ? 1.0f : 0.4f));
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Guia ao vivo"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.5f), (int)(t1 ? 700.0f : 500.0f), 1, NULL);
  if (t1) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_LIVETV_MODO(void) {
  int t0 = pcV(AJ_LIVETV_MODO) > -0.5f;
  float t1 = (t0 ? (float)(pcV(AJ_LIVETV_MODO) < 0.5f) : 0.0f);
  int t2 = pcV(AJ_LIVETV_MODO) > 0.5f;
  float t3 = (t2 ? (float)(pcV(AJ_LIVETV_MODO) < 1.5f) : 0.0f);
  int t4 = pcV(AJ_LIVETV_MODO) > 1.5f;
  float t5 = (t4 ? (float)(pcV(AJ_LIVETV_MODO) < 2.5f) : 0.0f);
  pcRet(16.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcTexto(16.0f, 50.0f, 92.0f, "A", 38.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcTexto(16.0f, 144.0f, 92.0f, i18n("Padrão"), 10.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(114.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 0.2f : 0.035f));
  pcTexto(114.0f, 50.0f, 92.0f, "B", 38.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcTexto(114.0f, 144.0f, 92.0f, i18n("Sem faixas"), 10.5f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.5f), (int)(t3 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(212.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 0.2f : 0.035f));
  pcTexto(212.0f, 50.0f, 92.0f, "C", 38.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcTexto(212.0f, 144.0f, 92.0f, i18n("Payload de live"), 10.5f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.5f), (int)(t5 != 0.0f ? 700.0f : 500.0f), 1, NULL);
}
static void pc_c_LIVETV_PROXY(void) {
  int t0 = !(pcV(AJ_LIVETV_PROXY) != 0.0f);
  float t1 = pcV(AJ_LIVETV_PROXY);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(34.0f, 60.0f, 20.0f, 20.0f, 4.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.5f));
  pcRet(61.0f, 60.0f, 20.0f, 20.0f, 4.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.5f));
  pcRet(88.0f, 60.0f, 20.0f, 20.0f, 4.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.5f));
  pcRet(115.0f, 60.0f, 20.0f, 20.0f, 4.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.5f));
  pcTexto(26.0f, 111.0f, 120.0f, i18n("Pedaços HLS"), 9.5f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(182.0f, 60.0f, 104.0f, 20.0f, 4.0f, PC_C(NV_C_DOCK_ASSISTINDO), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(174.0f, 111.0f, 120.0f, i18n("Fluxo TS contínuo"), 9.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_XTREAM_CONEXOES(void) {
  int t0 = pcV(AJ_XTREAM_CONEXOES) > -0.5f;
  float t1 = (t0 ? (float)(pcV(AJ_XTREAM_CONEXOES) < 0.5f) : 0.0f);
  int t2 = pcV(AJ_XTREAM_CONEXOES) > 0.5f;
  float t3 = (t2 ? (float)(pcV(AJ_XTREAM_CONEXOES) < 1.5f) : 0.0f);
  int t4 = pcV(AJ_XTREAM_CONEXOES) > 1.5f;
  float t5 = (t4 ? (float)(pcV(AJ_XTREAM_CONEXOES) < 2.5f) : 0.0f);
  pcRet(16.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_wand-sparkles", 44.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(16.0f, 144.0f, 92.0f, i18n("Automático"), 10.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(114.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_tv", 144.0f, 40.0f, 32.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.4f));
  pcTexto(114.0f, 90.0f, 92.0f, i18n("1 conexão"), 10.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.4f), 600, 1, NULL);
  pcTexto(114.0f, 144.0f, 92.0f, i18n("Ligado"), 10.5f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.5f), (int)(t3 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(212.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_tv", 242.0f, 40.0f, 32.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.4f));
  pcTexto(212.0f, 90.0f, 92.0f, i18n("Várias"), 10.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.4f), 600, 1, NULL);
  pcTexto(212.0f, 144.0f, 92.0f, i18n("Desligado"), 10.5f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.5f), (int)(t5 != 0.0f ? 700.0f : 500.0f), 1, NULL);
}
static void pc_c_LIVETV_RES(void) {
  int t0 = pcV(AJ_LIVETV_RES) == 1.0f;
  int t1 = pcV(AJ_LIVETV_RES) == 2.0f;
  int t2 = pcV(AJ_LIVETV_RES) == 3.0f;
  int t3 = pcV(AJ_LIVETV_RES) == 4.0f;
  pcBorda(60.0f, 24.0f, 200.0f, 112.0f, 8.0f, (t0 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), pcOuN((t0 ? 3.0f : 1.2f), 1.2f), (t0 ? 1.0f : 0.3f));
  pcBorda(82.0f, 24.0f, 156.0f, 87.36f, 8.0f, (t1 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), pcOuN((t1 ? 3.0f : 1.2f), 1.2f), (t1 ? 1.0f : 0.3f));
  pcBorda(104.0f, 24.0f, 112.0f, 62.72f, 8.0f, (t2 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), pcOuN((t2 ? 3.0f : 1.2f), 1.2f), (t2 ? 1.0f : 0.3f));
  pcBorda(124.0f, 24.0f, 72.0f, 40.32f, 8.0f, (t3 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), pcOuN((t3 ? 3.0f : 1.2f), 1.2f), (t3 ? 1.0f : 0.3f));
  pcTexto(24.0f, 154.0f, 272.0f, pcX(AJ_LIVETV_RES), 17.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_LOG_REDE(void) {
  int t0 = !(pcV(AJ_LOG_REDE) != 0.0f);
  float t1 = pcV(AJ_LOG_REDE);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcIcone("aj_tv", 66.0f, 50.0f, 40.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(26.0f, 111.0f, 120.0f, i18n("Só na TV"), 9.5f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_tv", 184.0f, 48.0f, 34.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcIcone("aj_wifi", 224.0f, 56.0f, 18.0f, PC_C(NV_C_DOCK_ASSISTINDO), (t1 != 0.0f ? 1.0f : 0.4f));
  pcIcone("aj_smartphone", 248.0f, 48.0f, 34.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(174.0f, 111.0f, 120.0f, i18n("Abre no celular"), 9.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_DIAGNOSTICS_QR(void) {
  int t0 = !(pcV(AJ_DIAGNOSTICS_QR) != 0.0f);
  float t1 = pcV(AJ_DIAGNOSTICS_QR);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcIcone("aj_file-text", 66.0f, 50.0f, 40.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_qr-code", 210.0f, 46.0f, 48.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_ADDONS_PRINCIPAL(void) {
  int t0 = !(pcV(AJ_ADDONS_PRINCIPAL) != 0.0f);
  float t1 = pcV(AJ_ADDONS_PRINCIPAL);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcDisco(60.0f, 46.0f, 11.0f, PC_C(NV_C_AVATAR_VIOLET), (t0 ? 1.0f : 0.4f));
  pcDisco(112.0f, 46.0f, 11.0f, PC_C(NV_C_PROFILE_3), (t0 ? 1.0f : 0.4f));
  pcIcone("aj_puzzle", 50.0f, 68.0f, 20.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcIcone("aj_puzzle", 102.0f, 68.0f, 20.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(26.0f, 111.0f, 120.0f, i18n("Cada um os seus"), 9.5f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcDisco(208.0f, 46.0f, 11.0f, PC_C(NV_C_AVATAR_VIOLET), (t1 != 0.0f ? 1.0f : 0.4f));
  pcDisco(260.0f, 46.0f, 11.0f, PC_C(NV_C_PROFILE_3), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTraco("M208 60L228 74M260 60L240 74", PC_C(NV_C_GLASS_FG), 2.0f, ((t1 != 0.0f ? 1.0f : 0.4f) * 0.7f));
  pcIcone("aj_puzzle", 223.0f, 74.0f, 22.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(174.0f, 111.0f, 120.0f, i18n("Os do principal"), 9.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_AJUSTES_DO_PRINCIPAL(void) {
  int t0 = !(pcV(AJ_AJUSTES_DO_PRINCIPAL) != 0.0f);
  float t1 = pcV(AJ_AJUSTES_DO_PRINCIPAL);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcDisco(60.0f, 46.0f, 11.0f, PC_C(NV_C_AVATAR_VIOLET), (t0 ? 1.0f : 0.4f));
  pcDisco(112.0f, 46.0f, 11.0f, PC_C(NV_C_PROFILE_3), (t0 ? 1.0f : 0.4f));
  pcIcone("aj_sliders-horizontal", 50.0f, 68.0f, 20.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcIcone("aj_palette", 102.0f, 68.0f, 20.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(26.0f, 111.0f, 120.0f, i18n("Só deste perfil"), 9.5f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcDisco(208.0f, 46.0f, 11.0f, PC_C(NV_C_AVATAR_VIOLET), (t1 != 0.0f ? 1.0f : 0.4f));
  pcDisco(260.0f, 46.0f, 11.0f, PC_C(NV_C_PROFILE_3), (t1 != 0.0f ? 1.0f : 0.4f));
  pcIcone("aj_sliders-horizontal", 198.0f, 68.0f, 20.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcIcone("aj_sliders-horizontal", 250.0f, 68.0f, 20.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTraco("M222 78H246", PC_C(NV_C_DOCK_ASSISTINDO), 2.2f, (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(174.0f, 111.0f, 120.0f, i18n("Iguais"), 9.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_BUSCA_NUVIO(void) {
  int t0 = pcV(AJ_BUSCA_NUVIO) > -0.5f;
  float t1 = (t0 ? (float)(pcV(AJ_BUSCA_NUVIO) < 0.5f) : 0.0f);
  int t2 = pcV(AJ_BUSCA_NUVIO) > 0.5f;
  float t3 = (t2 ? (float)(pcV(AJ_BUSCA_NUVIO) < 1.5f) : 0.0f);
  int t4 = pcV(AJ_BUSCA_NUVIO) > 1.5f;
  float t5 = (t4 ? (float)(pcV(AJ_BUSCA_NUVIO) < 2.5f) : 0.0f);
  pcRet(16.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(28.0f, 36.0f, 68.0f, 18.0f, 5.0f, PC_C(NV_C_AJ_MARCA_XTREAM), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.9f));
  pcRet(28.0f, 60.0f, 68.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.2f));
  pcRet(28.0f, 84.0f, 68.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.2f));
  pcTexto(16.0f, 144.0f, 92.0f, i18n("Primeiro"), 10.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(114.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 0.2f : 0.035f));
  pcRet(126.0f, 36.0f, 68.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t3 != 0.0f ? 1.0f : 0.4f) * 0.2f));
  pcRet(126.0f, 60.0f, 68.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t3 != 0.0f ? 1.0f : 0.4f) * 0.2f));
  pcRet(126.0f, 84.0f, 68.0f, 18.0f, 5.0f, PC_C(NV_C_AJ_MARCA_XTREAM), ((t3 != 0.0f ? 1.0f : 0.4f) * 0.9f));
  pcTexto(114.0f, 144.0f, 92.0f, i18n("Por último"), 10.5f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.5f), (int)(t3 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(212.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 0.2f : 0.035f));
  pcRet(224.0f, 36.0f, 68.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.2f));
  pcRet(224.0f, 60.0f, 68.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.2f));
  pcTexto(212.0f, 144.0f, 92.0f, i18n("Desligado"), 10.5f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.5f), (int)(t5 != 0.0f ? 700.0f : 500.0f), 1, NULL);
}
static void pc_c_HOME_LAYOUT(void) {
  int t0 = (pcV(AJ_HOME_LAYOUT) > -0.5f && (pcV(AJ_HOME_LAYOUT) < 0.5f));
  int t1 = (pcV(AJ_HOME_LAYOUT) > 0.5f && (pcV(AJ_HOME_LAYOUT) < 1.5f));
  int t2 = (pcV(AJ_HOME_LAYOUT) > 1.5f && (pcV(AJ_HOME_LAYOUT) < 2.5f));
  pcRet(37.0f, 15.0f, 246.0f, 142.0f, 10.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcRet(40.0f, 18.0f, 240.0f, 136.0f, 8.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f);
  if (t0) {
    pcArte(40.0f, 18.0f, 240.0f, 136.0f, 8.0f, 0, 0.75f, 0);
    pcRet(52.0f, 58.0f, 84.0f, 9.0f, 3.0f, PC_C(NV_C_GLASS_FG), 1.0f);
    pcRet(52.0f, 72.0f, 58.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.6f);
    pcArte(50.0f, 112.0f, 48.0f, 30.0f, 4.0f, 0, 1.0f, 0);
    pcArte(104.0f, 112.0f, 48.0f, 30.0f, 4.0f, 8, 1.0f, 0);
    pcArte(158.0f, 112.0f, 48.0f, 30.0f, 4.0f, 2, 1.0f, 0);
    pcArte(212.0f, 112.0f, 48.0f, 30.0f, 4.0f, 7, 1.0f, 0);
  }
  if (t1) {
    pcArte(50.0f, 26.0f, 220.0f, 66.0f, 7.0f, 0, 1.0f, 0);
    pcRet(60.0f, 64.0f, 70.0f, 8.0f, 3.0f, PC_C(NV_C_GLASS_FG), 1.0f);
    pcArte(50.0f, 104.0f, 48.0f, 38.0f, 4.0f, 0, 1.0f, 0);
    pcArte(104.0f, 104.0f, 48.0f, 38.0f, 4.0f, 8, 1.0f, 0);
    pcArte(158.0f, 104.0f, 48.0f, 38.0f, 4.0f, 2, 1.0f, 0);
    pcArte(212.0f, 104.0f, 48.0f, 38.0f, 4.0f, 7, 1.0f, 0);
  }
  if (t2) {
    pcArte(40.0f, 18.0f, 240.0f, 136.0f, 8.0f, 2, 0.9f, 0);
    pcTexto(150.0f, 26.0f, 120.0f, i18n("Top 10"), 14.0f, PC_C(NV_C_GLASS_FG), 1.0f, 800, 2, NULL);
    pcRet(52.0f, 82.0f, 96.0f, 11.0f, 4.0f, PC_C(NV_C_GLASS_FG), 1.0f);
    pcArte(50.0f, 112.0f, 66.0f, 34.0f, 4.0f, 0, 1.0f, 0);
    pcArte(122.0f, 112.0f, 66.0f, 34.0f, 4.0f, 8, 1.0f, 0);
    pcArte(194.0f, 112.0f, 66.0f, 34.0f, 4.0f, 2, 1.0f, 0);
  }
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_HOME_LAYOUT), 14.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_FUNDO_DIN(void) {
  int t0 = (pcV(AJ_FUNDO_DIN) > -0.5f && (pcV(AJ_FUNDO_DIN) < 0.5f));
  int t1 = (pcV(AJ_FUNDO_DIN) > 0.5f && (pcV(AJ_FUNDO_DIN) < 1.5f));
  int t2 = (pcV(AJ_FUNDO_DIN) > 1.5f && (pcV(AJ_FUNDO_DIN) < 2.5f));
  int t3 = (pcV(AJ_FUNDO_DIN) > 2.5f && (pcV(AJ_FUNDO_DIN) < 3.5f));
  int t4 = (pcV(AJ_FUNDO_DIN) > 3.5f && (pcV(AJ_FUNDO_DIN) < 4.5f));
  pcRet(37.0f, 15.0f, 246.0f, 142.0f, 10.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcRet(40.0f, 18.0f, 240.0f, 136.0f, 8.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f);
  if (t0) {
    pcRet(40.0f, 18.0f, 240.0f, 136.0f, 8.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  }
  if (t1) {
    pcRet(40.0f, 18.0f, 240.0f, 136.0f, 8.0f, PC_C(NV_C_ACCENT), 0.45f);
  }
  if (t2) {
    pcArte(40.0f, 18.0f, 240.0f, 136.0f, 8.0f, 2, 0.6f, 0);
  }
  if (t3) {
    pcRet(40.0f, 18.0f, 240.0f, 136.0f, 8.0f, PC_C(NV_C_GLASS_FG), 0.03f);
  }
  if (t4) {
    pcDisco(160.0f, 86.0f, 64.0f, PC_C(NV_C_GLASS_FG), 0.07f);
    pcDisco(160.0f, 86.0f, 38.0f, PC_C(NV_C_GLASS_FG), 0.08f);
  }
  pcRet(56.0f, 40.0f, 90.0f, 11.0f, 4.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(56.0f, 58.0f, 60.0f, 6.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.6f);
  pcArte(56.0f, 98.0f, 46.0f, 40.0f, 4.0f, 0, 1.0f, 0);
  pcArte(108.0f, 98.0f, 46.0f, 40.0f, 4.0f, 8, 1.0f, 0);
  pcArte(160.0f, 98.0f, 46.0f, 40.0f, 4.0f, 2, 1.0f, 0);
  pcArte(212.0f, 98.0f, 46.0f, 40.0f, 4.0f, 7, 1.0f, 0);
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_FUNDO_DIN), 14.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_FUNDO_DIN_COR(void) {
  pcRet(37.0f, 15.0f, 246.0f, 142.0f, 10.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcRet(40.0f, 18.0f, 240.0f, 136.0f, 8.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f);
  pcRet(40.0f, 18.0f, 240.0f, 136.0f, 8.0f, pcCor(pcR(AJ_FUNDO_DIN_COR), PC_C(NV_C_ACCENT)), 0.55f);
  pcRet(56.0f, 40.0f, 90.0f, 11.0f, 4.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(56.0f, 58.0f, 60.0f, 6.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.6f);
  pcArte(56.0f, 98.0f, 46.0f, 40.0f, 4.0f, 0, 1.0f, 0);
  pcArte(108.0f, 98.0f, 46.0f, 40.0f, 4.0f, 8, 1.0f, 0);
  pcArte(160.0f, 98.0f, 46.0f, 40.0f, 4.0f, 2, 1.0f, 0);
  pcArte(212.0f, 98.0f, 46.0f, 40.0f, 4.0f, 7, 1.0f, 0);
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_FUNDO_DIN_COR), 14.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_HERO_SINOPSE_TAM(void) {
  int t0 = !(pcV(AJ_HERO_SINOPSE_TAM) > 0.5f);
  int t1 = pcV(AJ_HERO_SINOPSE_TAM) > 0.5f;
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcArte(28.0f, 28.0f, 116.0f, 100.0f, 8.0f, 0, ((t0 ? 1.0f : 0.4f) * 0.45f), 0);
  pcRet(38.0f, 58.0f, 60.0f, 9.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcRet(38.0f, 76.0f, 80.0f, 3.5f, 1.7f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.8f));
  pcRet(38.0f, 84.0f, 72.0f, 3.5f, 1.7f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.8f));
  pcRet(38.0f, 92.0f, 50.0f, 3.5f, 1.7f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.8f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Normal"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 ? 0.2f : 0.035f));
  pcArte(176.0f, 28.0f, 116.0f, 100.0f, 8.0f, 0, ((t1 ? 1.0f : 0.4f) * 0.45f), 0);
  pcRet(186.0f, 46.0f, 60.0f, 9.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.4f));
  pcRet(186.0f, 66.0f, 94.0f, 7.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.8f));
  pcRet(186.0f, 80.0f, 86.0f, 7.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.8f));
  pcRet(186.0f, 94.0f, 60.0f, 7.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.8f));
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Grande"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.5f), (int)(t1 ? 700.0f : 500.0f), 1, NULL);
  if (t1) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_HERO_TRANSICAO(void) {
  int t0 = !(pcV(AJ_HERO_TRANSICAO) > 0.5f);
  int t1 = pcV(AJ_HERO_TRANSICAO) > 0.5f;
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcArte(30.0f, 40.0f, 48.0f, 56.0f, 6.0f, 0, (t0 ? 1.0f : 0.4f), 0);
  pcArte(82.0f, 40.0f, 60.0f, 56.0f, 6.0f, 2, (t0 ? 1.0f : 0.4f), 0);
  pcTraco("M64 110H108", PC_C(NV_C_GLASS_FG), 1.6f, (t0 ? 1.0f : 0.4f));
  pcTraco("M104 106L108 110L104 114", PC_C(NV_C_GLASS_FG), 1.6f, (t0 ? 1.0f : 0.4f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Deslizar"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 ? 0.2f : 0.035f));
  pcArte(182.0f, 40.0f, 104.0f, 56.0f, 6.0f, 0, ((t1 ? 1.0f : 0.4f) * 0.5f), 0);
  pcArte(182.0f, 40.0f, 104.0f, 56.0f, 6.0f, 2, ((t1 ? 1.0f : 0.4f) * 0.5f), 0);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Esmaecer"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.5f), (int)(t1 ? 700.0f : 500.0f), 1, NULL);
  if (t1) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_HERO_LISTA(void) {
  float t0 = ((const float[]){ 10.0f, 5.0f, 20.0f })[pcI(pcV(AJ_HERO_LISTA), 3)];
  pcArte(40.0f, 20.0f, 240.0f, 112.0f, 9.0f, 0, 1.0f, 0);
  pcRet(54.0f, 86.0f, 80.0f, 10.0f, 4.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  if (0.0f < t0) {
    pcDisco(((160.0f - (t0 * 5.0f)) + 5.0f), 146.0f, 4.0f, PC_C(NV_C_ACCENT), 1.0f);
  }
  if (1.0f < t0) {
    pcDisco((((160.0f - (t0 * 5.0f)) + 5.0f) + 10.0f), 146.0f, 2.6f, PC_C(NV_C_GLASS_FG), 0.6f);
  }
  if (2.0f < t0) {
    pcDisco((((160.0f - (t0 * 5.0f)) + 5.0f) + 20.0f), 146.0f, 2.6f, PC_C(NV_C_GLASS_FG), 0.6f);
  }
  if (3.0f < t0) {
    pcDisco((((160.0f - (t0 * 5.0f)) + 5.0f) + 30.0f), 146.0f, 2.6f, PC_C(NV_C_GLASS_FG), 0.6f);
  }
  if (4.0f < t0) {
    pcDisco((((160.0f - (t0 * 5.0f)) + 5.0f) + 40.0f), 146.0f, 2.6f, PC_C(NV_C_GLASS_FG), 0.6f);
  }
  if (5.0f < t0) {
    pcDisco((((160.0f - (t0 * 5.0f)) + 5.0f) + 50.0f), 146.0f, 2.6f, PC_C(NV_C_GLASS_FG), 0.6f);
  }
  if (6.0f < t0) {
    pcDisco((((160.0f - (t0 * 5.0f)) + 5.0f) + 60.0f), 146.0f, 2.6f, PC_C(NV_C_GLASS_FG), 0.6f);
  }
  if (7.0f < t0) {
    pcDisco((((160.0f - (t0 * 5.0f)) + 5.0f) + 70.0f), 146.0f, 2.6f, PC_C(NV_C_GLASS_FG), 0.6f);
  }
  if (8.0f < t0) {
    pcDisco((((160.0f - (t0 * 5.0f)) + 5.0f) + 80.0f), 146.0f, 2.6f, PC_C(NV_C_GLASS_FG), 0.6f);
  }
  if (9.0f < t0) {
    pcDisco((((160.0f - (t0 * 5.0f)) + 5.0f) + 90.0f), 146.0f, 2.6f, PC_C(NV_C_GLASS_FG), 0.6f);
  }
  if (10.0f < t0) {
    pcDisco((((160.0f - (t0 * 5.0f)) + 5.0f) + 100.0f), 146.0f, 2.6f, PC_C(NV_C_GLASS_FG), 0.6f);
  }
  if (11.0f < t0) {
    pcDisco((((160.0f - (t0 * 5.0f)) + 5.0f) + 110.0f), 146.0f, 2.6f, PC_C(NV_C_GLASS_FG), 0.6f);
  }
  if (12.0f < t0) {
    pcDisco((((160.0f - (t0 * 5.0f)) + 5.0f) + 120.0f), 146.0f, 2.6f, PC_C(NV_C_GLASS_FG), 0.6f);
  }
  if (13.0f < t0) {
    pcDisco((((160.0f - (t0 * 5.0f)) + 5.0f) + 130.0f), 146.0f, 2.6f, PC_C(NV_C_GLASS_FG), 0.6f);
  }
  if (14.0f < t0) {
    pcDisco((((160.0f - (t0 * 5.0f)) + 5.0f) + 140.0f), 146.0f, 2.6f, PC_C(NV_C_GLASS_FG), 0.6f);
  }
  if (15.0f < t0) {
    pcDisco((((160.0f - (t0 * 5.0f)) + 5.0f) + 150.0f), 146.0f, 2.6f, PC_C(NV_C_GLASS_FG), 0.6f);
  }
  if (16.0f < t0) {
    pcDisco((((160.0f - (t0 * 5.0f)) + 5.0f) + 160.0f), 146.0f, 2.6f, PC_C(NV_C_GLASS_FG), 0.6f);
  }
  if (17.0f < t0) {
    pcDisco((((160.0f - (t0 * 5.0f)) + 5.0f) + 170.0f), 146.0f, 2.6f, PC_C(NV_C_GLASS_FG), 0.6f);
  }
  if (18.0f < t0) {
    pcDisco((((160.0f - (t0 * 5.0f)) + 5.0f) + 180.0f), 146.0f, 2.6f, PC_C(NV_C_GLASS_FG), 0.6f);
  }
  if (19.0f < t0) {
    pcDisco((((160.0f - (t0 * 5.0f)) + 5.0f) + 190.0f), 146.0f, 2.6f, PC_C(NV_C_GLASS_FG), 0.6f);
  }
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_HERO_LISTA), 14.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_FIL_LIMITE(void) {
  int t0 = 0.0f <= ((pcV(AJ_FIL_LIMITE) * 6.0f) + 0.5f);
  int t1 = 1.0f <= ((pcV(AJ_FIL_LIMITE) * 6.0f) + 0.5f);
  int t2 = 2.0f <= ((pcV(AJ_FIL_LIMITE) * 6.0f) + 0.5f);
  int t3 = 3.0f <= ((pcV(AJ_FIL_LIMITE) * 6.0f) + 0.5f);
  int t4 = 4.0f <= ((pcV(AJ_FIL_LIMITE) * 6.0f) + 0.5f);
  int t5 = 5.0f <= ((pcV(AJ_FIL_LIMITE) * 6.0f) + 0.5f);
  int t6 = 6.0f <= ((pcV(AJ_FIL_LIMITE) * 6.0f) + 0.5f);
  pcRet(37.0f, 15.0f, 246.0f, 142.0f, 10.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcRet(40.0f, 18.0f, 240.0f, 136.0f, 8.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f);
  if (t0) {
    pcArte(50.0f, 24.0f, 38.0f, 15.0f, 4.0f, 0, 1.0f, 0);
    pcArte(94.0f, 24.0f, 38.0f, 15.0f, 4.0f, 8, 1.0f, 0);
    pcArte(138.0f, 24.0f, 38.0f, 15.0f, 4.0f, 2, 1.0f, 0);
    pcArte(182.0f, 24.0f, 38.0f, 15.0f, 4.0f, 7, 1.0f, 0);
    pcArte(226.0f, 24.0f, 38.0f, 15.0f, 4.0f, 5, 1.0f, 0);
  }
  if (t1) {
    pcArte(50.0f, 42.5f, 38.0f, 15.0f, 4.0f, 0, 1.0f, 0);
    pcArte(94.0f, 42.5f, 38.0f, 15.0f, 4.0f, 8, 1.0f, 0);
    pcArte(138.0f, 42.5f, 38.0f, 15.0f, 4.0f, 2, 1.0f, 0);
    pcArte(182.0f, 42.5f, 38.0f, 15.0f, 4.0f, 7, 1.0f, 0);
    pcArte(226.0f, 42.5f, 38.0f, 15.0f, 4.0f, 5, 1.0f, 0);
  }
  if (t2) {
    pcArte(50.0f, 61.0f, 38.0f, 15.0f, 4.0f, 0, 1.0f, 0);
    pcArte(94.0f, 61.0f, 38.0f, 15.0f, 4.0f, 8, 1.0f, 0);
    pcArte(138.0f, 61.0f, 38.0f, 15.0f, 4.0f, 2, 1.0f, 0);
    pcArte(182.0f, 61.0f, 38.0f, 15.0f, 4.0f, 7, 1.0f, 0);
    pcArte(226.0f, 61.0f, 38.0f, 15.0f, 4.0f, 5, 1.0f, 0);
  }
  if (t3) {
    pcArte(50.0f, 79.5f, 38.0f, 15.0f, 4.0f, 0, 1.0f, 0);
    pcArte(94.0f, 79.5f, 38.0f, 15.0f, 4.0f, 8, 1.0f, 0);
    pcArte(138.0f, 79.5f, 38.0f, 15.0f, 4.0f, 2, 1.0f, 0);
    pcArte(182.0f, 79.5f, 38.0f, 15.0f, 4.0f, 7, 1.0f, 0);
    pcArte(226.0f, 79.5f, 38.0f, 15.0f, 4.0f, 5, 1.0f, 0);
  }
  if (t4) {
    pcArte(50.0f, 98.0f, 38.0f, 15.0f, 4.0f, 0, 1.0f, 0);
    pcArte(94.0f, 98.0f, 38.0f, 15.0f, 4.0f, 8, 1.0f, 0);
    pcArte(138.0f, 98.0f, 38.0f, 15.0f, 4.0f, 2, 1.0f, 0);
    pcArte(182.0f, 98.0f, 38.0f, 15.0f, 4.0f, 7, 1.0f, 0);
    pcArte(226.0f, 98.0f, 38.0f, 15.0f, 4.0f, 5, 1.0f, 0);
  }
  if (t5) {
    pcArte(50.0f, 116.5f, 38.0f, 15.0f, 4.0f, 0, 1.0f, 0);
    pcArte(94.0f, 116.5f, 38.0f, 15.0f, 4.0f, 8, 1.0f, 0);
    pcArte(138.0f, 116.5f, 38.0f, 15.0f, 4.0f, 2, 1.0f, 0);
    pcArte(182.0f, 116.5f, 38.0f, 15.0f, 4.0f, 7, 1.0f, 0);
    pcArte(226.0f, 116.5f, 38.0f, 15.0f, 4.0f, 5, 1.0f, 0);
  }
  if (t6) {
    pcArte(50.0f, 135.0f, 38.0f, 15.0f, 4.0f, 0, 1.0f, 0);
    pcArte(94.0f, 135.0f, 38.0f, 15.0f, 4.0f, 8, 1.0f, 0);
    pcArte(138.0f, 135.0f, 38.0f, 15.0f, 4.0f, 2, 1.0f, 0);
    pcArte(182.0f, 135.0f, 38.0f, 15.0f, 4.0f, 7, 1.0f, 0);
    pcArte(226.0f, 135.0f, 38.0f, 15.0f, 4.0f, 5, 1.0f, 0);
  }
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_FIL_LIMITE), 14.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_ITENS_FILEIRA(void) {
  float t0 = ((const float[]){ 12.0f, 18.0f, 24.0f })[pcI(pcV(AJ_ITENS_FILEIRA), 3)];
  pcRet(28.0f, 28.0f, 28.0f, 36.0f, 4.0f, (0.0f < t0 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (0.0f < t0 ? 0.85f : 0.07f));
  pcRet(61.5f, 28.0f, 28.0f, 36.0f, 4.0f, (1.0f < t0 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (1.0f < t0 ? 0.85f : 0.07f));
  pcRet(95.0f, 28.0f, 28.0f, 36.0f, 4.0f, (2.0f < t0 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (2.0f < t0 ? 0.85f : 0.07f));
  pcRet(128.5f, 28.0f, 28.0f, 36.0f, 4.0f, (3.0f < t0 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (3.0f < t0 ? 0.85f : 0.07f));
  pcRet(162.0f, 28.0f, 28.0f, 36.0f, 4.0f, (4.0f < t0 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (4.0f < t0 ? 0.85f : 0.07f));
  pcRet(195.5f, 28.0f, 28.0f, 36.0f, 4.0f, (5.0f < t0 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (5.0f < t0 ? 0.85f : 0.07f));
  pcRet(229.0f, 28.0f, 28.0f, 36.0f, 4.0f, (6.0f < t0 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (6.0f < t0 ? 0.85f : 0.07f));
  pcRet(262.5f, 28.0f, 28.0f, 36.0f, 4.0f, (7.0f < t0 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (7.0f < t0 ? 0.85f : 0.07f));
  pcRet(28.0f, 70.0f, 28.0f, 36.0f, 4.0f, (8.0f < t0 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (8.0f < t0 ? 0.85f : 0.07f));
  pcRet(61.5f, 70.0f, 28.0f, 36.0f, 4.0f, (9.0f < t0 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (9.0f < t0 ? 0.85f : 0.07f));
  pcRet(95.0f, 70.0f, 28.0f, 36.0f, 4.0f, (10.0f < t0 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (10.0f < t0 ? 0.85f : 0.07f));
  pcRet(128.5f, 70.0f, 28.0f, 36.0f, 4.0f, (11.0f < t0 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (11.0f < t0 ? 0.85f : 0.07f));
  pcRet(162.0f, 70.0f, 28.0f, 36.0f, 4.0f, (12.0f < t0 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (12.0f < t0 ? 0.85f : 0.07f));
  pcRet(195.5f, 70.0f, 28.0f, 36.0f, 4.0f, (13.0f < t0 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (13.0f < t0 ? 0.85f : 0.07f));
  pcRet(229.0f, 70.0f, 28.0f, 36.0f, 4.0f, (14.0f < t0 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (14.0f < t0 ? 0.85f : 0.07f));
  pcRet(262.5f, 70.0f, 28.0f, 36.0f, 4.0f, (15.0f < t0 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (15.0f < t0 ? 0.85f : 0.07f));
  pcRet(28.0f, 112.0f, 28.0f, 36.0f, 4.0f, (16.0f < t0 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (16.0f < t0 ? 0.85f : 0.07f));
  pcRet(61.5f, 112.0f, 28.0f, 36.0f, 4.0f, (17.0f < t0 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (17.0f < t0 ? 0.85f : 0.07f));
  pcRet(95.0f, 112.0f, 28.0f, 36.0f, 4.0f, (18.0f < t0 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (18.0f < t0 ? 0.85f : 0.07f));
  pcRet(128.5f, 112.0f, 28.0f, 36.0f, 4.0f, (19.0f < t0 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (19.0f < t0 ? 0.85f : 0.07f));
  pcRet(162.0f, 112.0f, 28.0f, 36.0f, 4.0f, (20.0f < t0 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (20.0f < t0 ? 0.85f : 0.07f));
  pcRet(195.5f, 112.0f, 28.0f, 36.0f, 4.0f, (21.0f < t0 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (21.0f < t0 ? 0.85f : 0.07f));
  pcRet(229.0f, 112.0f, 28.0f, 36.0f, 4.0f, (22.0f < t0 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (22.0f < t0 ? 0.85f : 0.07f));
  pcRet(262.5f, 112.0f, 28.0f, 36.0f, 4.0f, (23.0f < t0 ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (23.0f < t0 ? 0.85f : 0.07f));
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_ITENS_FILEIRA), 18.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_TITULO_FIL(void) {
  int t0 = (pcV(AJ_TITULO_FIL) > -0.5f && (pcV(AJ_TITULO_FIL) < 0.5f));
  int t1 = (pcV(AJ_TITULO_FIL) > 0.5f && (pcV(AJ_TITULO_FIL) < 1.5f));
  int t2 = (pcV(AJ_TITULO_FIL) > 1.5f && (pcV(AJ_TITULO_FIL) < 2.5f));
  int t3 = (pcV(AJ_TITULO_FIL) > 2.5f && (pcV(AJ_TITULO_FIL) < 3.5f));
  pcRet(37.0f, 15.0f, 246.0f, 142.0f, 10.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcRet(40.0f, 18.0f, 240.0f, 136.0f, 8.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f);
  if (t0) {
    pcTexto(54.0f, 40.0f, 150.0f, i18n("Em alta"), 16.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  }
  if (t1) {
    pcRet(52.0f, 36.0f, 82.0f, 24.0f, 12.0f, PC_C(NV_C_GLASS_FG), 0.16f);
    pcTexto(52.0f, 41.0f, 82.0f, i18n("Em alta"), 14.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  }
  if (t2) {
    pcTexto(54.0f, 32.0f, 150.0f, i18n("Filmes"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 600, 0, NULL);
    pcTexto(54.0f, 44.0f, 150.0f, i18n("Em alta"), 18.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  }
  if (t3) {
    pcRet(54.0f, 38.0f, 4.0f, 21.0f, 2.0f, PC_C(NV_C_ACCENT), 1.0f);
    pcTexto(66.0f, 40.0f, 150.0f, i18n("Em alta"), 16.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  }
  pcArte(54.0f, 78.0f, 48.0f, 62.0f, 4.0f, 0, 1.0f, 0);
  pcArte(108.0f, 78.0f, 48.0f, 62.0f, 4.0f, 8, 1.0f, 0);
  pcArte(162.0f, 78.0f, 48.0f, 62.0f, 4.0f, 2, 1.0f, 0);
  pcArte(216.0f, 78.0f, 48.0f, 62.0f, 4.0f, 7, 1.0f, 0);
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_TITULO_FIL), 14.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_PALCO_FUNDO(void) {
  int t0 = (pcV(AJ_PALCO_FUNDO) > -0.5f && (pcV(AJ_PALCO_FUNDO) < 0.5f));
  int t1 = (pcV(AJ_PALCO_FUNDO) > 0.5f && (pcV(AJ_PALCO_FUNDO) < 1.5f));
  int t2 = (pcV(AJ_PALCO_FUNDO) > 1.5f && (pcV(AJ_PALCO_FUNDO) < 2.5f));
  int t4 = (pcV(AJ_PALCO_FUNDO) > 3.5f && (pcV(AJ_PALCO_FUNDO) < 4.5f));
  int t5 = (pcV(AJ_PALCO_FUNDO) > 4.5f && (pcV(AJ_PALCO_FUNDO) < 5.5f));
  int t6 = (pcV(AJ_PALCO_FUNDO) > 5.5f && (pcV(AJ_PALCO_FUNDO) < 6.5f));
  pcRet(37.0f, 15.0f, 246.0f, 142.0f, 10.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcRet(40.0f, 18.0f, 240.0f, 136.0f, 8.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f);
  if (t0) {
    pcArte(40.0f, 18.0f, 240.0f, 136.0f, 8.0f, 0, 1.0f, 0);
    pcRet(40.0f, 86.0f, 240.0f, 68.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.8f);
  }
  if (t1) {
    pcArte(40.0f, 18.0f, 240.0f, 136.0f, 8.0f, 0, 0.6f, 0);
  }
  if (t2) {
    pcArte(40.0f, 18.0f, 240.0f, 136.0f, 8.0f, 0, 1.0f, 0);
  }
  if (t4) {
    pcDisco(110.0f, 74.0f, 50.0f, PC_C(NV_C_ACCENT), 0.35f);
    pcDisco(206.0f, 86.0f, 58.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.3f);
  }
  if (t5) {
    pcArte(40.0f, 18.0f, 78.0f, 136.0f, 5.0f, 0, 0.75f, 0);
    pcArte(121.0f, 18.0f, 78.0f, 136.0f, 5.0f, 2, 0.75f, 0);
    pcArte(202.0f, 18.0f, 78.0f, 136.0f, 5.0f, 8, 0.75f, 0);
  }
  if (t6) {
    pcArte(110.0f, 18.0f, 100.0f, 136.0f, 4.0f, 1, 1.0f, 0);
  }
  pcArte(54.0f, 112.0f, 48.0f, 34.0f, 4.0f, 0, 1.0f, 0);
  pcArte(108.0f, 112.0f, 48.0f, 34.0f, 4.0f, 8, 1.0f, 0);
  pcArte(162.0f, 112.0f, 48.0f, 34.0f, 4.0f, 2, 1.0f, 0);
  pcArte(216.0f, 112.0f, 48.0f, 34.0f, 4.0f, 7, 1.0f, 0);
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_PALCO_FUNDO), 14.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_ABAS_ESTILO(void) {
  int t0 = (pcV(AJ_ABAS_ESTILO) > -0.5f && (pcV(AJ_ABAS_ESTILO) < 0.5f));
  int t1 = (pcV(AJ_ABAS_ESTILO) > 0.5f && (pcV(AJ_ABAS_ESTILO) < 1.5f));
  int t2 = (pcV(AJ_ABAS_ESTILO) > 1.5f && (pcV(AJ_ABAS_ESTILO) < 2.5f));
  int t3 = (pcV(AJ_ABAS_ESTILO) > 2.5f && (pcV(AJ_ABAS_ESTILO) < 3.5f));
  int t4 = (pcV(AJ_ABAS_ESTILO) > 3.5f && (pcV(AJ_ABAS_ESTILO) < 4.5f));
  pcRet(37.0f, 15.0f, 246.0f, 142.0f, 10.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcRet(40.0f, 18.0f, 240.0f, 136.0f, 8.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f);
  if (t0) {
    pcRet(54.0f, 30.0f, 60.0f, 18.0f, 9.0f, PC_C(NV_C_GLASS_FG), 1.0f);
    pcRet(66.0f, 37.0f, 36.0f, 4.0f, 2.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.8f);
    pcRet(120.0f, 30.0f, 60.0f, 18.0f, 9.0f, PC_C(NV_C_GLASS_FG), 0.12f);
    pcRet(132.0f, 37.0f, 36.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.8f);
    pcRet(186.0f, 30.0f, 60.0f, 18.0f, 9.0f, PC_C(NV_C_GLASS_FG), 0.12f);
    pcRet(198.0f, 37.0f, 36.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.8f);
  }
  if (t1) {
    pcRet(54.0f, 28.0f, 90.0f, 20.0f, 7.0f, PC_C(NV_C_GLASS_FG), 0.16f);
    pcRet(64.0f, 36.0f, 46.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
    pcIcone("aj_chevron-down", 122.0f, 31.0f, 14.0f, PC_C(NV_C_GLASS_FG), 1.0f);
    pcRet(54.0f, 50.0f, 90.0f, 38.0f, 7.0f, PC_C(NV_C_GLASS_FG), 0.1f);
  }
  if (t2) {
    pcRet(90.0f, 132.0f, 140.0f, 16.0f, 8.0f, PC_C(NV_C_GLASS_FG), 0.18f);
    pcRet(102.0f, 138.0f, 30.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
    pcRet(144.0f, 138.0f, 30.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.4f);
    pcRet(186.0f, 138.0f, 30.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.4f);
  }
  if (t3) {
    pcDisco(150.0f, 146.0f, 3.0f, PC_C(NV_C_GLASS_FG), 1.0f);
    pcDisco(160.0f, 146.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.4f);
    pcDisco(170.0f, 146.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.4f);
  }
  if (t4) {
    pcRet(40.0f, 18.0f, 240.0f, 20.0f, 6.0f, PC_C(NV_C_GLASS_FG), 0.12f);
    pcRet(60.0f, 26.0f, 46.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
    pcRet(130.0f, 26.0f, 46.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.4f);
    pcRet(200.0f, 26.0f, 46.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.4f);
  }
  pcArte(54.0f, 60.0f, 48.0f, 62.0f, 4.0f, 0, 1.0f, 0);
  pcArte(108.0f, 60.0f, 48.0f, 62.0f, 4.0f, 8, 1.0f, 0);
  pcArte(162.0f, 60.0f, 48.0f, 62.0f, 4.0f, 2, 1.0f, 0);
  pcArte(216.0f, 60.0f, 48.0f, 62.0f, 4.0f, 7, 1.0f, 0);
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_ABAS_ESTILO), 14.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_AMIGOS_ESTILO(void) {
  int t0 = (pcV(AJ_AMIGOS_ESTILO) > -0.5f && (pcV(AJ_AMIGOS_ESTILO) < 0.5f));
  int t1 = (pcV(AJ_AMIGOS_ESTILO) > 0.5f && (pcV(AJ_AMIGOS_ESTILO) < 1.5f));
  int t2 = (pcV(AJ_AMIGOS_ESTILO) > 1.5f && (pcV(AJ_AMIGOS_ESTILO) < 2.5f));
  pcRet(37.0f, 15.0f, 246.0f, 142.0f, 10.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcRet(40.0f, 18.0f, 240.0f, 136.0f, 8.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f);
  if (t0) {
    pcArte(54.0f, 44.0f, 48.0f, 66.0f, 4.0f, 0, 1.0f, 0);
    pcArte(108.0f, 44.0f, 48.0f, 66.0f, 4.0f, 8, 1.0f, 0);
    pcArte(162.0f, 44.0f, 48.0f, 66.0f, 4.0f, 2, 1.0f, 0);
    pcArte(216.0f, 44.0f, 48.0f, 66.0f, 4.0f, 7, 1.0f, 0);
    pcDisco(94.0f, 112.0f, 8.0f, PC_C(NV_C_AVATAR_VIOLET), 1.0f);
    pcDisco(148.0f, 112.0f, 8.0f, PC_C(NV_C_PROFILE_3), 1.0f);
    pcDisco(202.0f, 112.0f, 8.0f, PC_C(NV_C_PROFILE_4), 1.0f);
    pcDisco(256.0f, 112.0f, 8.0f, PC_C(NV_C_ACCENT), 1.0f);
  }
  if (t1) {
    pcTexto(54.0f, 34.0f, 50.0f, i18n("Hoje"), 10.0f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 0, NULL);
    pcArte(110.0f, 28.0f, 46.0f, 30.0f, 4.0f, 0, 1.0f, 0);
    pcArte(162.0f, 28.0f, 46.0f, 30.0f, 4.0f, 8, 1.0f, 0);
    pcArte(214.0f, 28.0f, 46.0f, 30.0f, 4.0f, 2, 1.0f, 0);
    pcTexto(54.0f, 72.0f, 50.0f, i18n("Ontem"), 10.0f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 0, NULL);
    pcArte(110.0f, 66.0f, 46.0f, 30.0f, 4.0f, 0, 1.0f, 0);
    pcArte(162.0f, 66.0f, 46.0f, 30.0f, 4.0f, 8, 1.0f, 0);
    pcArte(214.0f, 66.0f, 46.0f, 30.0f, 4.0f, 2, 1.0f, 0);
    pcTexto(54.0f, 110.0f, 50.0f, i18n("Sexta"), 10.0f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 0, NULL);
    pcArte(110.0f, 104.0f, 46.0f, 30.0f, 4.0f, 0, 1.0f, 0);
    pcArte(162.0f, 104.0f, 46.0f, 30.0f, 4.0f, 8, 1.0f, 0);
    pcArte(214.0f, 104.0f, 46.0f, 30.0f, 4.0f, 2, 1.0f, 0);
  }
  if (t2) {
    pcDisco(66.0f, 43.0f, 12.0f, PC_C(NV_C_AVATAR_VIOLET), 1.0f);
    pcArte(94.0f, 28.0f, 46.0f, 30.0f, 4.0f, 0, 1.0f, 0);
    pcArte(146.0f, 28.0f, 46.0f, 30.0f, 4.0f, 8, 1.0f, 0);
    pcArte(198.0f, 28.0f, 46.0f, 30.0f, 4.0f, 2, 1.0f, 0);
    pcDisco(66.0f, 81.0f, 12.0f, PC_C(NV_C_PROFILE_3), 1.0f);
    pcArte(94.0f, 66.0f, 46.0f, 30.0f, 4.0f, 0, 1.0f, 0);
    pcArte(146.0f, 66.0f, 46.0f, 30.0f, 4.0f, 8, 1.0f, 0);
    pcArte(198.0f, 66.0f, 46.0f, 30.0f, 4.0f, 2, 1.0f, 0);
    pcDisco(66.0f, 119.0f, 12.0f, PC_C(NV_C_PROFILE_4), 1.0f);
    pcArte(94.0f, 104.0f, 46.0f, 30.0f, 4.0f, 0, 1.0f, 0);
    pcArte(146.0f, 104.0f, 46.0f, 30.0f, 4.0f, 8, 1.0f, 0);
    pcArte(198.0f, 104.0f, 46.0f, 30.0f, 4.0f, 2, 1.0f, 0);
  }
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_AMIGOS_ESTILO), 14.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_CW_ESTILO(void) {
  int t0 = (pcV(AJ_CW_ESTILO) > -0.5f && (pcV(AJ_CW_ESTILO) < 0.5f));
  int t1 = (pcV(AJ_CW_ESTILO) > 0.5f && (pcV(AJ_CW_ESTILO) < 1.5f));
  int t2 = (pcV(AJ_CW_ESTILO) > 1.5f && (pcV(AJ_CW_ESTILO) < 2.5f));
  if (t0) {
    pcArte(34.0f, 44.0f, 78.0f, 78.0f, 8.0f, 0, 1.0f, 0);
    pcRet(34.0f, 128.0f, 78.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.2f);
    pcRet(34.0f, 128.0f, 50.0f, 4.0f, 2.0f, PC_C(NV_C_ACCENT), 1.0f);
    pcArte(122.0f, 44.0f, 78.0f, 78.0f, 8.0f, 8, 1.0f, 0);
    pcRet(122.0f, 128.0f, 78.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.2f);
    pcRet(122.0f, 128.0f, 30.0f, 4.0f, 2.0f, PC_C(NV_C_ACCENT), 1.0f);
    pcArte(210.0f, 44.0f, 78.0f, 78.0f, 8.0f, 2, 1.0f, 0);
    pcRet(210.0f, 128.0f, 78.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.2f);
    pcRet(210.0f, 128.0f, 64.0f, 4.0f, 2.0f, PC_C(NV_C_ACCENT), 1.0f);
  }
  if (t1) {
    pcRet(28.0f, 54.0f, 128.0f, 60.0f, 9.0f, PC_C(NV_C_GLASS_FG), 0.09f);
    pcArte(32.0f, 58.0f, 62.0f, 52.0f, 6.0f, 0, 1.0f, 0);
    pcRet(102.0f, 70.0f, 44.0f, 6.0f, 3.0f, PC_C(NV_C_GLASS_FG), 1.0f);
    pcRet(102.0f, 84.0f, 44.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.2f);
    pcRet(102.0f, 84.0f, 28.0f, 4.0f, 2.0f, PC_C(NV_C_ACCENT), 1.0f);
    pcRet(164.0f, 54.0f, 128.0f, 60.0f, 9.0f, PC_C(NV_C_GLASS_FG), 0.09f);
    pcArte(168.0f, 58.0f, 62.0f, 52.0f, 6.0f, 8, 1.0f, 0);
    pcRet(238.0f, 70.0f, 44.0f, 6.0f, 3.0f, PC_C(NV_C_GLASS_FG), 1.0f);
    pcRet(238.0f, 84.0f, 44.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.2f);
    pcRet(238.0f, 84.0f, 16.0f, 4.0f, 2.0f, PC_C(NV_C_ACCENT), 1.0f);
  }
  if (t2) {
    pcArte(36.0f, 34.0f, 56.0f, 84.0f, 7.0f, 1, 1.0f, 0);
    pcRet(36.0f, 124.0f, 56.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.2f);
    pcRet(36.0f, 124.0f, 36.0f, 4.0f, 2.0f, PC_C(NV_C_ACCENT), 1.0f);
    pcArte(100.0f, 34.0f, 56.0f, 84.0f, 7.0f, 3, 1.0f, 0);
    pcRet(100.0f, 124.0f, 56.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.2f);
    pcRet(100.0f, 124.0f, 20.0f, 4.0f, 2.0f, PC_C(NV_C_ACCENT), 1.0f);
    pcArte(164.0f, 34.0f, 56.0f, 84.0f, 7.0f, 4, 1.0f, 0);
    pcRet(164.0f, 124.0f, 56.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.2f);
    pcRet(164.0f, 124.0f, 46.0f, 4.0f, 2.0f, PC_C(NV_C_ACCENT), 1.0f);
    pcArte(228.0f, 34.0f, 56.0f, 84.0f, 7.0f, 5, 1.0f, 0);
    pcRet(228.0f, 124.0f, 56.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.2f);
    pcRet(228.0f, 124.0f, 12.0f, 4.0f, 2.0f, PC_C(NV_C_ACCENT), 1.0f);
  }
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_CW_ESTILO), 14.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_CW_ORDEM(void) {
  int t0 = (pcV(AJ_CW_ORDEM) > -0.5f && (pcV(AJ_CW_ORDEM) < 0.5f));
  int t1 = (pcV(AJ_CW_ORDEM) > 0.5f && (pcV(AJ_CW_ORDEM) < 1.5f));
  int t2 = (pcV(AJ_CW_ORDEM) > 1.5f && (pcV(AJ_CW_ORDEM) < 2.5f));
  if (t0) {
    pcArte(26.0f, 48.0f, 62.0f, 62.0f, 7.0f, 0, 1.0f, 0);
    pcTexto(26.0f, 116.0f, 62.0f, i18n("Hoje"), 10.0f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 1, NULL);
    pcArte(94.0f, 48.0f, 62.0f, 62.0f, 7.0f, 8, 1.0f, 0);
    pcTexto(94.0f, 116.0f, 62.0f, i18n("Ontem"), 10.0f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 1, NULL);
    pcArte(162.0f, 48.0f, 62.0f, 62.0f, 7.0f, 2, 1.0f, 0);
    pcTexto(162.0f, 116.0f, 62.0f, i18n("Sexta"), 10.0f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 1, NULL);
    pcArte(230.0f, 48.0f, 62.0f, 62.0f, 7.0f, 7, 1.0f, 0);
    pcTexto(230.0f, 116.0f, 62.0f, i18n("Quinta"), 10.0f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 1, NULL);
  }
  if (t1) {
    pcArte(26.0f, 48.0f, 62.0f, 62.0f, 7.0f, 7, 1.0f, 0);
    pcTexto(22.0f, 116.0f, 70.0f, i18n("Episódio novo"), 10.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
    pcBorda(26.0f, 48.0f, 62.0f, 62.0f, 7.0f, PC_C(NV_C_ACCENT), 2.0f, 1.0f);
    pcArte(94.0f, 48.0f, 62.0f, 62.0f, 7.0f, 0, 1.0f, 0);
    pcTexto(90.0f, 116.0f, 70.0f, i18n("Hoje"), 10.0f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 1, NULL);
    pcArte(162.0f, 48.0f, 62.0f, 62.0f, 7.0f, 8, 1.0f, 0);
    pcTexto(158.0f, 116.0f, 70.0f, i18n("Ontem"), 10.0f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 1, NULL);
    pcArte(230.0f, 48.0f, 62.0f, 62.0f, 7.0f, 2, 1.0f, 0);
    pcTexto(226.0f, 116.0f, 70.0f, i18n("Sexta"), 10.0f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 1, NULL);
  }
  if (t2) {
    pcArte(26.0f, 48.0f, 60.0f, 62.0f, 7.0f, 0, 1.0f, 0);
    pcArte(92.0f, 48.0f, 60.0f, 62.0f, 7.0f, 8, 1.0f, 0);
    pcRet(163.0f, 42.0f, 1.5f, 84.0f, 0.7f, PC_C(NV_C_GLASS_FG), 0.3f);
    pcArte(172.0f, 48.0f, 60.0f, 62.0f, 7.0f, 2, 0.5f, 0);
    pcArte(238.0f, 48.0f, 60.0f, 62.0f, 7.0f, 7, 0.5f, 0);
    pcTexto(172.0f, 116.0f, 126.0f, i18n("Em breve"), 10.0f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 1, NULL);
    pcTexto(26.0f, 116.0f, 126.0f, i18n("Agora"), 10.0f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 1, NULL);
  }
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_CW_ORDEM), 14.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_CW_OK(void) {
  int t0 = !(pcV(AJ_CW_OK) > 0.5f);
  int t1 = pcV(AJ_CW_OK) > 0.5f;
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(34.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t0 ? 1.0f : 0.4f));
  pcArte(36.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t0 ? 1.0f : 0.4f), 0);
  pcDisco(86.0f, 70.0f, 15.0f, PC_C(NV_C_AJ_FOCO_TINTA), ((t0 ? 1.0f : 0.4f) * 0.6f));
  pcArea("M81 62L94 70L81 78Z", PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Retomar"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 ? 0.2f : 0.035f));
  pcRet(182.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), ((t1 ? 1.0f : 0.4f) * 0.6f));
  pcArte(184.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, ((t1 ? 1.0f : 0.4f) * 0.6f), 0);
  pcRet(192.0f, 56.0f, 54.0f, 8.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.4f));
  pcRet(192.0f, 70.0f, 70.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.6f));
  pcRet(192.0f, 80.0f, 34.0f, 11.0f, 5.0f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.4f));
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Abrir página"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.5f), (int)(t1 ? 700.0f : 500.0f), 1, NULL);
  if (t1) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_CW_RETIDO_TAMBEM(void) {
  int t0 = !(pcV(AJ_CW_RETIDO_TAMBEM) != 0.0f);
  float t1 = pcV(AJ_CW_RETIDO_TAMBEM);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(76.0f, 28.0f, 66.0f, 20.0f, 10.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.16f));
  pcArte(80.0f, 31.0f, 22.0f, 14.0f, 4.0f, 0, (t0 ? 1.0f : 0.4f), 0);
  pcTexto(30.0f, 60.0f, 112.0f, i18n("Continuar"), 9.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.8f), 600, 0, NULL);
  pcArte(30.0f, 74.0f, 34.0f, 42.0f, 4.0f, 8, (t0 ? 1.0f : 0.4f), 0);
  pcArte(69.0f, 74.0f, 34.0f, 42.0f, 4.0f, 2, (t0 ? 1.0f : 0.4f), 0);
  pcArte(108.0f, 74.0f, 34.0f, 42.0f, 4.0f, 7, (t0 ? 1.0f : 0.4f), 0);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(224.0f, 28.0f, 66.0f, 20.0f, 10.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.16f));
  pcArte(228.0f, 31.0f, 22.0f, 14.0f, 4.0f, 0, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcTexto(178.0f, 60.0f, 112.0f, i18n("Continuar"), 9.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.8f), 600, 0, NULL);
  pcArte(178.0f, 74.0f, 34.0f, 42.0f, 4.0f, 0, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcArte(217.0f, 74.0f, 34.0f, 42.0f, 4.0f, 8, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcArte(256.0f, 74.0f, 34.0f, 42.0f, 4.0f, 2, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_CW_FURTHEST(void) {
  int t0 = !(pcV(AJ_CW_FURTHEST) != 0.0f);
  float t1 = pcV(AJ_CW_FURTHEST);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(32.0f, 36.0f, 32.0f, 30.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.3f));
  pcTexto(32.0f, 44.0f, 32.0f, "1", 13.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 700, 1, NULL);
  pcRet(69.0f, 36.0f, 32.0f, 30.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.08f));
  pcTexto(69.0f, 44.0f, 32.0f, "2", 13.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 700, 1, NULL);
  pcRet(106.0f, 36.0f, 32.0f, 30.0f, 6.0f, PC_C(NV_C_ACCENT), (t0 ? 1.0f : 0.4f));
  pcTexto(106.0f, 44.0f, 32.0f, "3", 13.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 700, 1, NULL);
  pcRet(32.0f, 73.0f, 32.0f, 30.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.08f));
  pcTexto(32.0f, 81.0f, 32.0f, "4", 13.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 700, 1, NULL);
  pcRet(69.0f, 73.0f, 32.0f, 30.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.3f));
  pcTexto(69.0f, 81.0f, 32.0f, "5", 13.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 700, 1, NULL);
  pcRet(106.0f, 73.0f, 32.0f, 30.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.08f));
  pcTexto(106.0f, 81.0f, 32.0f, "6", 13.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 700, 1, NULL);
  pcTexto(26.0f, 111.0f, 120.0f, i18n("Próximo episódio"), 9.5f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(180.0f, 36.0f, 32.0f, 30.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.3f));
  pcTexto(180.0f, 44.0f, 32.0f, "1", 13.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcRet(217.0f, 36.0f, 32.0f, 30.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.08f));
  pcTexto(217.0f, 44.0f, 32.0f, "2", 13.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcRet(254.0f, 36.0f, 32.0f, 30.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.08f));
  pcTexto(254.0f, 44.0f, 32.0f, "3", 13.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcRet(180.0f, 73.0f, 32.0f, 30.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.08f));
  pcTexto(180.0f, 81.0f, 32.0f, "4", 13.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcRet(217.0f, 73.0f, 32.0f, 30.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.3f));
  pcTexto(217.0f, 81.0f, 32.0f, "5", 13.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcRet(254.0f, 73.0f, 32.0f, 30.0f, 6.0f, PC_C(NV_C_ACCENT), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(254.0f, 81.0f, 32.0f, "6", 13.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcTexto(174.0f, 111.0f, 120.0f, i18n("Próximo episódio"), 9.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_CW_FONTE(void) {
  float t0 = pcOuN((float)(pcV(AJ_CW_FONTE) < 0.5f), (float)(pcV(AJ_CW_FONTE) == 1.0f));
  float t1 = pcOuN((float)(pcV(AJ_CW_FONTE) < 0.5f), (float)(pcV(AJ_CW_FONTE) == 2.0f));
  float t2 = pcOuN((float)(pcV(AJ_CW_FONTE) < 0.5f), (float)(pcV(AJ_CW_FONTE) == 3.0f));
  pcRet(40.0f, 28.0f, 240.0f, 33.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t0 != 0.0f ? 0.13f : 0.04f));
  pcIcone("aj_cloud", 52.0f, 34.5f, 20.0f, PC_C(NV_C_GLASS_FG), (t0 != 0.0f ? 1.0f : 0.35f));
  pcTexto(84.0f, 37.5f, 130.0f, i18n("Conta Nuvio"), 12.5f, PC_C(NV_C_GLASS_FG), (t0 != 0.0f ? 1.0f : 0.35f), 600, 0, NULL);
  if (t0 != 0.0f) {
    pcDisco(262.0f, 44.5f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
    pcTraco("M259 44.5L261 47.1L265.4 41.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  }
  pcRet(40.0f, 68.0f, 240.0f, 33.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.13f : 0.04f));
  pcIcone("aj_history", 52.0f, 74.5f, 20.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.35f));
  pcTexto(84.0f, 77.5f, 130.0f, i18n("Trakt"), 12.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.35f), 600, 0, NULL);
  if (t1 != 0.0f) {
    pcDisco(262.0f, 84.5f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
    pcTraco("M259 84.5L261 87.1L265.4 81.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  }
  pcRet(40.0f, 108.0f, 240.0f, 33.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t2 != 0.0f ? 0.13f : 0.04f));
  pcIcone("aj_circle-check", 52.0f, 114.5f, 20.0f, PC_C(NV_C_GLASS_FG), (t2 != 0.0f ? 1.0f : 0.35f));
  pcTexto(84.0f, 117.5f, 130.0f, i18n("Simkl"), 12.5f, PC_C(NV_C_GLASS_FG), (t2 != 0.0f ? 1.0f : 0.35f), 600, 0, NULL);
  if (t2 != 0.0f) {
    pcDisco(262.0f, 124.5f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
    pcTraco("M259 124.5L261 127.1L265.4 121.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  }
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_CW_FONTE), 14.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_RAIL_BLUR(void) {
  int t0 = !(pcV(AJ_RAIL_BLUR) != 0.0f);
  float t1 = pcV(AJ_RAIL_BLUR);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(34.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t0 ? 1.0f : 0.4f));
  pcArte(36.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t0 ? 1.0f : 0.4f), 0);
  pcRet(36.0f, 40.0f, 22.0f, 60.0f, 4.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t0 ? 1.0f : 0.4f));
  pcDisco(47.0f, 50.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcDisco(47.0f, 63.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcDisco(47.0f, 76.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcDisco(47.0f, 89.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(182.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t1 != 0.0f ? 1.0f : 0.4f));
  pcArte(184.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcRet(184.0f, 40.0f, 22.0f, 60.0f, 4.0f, PC_C(NV_C_AJ_FOCO_TINTA), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.35f));
  pcDisco(195.0f, 50.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcDisco(195.0f, 63.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcDisco(195.0f, 76.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcDisco(195.0f, 89.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_MIC_BUSCA(void) {
  int t0 = pcV(AJ_MIC_BUSCA) > -0.5f;
  float t1 = (t0 ? (float)(pcV(AJ_MIC_BUSCA) < 0.5f) : 0.0f);
  int t2 = pcV(AJ_MIC_BUSCA) > 0.5f;
  float t3 = (t2 ? (float)(pcV(AJ_MIC_BUSCA) < 1.5f) : 0.0f);
  int t4 = pcV(AJ_MIC_BUSCA) > 1.5f;
  float t5 = (t4 ? (float)(pcV(AJ_MIC_BUSCA) < 2.5f) : 0.0f);
  pcRet(16.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(24.0f, 54.0f, 76.0f, 28.0f, 14.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.12f));
  pcIcone("aj_search", 32.0f, 60.0f, 16.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcIcone("aj_mic", 76.0f, 60.0f, 16.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(16.0f, 144.0f, 92.0f, i18n("Automático"), 10.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(114.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 0.2f : 0.035f));
  pcRet(122.0f, 54.0f, 76.0f, 28.0f, 14.0f, PC_C(NV_C_GLASS_FG), ((t3 != 0.0f ? 1.0f : 0.4f) * 0.12f));
  pcIcone("aj_search", 130.0f, 60.0f, 16.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.4f));
  pcIcone("aj_mic", 174.0f, 60.0f, 16.0f, PC_C(NV_C_DOCK_ASSISTINDO), (t3 != 0.0f ? 1.0f : 0.4f));
  pcTexto(114.0f, 144.0f, 92.0f, i18n("Ligado"), 10.5f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.5f), (int)(t3 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(212.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 0.2f : 0.035f));
  pcRet(220.0f, 54.0f, 76.0f, 28.0f, 14.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.12f));
  pcIcone("aj_search", 228.0f, 60.0f, 16.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.4f));
  pcTexto(212.0f, 144.0f, 92.0f, i18n("Desligado"), 10.5f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.5f), (int)(t5 != 0.0f ? 700.0f : 500.0f), 1, NULL);
}
static void pc_c_PS_FUNDO(void) {
  int t0 = (pcV(AJ_PS_FUNDO) > -0.5f && (pcV(AJ_PS_FUNDO) < 0.5f));
  int t1 = (pcV(AJ_PS_FUNDO) > 0.5f && (pcV(AJ_PS_FUNDO) < 1.5f));
  int t2 = (pcV(AJ_PS_FUNDO) > 1.5f && (pcV(AJ_PS_FUNDO) < 2.5f));
  int t3 = (pcV(AJ_PS_FUNDO) > 2.5f && (pcV(AJ_PS_FUNDO) < 3.5f));
  int t4 = (pcV(AJ_PS_FUNDO) > 3.5f && (pcV(AJ_PS_FUNDO) < 4.5f));
  pcRet(37.0f, 15.0f, 246.0f, 142.0f, 10.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcRet(40.0f, 18.0f, 240.0f, 136.0f, 8.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f);
  if (t0) {
    pcArte(43.0f, 20.0f, 42.0f, 62.0f, 4.0f, 0, 0.5f, 0);
    pcArte(91.0f, 20.0f, 42.0f, 62.0f, 4.0f, 8, 0.5f, 0);
    pcArte(139.0f, 20.0f, 42.0f, 62.0f, 4.0f, 2, 0.5f, 0);
    pcArte(187.0f, 20.0f, 42.0f, 62.0f, 4.0f, 7, 0.5f, 0);
    pcArte(235.0f, 20.0f, 42.0f, 62.0f, 4.0f, 5, 0.5f, 0);
    pcArte(43.0f, 88.0f, 42.0f, 62.0f, 4.0f, 0, 0.5f, 0);
    pcArte(91.0f, 88.0f, 42.0f, 62.0f, 4.0f, 8, 0.5f, 0);
    pcArte(139.0f, 88.0f, 42.0f, 62.0f, 4.0f, 2, 0.5f, 0);
    pcArte(187.0f, 88.0f, 42.0f, 62.0f, 4.0f, 7, 0.5f, 0);
    pcArte(235.0f, 88.0f, 42.0f, 62.0f, 4.0f, 5, 0.5f, 0);
  }
  if (t1) {
    pcRet(40.0f, 18.0f, 15.0f, 136.0f, 0.0f, PC_C(NV_C_GLASS_FG), 0.08f);
    pcRet(70.0f, 18.0f, 15.0f, 136.0f, 0.0f, PC_C(NV_C_GLASS_FG), 0.08f);
    pcRet(100.0f, 18.0f, 15.0f, 136.0f, 0.0f, PC_C(NV_C_GLASS_FG), 0.08f);
    pcRet(130.0f, 18.0f, 15.0f, 136.0f, 0.0f, PC_C(NV_C_GLASS_FG), 0.08f);
    pcRet(160.0f, 18.0f, 15.0f, 136.0f, 0.0f, PC_C(NV_C_GLASS_FG), 0.08f);
    pcRet(190.0f, 18.0f, 15.0f, 136.0f, 0.0f, PC_C(NV_C_GLASS_FG), 0.08f);
    pcRet(220.0f, 18.0f, 15.0f, 136.0f, 0.0f, PC_C(NV_C_GLASS_FG), 0.08f);
    pcRet(250.0f, 18.0f, 15.0f, 136.0f, 0.0f, PC_C(NV_C_GLASS_FG), 0.08f);
  }
  if (t2) {
    pcArte(40.0f, 18.0f, 240.0f, 136.0f, 8.0f, 2, 0.75f, 0);
  }
  if (t3) {
    pcDisco(160.0f, 70.0f, 50.0f, PC_C(NV_C_GOLD), 0.2f);
    pcDisco(160.0f, 70.0f, 30.0f, PC_C(NV_C_GOLD), 0.25f);
  }
  if (t4) {
    pcArea("M160 18L70 154H250Z", PC_C(NV_C_GLASS_FG), 0.14f);
  }
  pcDisco(106.0f, 88.0f, 19.0f, PC_C(NV_C_AVATAR_VIOLET), 1.0f);
  pcDisco(160.0f, 88.0f, 19.0f, PC_C(NV_C_PROFILE_3), 1.0f);
  pcDisco(214.0f, 88.0f, 19.0f, PC_C(NV_C_PROFILE_4), 1.0f);
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_PS_FUNDO), 14.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_SELO_VISTO(void) {
  int t0 = pcV(AJ_SELO_VISTO) > -0.5f;
  float t1 = (t0 ? (float)(pcV(AJ_SELO_VISTO) < 0.5f) : 0.0f);
  int t2 = pcV(AJ_SELO_VISTO) > 0.5f;
  float t3 = (t2 ? (float)(pcV(AJ_SELO_VISTO) < 1.5f) : 0.0f);
  int t4 = pcV(AJ_SELO_VISTO) > 1.5f;
  float t5 = (t4 ? (float)(pcV(AJ_SELO_VISTO) < 2.5f) : 0.0f);
  pcRet(16.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcArte(38.0f, 32.0f, 48.0f, 72.0f, 6.0f, 3, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcDisco(78.0f, 41.0f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTraco("M75 41L77 43.6L81.4 38.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(16.0f, 144.0f, 92.0f, i18n("Ícone"), 10.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(114.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 0.2f : 0.035f));
  pcArte(136.0f, 32.0f, 48.0f, 72.0f, 6.0f, 3, (t3 != 0.0f ? 1.0f : 0.4f), 0);
  pcTexto(114.0f, 144.0f, 92.0f, i18n("Desligado"), 10.5f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.5f), (int)(t3 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(212.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 0.2f : 0.035f));
  pcArte(234.0f, 32.0f, 48.0f, 72.0f, 6.0f, 3, (t5 != 0.0f ? 1.0f : 0.4f), 0);
  pcRet(238.0f, 88.0f, 40.0f, 12.0f, 4.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.4f));
  pcTexto(238.0f, 90.0f, 40.0f, i18n("Visto"), 7.5f, PC_C(NV_C_AJ_FOCO_TINTA), (t5 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcTexto(212.0f, 144.0f, 92.0f, i18n("Escrito"), 10.5f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.5f), (int)(t5 != 0.0f ? 700.0f : 500.0f), 1, NULL);
}
static void pc_c_ARTE_TOM(void) {
  int t0 = !(pcV(AJ_ARTE_TOM) > 0.5f);
  int t1 = pcV(AJ_ARTE_TOM) > 0.5f;
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcArte(32.0f, 30.0f, 108.0f, 62.0f, 7.0f, 2, (t0 ? 1.0f : 0.4f), 0);
  pcRet(32.0f, 102.0f, 108.0f, 16.0f, 8.0f, PC_C(NV_C_ACCENT), (t0 ? 1.0f : 0.4f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Vívido"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 ? 0.2f : 0.035f));
  pcArte(180.0f, 30.0f, 108.0f, 62.0f, 7.0f, 2, (t1 ? 1.0f : 0.4f), 0);
  pcRet(180.0f, 102.0f, 108.0f, 16.0f, 8.0f, PC_C(NV_C_AJ_PECA_PASTEL), (t1 ? 1.0f : 0.4f));
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Claro"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.5f), (int)(t1 ? 700.0f : 500.0f), 1, NULL);
  if (t1) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_COR_LOGO(void) {
  int t0 = !(pcV(AJ_COR_LOGO) != 0.0f);
  float t1 = pcV(AJ_COR_LOGO);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcArte(32.0f, 28.0f, 108.0f, 58.0f, 7.0f, 0, (t0 ? 1.0f : 0.4f), 0);
  pcRet(50.0f, 98.0f, 72.0f, 18.0f, 9.0f, PC_C(NV_C_AJ_PECA_GRAFITE), (t0 ? 1.0f : 0.4f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Da arte"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcArte(190.0f, 34.0f, 88.0f, 46.0f, 2.0f, 12, (t1 != 0.0f ? 1.0f : 0.4f), 1);
  pcRet(198.0f, 98.0f, 72.0f, 18.0f, 9.0f, PC_C(NV_C_GOLD), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Do logo"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_FUNDO(void) {
  int t0 = (pcV(AJ_FUNDO) > -0.5f && (pcV(AJ_FUNDO) < 0.5f));
  int t1 = (pcV(AJ_FUNDO) > 0.5f && (pcV(AJ_FUNDO) < 1.5f));
  int t2 = (pcV(AJ_FUNDO) > 1.5f && (pcV(AJ_FUNDO) < 2.5f));
  pcRet(37.0f, 15.0f, 246.0f, 142.0f, 10.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcRet(40.0f, 18.0f, 240.0f, 136.0f, 8.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f);
  if (t0) {
    pcArte(40.0f, 18.0f, 240.0f, 136.0f, 8.0f, 2, 1.0f, 0);
  }
  if (t1) {
    pcArte(40.0f, 18.0f, 240.0f, 136.0f, 8.0f, 2, 0.5f, 0);
    pcRet(40.0f, 18.0f, 240.0f, 136.0f, 8.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 0.12f);
    pcRet(40.0f, 18.0f, 240.0f, 136.0f, 8.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 0.12f);
    pcRet(40.0f, 18.0f, 240.0f, 136.0f, 8.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 0.12f);
    pcRet(40.0f, 18.0f, 240.0f, 136.0f, 8.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 0.12f);
  }
  if (t2) {
    pcDisco(98.0f, 72.0f, 50.0f, PC_C(NV_C_ACCENT), 0.16f);
    pcDisco(222.0f, 100.0f, 50.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.14f);
  }
  pcRet(60.0f, 44.0f, 96.0f, 84.0f, 10.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.55f);
  pcRet(72.0f, 60.0f, 60.0f, 6.0f, 3.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(72.0f, 80.0f, 48.0f, 6.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(72.0f, 100.0f, 54.0f, 6.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_FUNDO), 14.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_FUNDO_ACENTO(void) {
  int t0 = !(pcV(AJ_FUNDO_ACENTO) != 0.0f);
  float t1 = pcV(AJ_FUNDO_ACENTO);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(32.0f, 32.0f, 108.0f, 72.0f, 8.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t0 ? 1.0f : 0.4f));
  pcRet(32.0f, 32.0f, 108.0f, 72.0f, 8.0f, PC_C(NV_C_AJ_FUNDO_MEIO), (t0 ? 1.0f : 0.4f));
  pcRet(38.0f, 40.0f, 24.0f, 56.0f, 5.0f, PC_C(NV_C_AJ_FOCO_TINTA), ((t0 ? 1.0f : 0.4f) * 0.5f));
  pcRet(66.0f, 40.0f, 34.0f, 56.0f, 5.0f, PC_C(NV_C_AJ_FOCO_TINTA), ((t0 ? 1.0f : 0.4f) * 0.5f));
  pcRet(104.0f, 40.0f, 30.0f, 56.0f, 5.0f, PC_C(NV_C_AJ_FOCO_TINTA), ((t0 ? 1.0f : 0.4f) * 0.5f));
  pcRet(70.0f, 46.0f, 26.0f, 7.0f, 3.5f, pcCor(pcR(AJ_TEMA), PC_C(NV_C_ACCENT)), (t0 ? 1.0f : 0.4f));
  pcRet(70.0f, 59.0f, 22.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.5f));
  pcRet(70.0f, 69.0f, 18.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.5f));
  pcRet(70.0f, 79.0f, 24.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.5f));
  pcRet(108.0f, 46.0f, 22.0f, 16.0f, 3.0f, pcCor(pcR(AJ_TEMA), PC_C(NV_C_ACCENT)), ((t0 ? 1.0f : 0.4f) * 0.6f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(180.0f, 32.0f, 108.0f, 72.0f, 8.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(180.0f, 32.0f, 108.0f, 72.0f, 8.0f, pcCor(pcR(AJ_TEMA), PC_C(NV_C_ACCENT)), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.42f));
  pcRet(186.0f, 40.0f, 24.0f, 56.0f, 5.0f, PC_C(NV_C_AJ_FOCO_TINTA), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.5f));
  pcRet(214.0f, 40.0f, 34.0f, 56.0f, 5.0f, PC_C(NV_C_AJ_FOCO_TINTA), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.5f));
  pcRet(252.0f, 40.0f, 30.0f, 56.0f, 5.0f, PC_C(NV_C_AJ_FOCO_TINTA), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.5f));
  pcRet(218.0f, 46.0f, 26.0f, 7.0f, 3.5f, pcCor(pcR(AJ_TEMA), PC_C(NV_C_ACCENT)), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(218.0f, 59.0f, 22.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.5f));
  pcRet(218.0f, 69.0f, 18.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.5f));
  pcRet(218.0f, 79.0f, 24.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.5f));
  pcRet(256.0f, 46.0f, 22.0f, 16.0f, 3.0f, pcCor(pcR(AJ_TEMA), PC_C(NV_C_ACCENT)), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.6f));
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_FOCO_ESTILO(void) {
  int t0 = !(pcV(AJ_FOCO_ESTILO) > 0.5f);
  float t1 = ((t0 ? 1.0f : 0.4f) * 0.5f);
  float t2 = (t0 ? 1.0f : 0.4f);
  int t3 = pcV(AJ_FOCO_ESTILO) > 0.5f;
  float t4 = ((t3 ? 1.0f : 0.4f) * 0.32f);
  float t5 = (t3 ? 1.0f : 0.4f);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(39.0f, 41.5f, 6.0f, 6.0f, 3.0f, PC_C(NV_C_GLASS_FG), t1);
  pcRet(54.0f, 41.5f, 52.0f, 6.0f, 3.0f, PC_C(NV_C_GLASS_FG), t1);
  pcRet(32.0f, 60.0f, 108.0f, 24.0f, 7.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcRet(39.0f, 69.0f, 6.0f, 6.0f, 3.0f, PC_C(NV_C_AJ_FOCO_TINTA), t2);
  pcRet(54.0f, 69.0f, 62.0f, 6.0f, 3.0f, PC_C(NV_C_AJ_FOCO_TINTA), t2);
  pcRet(39.0f, 97.5f, 6.0f, 6.0f, 3.0f, PC_C(NV_C_GLASS_FG), t1);
  pcRet(54.0f, 97.5f, 44.0f, 6.0f, 3.0f, PC_C(NV_C_GLASS_FG), t1);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Claro"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t3 ? 0.2f : 0.035f));
  pcRet(187.0f, 41.5f, 6.0f, 6.0f, 3.0f, PC_C(NV_C_GLASS_FG), t4);
  pcRet(202.0f, 41.5f, 52.0f, 6.0f, 3.0f, PC_C(NV_C_GLASS_FG), t4);
  pcRet(186.1f, 68.1f, 7.8f, 7.8f, 3.9f, PC_C(NV_C_GLASS_FG), t5);
  pcRet(202.0f, 68.1f, 71.3f, 7.8f, 3.9f, PC_C(NV_C_GLASS_FG), t5);
  pcRet(187.0f, 97.5f, 6.0f, 6.0f, 3.0f, PC_C(NV_C_GLASS_FG), t4);
  pcRet(202.0f, 97.5f, 44.0f, 6.0f, 3.0f, PC_C(NV_C_GLASS_FG), t4);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Discreto"), 11.5f, PC_C(NV_C_GLASS_FG), (t3 ? 1.0f : 0.5f), (int)(t3 ? 700.0f : 500.0f), 1, NULL);
  if (t3) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_VIDRO(void) {
  int t0 = pcV(AJ_VIDRO) > -0.5f;
  float t1 = (t0 ? (float)(pcV(AJ_VIDRO) < 0.5f) : 0.0f);
  int t2 = pcV(AJ_VIDRO) > 0.5f;
  float t3 = (t2 ? (float)(pcV(AJ_VIDRO) < 1.5f) : 0.0f);
  int t4 = pcV(AJ_VIDRO) > 1.5f;
  float t5 = (t4 ? (float)(pcV(AJ_VIDRO) < 2.5f) : 0.0f);
  pcRet(16.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcArte(22.0f, 34.0f, 80.0f, 90.0f, 7.0f, 2, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcRet(32.0f, 54.0f, 60.0f, 48.0f, 8.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.26f));
  pcRet(42.0f, 68.0f, 36.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(42.0f, 80.0f, 24.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.6f));
  pcTexto(16.0f, 144.0f, 92.0f, i18n("Ligado"), 10.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(114.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 0.2f : 0.035f));
  pcArte(120.0f, 34.0f, 80.0f, 90.0f, 7.0f, 2, (t3 != 0.0f ? 1.0f : 0.4f), 0);
  pcRet(130.0f, 54.0f, 60.0f, 48.0f, 8.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t3 != 0.0f ? 1.0f : 0.4f));
  pcRet(140.0f, 68.0f, 36.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.4f));
  pcRet(140.0f, 80.0f, 24.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), ((t3 != 0.0f ? 1.0f : 0.4f) * 0.6f));
  pcTexto(114.0f, 144.0f, 92.0f, i18n("Desligado"), 10.5f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.5f), (int)(t3 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(212.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_wand-sparkles", 240.0f, 62.0f, 36.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.4f));
  pcTexto(212.0f, 144.0f, 92.0f, i18n("Automático"), 10.5f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.5f), (int)(t5 != 0.0f ? 700.0f : 500.0f), 1, NULL);
}
static void pc_c_VIDRO_FOSCO(void) {
  int t0 = pcV(AJ_VIDRO_FOSCO) > -0.5f;
  float t1 = (t0 ? (float)(pcV(AJ_VIDRO_FOSCO) < 0.5f) : 0.0f);
  int t2 = pcV(AJ_VIDRO_FOSCO) > 0.5f;
  float t3 = (t2 ? (float)(pcV(AJ_VIDRO_FOSCO) < 1.5f) : 0.0f);
  int t4 = pcV(AJ_VIDRO_FOSCO) > 1.5f;
  float t5 = (t4 ? (float)(pcV(AJ_VIDRO_FOSCO) < 2.5f) : 0.0f);
  pcRet(16.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcArte(22.0f, 34.0f, 80.0f, 90.0f, 7.0f, 2, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcRet(32.0f, 54.0f, 60.0f, 48.0f, 8.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.14f));
  pcRet(42.0f, 68.0f, 36.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(16.0f, 144.0f, 92.0f, i18n("Desligado"), 10.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(114.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 0.2f : 0.035f));
  pcArte(120.0f, 34.0f, 80.0f, 90.0f, 7.0f, 2, (t3 != 0.0f ? 1.0f : 0.4f), 0);
  pcRet(130.0f, 54.0f, 60.0f, 48.0f, 8.0f, PC_C(NV_C_GLASS_FG), ((t3 != 0.0f ? 1.0f : 0.4f) * 0.5f));
  pcRet(140.0f, 68.0f, 36.0f, 5.0f, 2.5f, PC_C(NV_C_AJ_FOCO_TINTA), (t3 != 0.0f ? 1.0f : 0.4f));
  pcTexto(114.0f, 144.0f, 92.0f, i18n("Ligado"), 10.5f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.5f), (int)(t3 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(212.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_wand-sparkles", 240.0f, 62.0f, 36.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.4f));
  pcTexto(212.0f, 144.0f, 92.0f, i18n("Automático"), 10.5f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.5f), (int)(t5 != 0.0f ? 700.0f : 500.0f), 1, NULL);
}
static void pc_c_VIDRO_QUALIDADE(void) {
  int t0 = pcV(AJ_VIDRO_QUALIDADE) > -0.5f;
  float t1 = (t0 ? (float)(pcV(AJ_VIDRO_QUALIDADE) < 0.5f) : 0.0f);
  int t2 = pcV(AJ_VIDRO_QUALIDADE) > 0.5f;
  float t3 = (t2 ? (float)(pcV(AJ_VIDRO_QUALIDADE) < 1.5f) : 0.0f);
  int t4 = pcV(AJ_VIDRO_QUALIDADE) > 1.5f;
  float t5 = (t4 ? (float)(pcV(AJ_VIDRO_QUALIDADE) < 2.5f) : 0.0f);
  pcRet(16.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_wand-sparkles", 44.0f, 58.0f, 36.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(16.0f, 144.0f, 92.0f, i18n("Automática"), 10.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(114.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_zap", 142.0f, 58.0f, 36.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.4f));
  pcTexto(114.0f, 144.0f, 92.0f, i18n("Desempenho"), 10.5f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.5f), (int)(t3 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(212.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_gem", 240.0f, 58.0f, 36.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.4f));
  pcTexto(212.0f, 144.0f, 92.0f, i18n("Alta"), 10.5f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.5f), (int)(t5 != 0.0f ? 700.0f : 500.0f), 1, NULL);
}
static void pc_c_SUAVIZAR_DEGRADES(void) {
  int t0 = pcV(AJ_SUAVIZAR_DEGRADES) > 1.5f;
  if (t0) {
    pcRet(28.0f, 28.0f, 53.0f, 106.0f, 0.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.1f);
    pcRet(80.8f, 28.0f, 53.0f, 106.0f, 0.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.3f);
    pcRet(133.6f, 28.0f, 53.0f, 106.0f, 0.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.5f);
    pcRet(186.4f, 28.0f, 53.0f, 106.0f, 0.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.7f);
    pcRet(239.2f, 28.0f, 53.0f, 106.0f, 0.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  } else {
    pcDegrade(28.0f, 28.0f, 264.0f, 106.0f, 12.0f, PC_C(NV_C_AJ_MARCA_XTREAM));
  }
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_SUAVIZAR_DEGRADES), 14.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_TAMANHO_UI(void) {
  int t0 = pcInt(pcR(AJ_TAMANHO_UI)) >= 50.0f;
  pcRet(37.0f, 15.0f, 246.0f, 142.0f, 10.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcRet(40.0f, 18.0f, 240.0f, 136.0f, 8.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f);
  pcRet((160.0f - (70.0f * (t0 ? (pcInt(pcR(AJ_TAMANHO_UI)) / 100.0f) : 1.0f))), (86.0f - (34.0f * (t0 ? (pcInt(pcR(AJ_TAMANHO_UI)) / 100.0f) : 1.0f))), fmaxf(0.0f, (140.0f * (t0 ? (pcInt(pcR(AJ_TAMANHO_UI)) / 100.0f) : 1.0f))), fmaxf(0.0f, (68.0f * (t0 ? (pcInt(pcR(AJ_TAMANHO_UI)) / 100.0f) : 1.0f))), (9.0f * (t0 ? (pcInt(pcR(AJ_TAMANHO_UI)) / 100.0f) : 1.0f)), PC_C(NV_C_GLASS_FG), 0.12f);
  pcTexto((160.0f - (60.0f * (t0 ? (pcInt(pcR(AJ_TAMANHO_UI)) / 100.0f) : 1.0f))), (86.0f - (24.0f * (t0 ? (pcInt(pcR(AJ_TAMANHO_UI)) / 100.0f) : 1.0f))), (120.0f * (t0 ? (pcInt(pcR(AJ_TAMANHO_UI)) / 100.0f) : 1.0f)), "Aa", (26.0f * (t0 ? (pcInt(pcR(AJ_TAMANHO_UI)) / 100.0f) : 1.0f)), PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcRet((160.0f - (46.0f * (t0 ? (pcInt(pcR(AJ_TAMANHO_UI)) / 100.0f) : 1.0f))), (86.0f + (12.0f * (t0 ? (pcInt(pcR(AJ_TAMANHO_UI)) / 100.0f) : 1.0f))), fmaxf(0.0f, (92.0f * (t0 ? (pcInt(pcR(AJ_TAMANHO_UI)) / 100.0f) : 1.0f))), fmaxf(0.0f, (8.0f * (t0 ? (pcInt(pcR(AJ_TAMANHO_UI)) / 100.0f) : 1.0f))), (4.0f * (t0 ? (pcInt(pcR(AJ_TAMANHO_UI)) / 100.0f) : 1.0f)), PC_C(NV_C_GLASS_FG), 0.55f);
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_TAMANHO_UI), 14.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_TAMANHO_AJUSTES(void) {
  int t0 = pcInt(pcR(AJ_TAMANHO_AJUSTES)) >= 50.0f;
  pcRet(37.0f, 15.0f, 246.0f, 142.0f, 10.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcRet(40.0f, 18.0f, 240.0f, 136.0f, 8.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f);
  pcRet((160.0f - (70.0f * (t0 ? (pcInt(pcR(AJ_TAMANHO_AJUSTES)) / 100.0f) : 1.0f))), (86.0f - (34.0f * (t0 ? (pcInt(pcR(AJ_TAMANHO_AJUSTES)) / 100.0f) : 1.0f))), fmaxf(0.0f, (140.0f * (t0 ? (pcInt(pcR(AJ_TAMANHO_AJUSTES)) / 100.0f) : 1.0f))), fmaxf(0.0f, (68.0f * (t0 ? (pcInt(pcR(AJ_TAMANHO_AJUSTES)) / 100.0f) : 1.0f))), (9.0f * (t0 ? (pcInt(pcR(AJ_TAMANHO_AJUSTES)) / 100.0f) : 1.0f)), PC_C(NV_C_GLASS_FG), 0.12f);
  pcTexto((160.0f - (60.0f * (t0 ? (pcInt(pcR(AJ_TAMANHO_AJUSTES)) / 100.0f) : 1.0f))), (86.0f - (24.0f * (t0 ? (pcInt(pcR(AJ_TAMANHO_AJUSTES)) / 100.0f) : 1.0f))), (120.0f * (t0 ? (pcInt(pcR(AJ_TAMANHO_AJUSTES)) / 100.0f) : 1.0f)), "Aa", (26.0f * (t0 ? (pcInt(pcR(AJ_TAMANHO_AJUSTES)) / 100.0f) : 1.0f)), PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcRet((160.0f - (46.0f * (t0 ? (pcInt(pcR(AJ_TAMANHO_AJUSTES)) / 100.0f) : 1.0f))), (86.0f + (12.0f * (t0 ? (pcInt(pcR(AJ_TAMANHO_AJUSTES)) / 100.0f) : 1.0f))), fmaxf(0.0f, (92.0f * (t0 ? (pcInt(pcR(AJ_TAMANHO_AJUSTES)) / 100.0f) : 1.0f))), fmaxf(0.0f, (8.0f * (t0 ? (pcInt(pcR(AJ_TAMANHO_AJUSTES)) / 100.0f) : 1.0f))), (4.0f * (t0 ? (pcInt(pcR(AJ_TAMANHO_AJUSTES)) / 100.0f) : 1.0f)), PC_C(NV_C_GLASS_FG), 0.55f);
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_TAMANHO_AJUSTES), 14.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_LAYOUT_AJUSTES(void) {
  int t0 = !(pcV(AJ_LAYOUT_AJUSTES) > 0.5f);
  int t1 = pcV(AJ_LAYOUT_AJUSTES) > 0.5f;
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(30.0f, 32.0f, 20.0f, 92.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.14f));
  pcRet(54.0f, 32.0f, 42.0f, 92.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.14f));
  pcRet(100.0f, 32.0f, 42.0f, 92.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.14f));
  pcRet(104.0f, 37.0f, 34.0f, 26.0f, 4.0f, PC_C(NV_C_AJ_MARCA_XTREAM), ((t0 ? 1.0f : 0.4f) * 0.8f));
  pcRet(59.0f, 42.0f, 30.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcRet(59.0f, 58.0f, 30.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.4f));
  pcRet(59.0f, 74.0f, 30.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.4f));
  pcRet(59.0f, 90.0f, 30.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.4f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Painel"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 ? 0.2f : 0.035f));
  pcRet(186.0f, 32.0f, 96.0f, 15.0f, 4.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.1f));
  pcRet(194.0f, 37.0f, 50.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.5f));
  pcRet(186.0f, 51.0f, 96.0f, 15.0f, 4.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.3f));
  pcRet(194.0f, 56.0f, 64.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.4f));
  pcRet(186.0f, 70.0f, 96.0f, 15.0f, 4.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.1f));
  pcRet(194.0f, 75.0f, 40.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.5f));
  pcRet(186.0f, 89.0f, 96.0f, 15.0f, 4.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.1f));
  pcRet(194.0f, 94.0f, 58.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.5f));
  pcRet(186.0f, 108.0f, 96.0f, 15.0f, 4.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.1f));
  pcRet(194.0f, 113.0f, 46.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.5f));
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Lista"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.5f), (int)(t1 ? 700.0f : 500.0f), 1, NULL);
  if (t1) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_PAGINA_ESTILO(void) {
  int t0 = pcIgual(pcR(AJ_PAGINA_ESTILO), "Fluxo");
  int t1 = ((t0 ? 1.0f : 0.0f) > -0.5f && ((t0 ? 1.0f : 0.0f) < 0.5f));
  int t2 = ((t0 ? 1.0f : 0.0f) > 0.5f && ((t0 ? 1.0f : 0.0f) < 1.5f));
  pcRet(37.0f, 15.0f, 246.0f, 142.0f, 10.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcRet(40.0f, 18.0f, 240.0f, 136.0f, 8.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f);
  if (t1) {
    pcRet(54.0f, 34.0f, 70.0f, 104.0f, 8.0f, PC_C(NV_C_GLASS_FG), 0.08f);
    pcArte(58.0f, 38.0f, 62.0f, 82.0f, 6.0f, 1, 1.0f, 0);
    pcRet(138.0f, 42.0f, 110.0f, 10.0f, 4.0f, PC_C(NV_C_GLASS_FG), 1.0f);
    pcRet(138.0f, 62.0f, 124.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.5f);
    pcRet(138.0f, 74.0f, 110.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.5f);
    pcRet(138.0f, 86.0f, 80.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.5f);
    pcRet(138.0f, 108.0f, 60.0f, 16.0f, 8.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t2) {
    pcRet(56.0f, 32.0f, 68.0f, 9.0f, 4.0f, PC_C(NV_C_GLASS_FG), 1.0f);
    pcRet(56.0f, 52.0f, 200.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.55f);
    pcRet(56.0f, 62.0f, 184.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.55f);
    pcRet(56.0f, 72.0f, 148.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.55f);
    pcRet(56.0f, 93.0f, 54.0f, 8.0f, 4.0f, PC_C(NV_C_GLASS_FG), 1.0f);
    pcDisco(72.0f, 124.0f, 14.0f, PC_C(NV_C_GLASS_FG), 1.0f);
    pcDisco(72.0f, 121.0f, 4.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.7f);
    pcRet(65.0f, 127.0f, 14.0f, 6.0f, 3.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.7f);
    pcDisco(115.0f, 124.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.45f);
    pcDisco(115.0f, 121.0f, 4.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.7f);
    pcRet(108.0f, 127.0f, 14.0f, 6.0f, 3.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.7f);
    pcDisco(158.0f, 124.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.45f);
    pcDisco(158.0f, 121.0f, 4.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.7f);
    pcRet(151.0f, 127.0f, 14.0f, 6.0f, 3.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.7f);
    pcDisco(201.0f, 124.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.45f);
    pcDisco(201.0f, 121.0f, 4.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.7f);
    pcRet(194.0f, 127.0f, 14.0f, 6.0f, 3.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.7f);
    pcDisco(244.0f, 124.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.45f);
    pcDisco(244.0f, 121.0f, 4.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.7f);
    pcRet(237.0f, 127.0f, 14.0f, 6.0f, 3.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.7f);
  }
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_PAGINA_ESTILO), 14.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_DET_PROG_TRILHA(void) {
  int t0 = !(pcV(AJ_DET_PROG_TRILHA) > 0.5f);
  int t1 = pcV(AJ_DET_PROG_TRILHA) > 0.5f;
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(36.0f, 44.0f, 100.0f, 8.0f, 4.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.15f));
  pcRet(36.0f, 44.0f, 100.0f, 8.0f, 4.0f, PC_C(NV_C_ACCENT), (t0 ? 1.0f : 0.4f));
  pcRet(36.0f, 68.0f, 100.0f, 8.0f, 4.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.15f));
  pcRet(36.0f, 68.0f, 62.0f, 8.0f, 4.0f, PC_C(NV_C_ACCENT), (t0 ? 1.0f : 0.4f));
  pcRet(36.0f, 92.0f, 100.0f, 8.0f, 4.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.15f));
  pcRet(36.0f, 92.0f, 0.0f, 8.0f, 4.0f, PC_C(NV_C_ACCENT), (t0 ? 1.0f : 0.4f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Barras"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 ? 0.2f : 0.035f));
  pcTraco("M192 74H276", PC_C(NV_C_GLASS_FG), 2.4f, ((t1 ? 1.0f : 0.4f) * 0.3f));
  pcTraco("M192 74H234", PC_C(NV_C_ACCENT), 2.4f, (t1 ? 1.0f : 0.4f));
  pcDisco(192.0f, 74.0f, 7.0f, PC_C(NV_C_ACCENT), (t1 ? 1.0f : 0.4f));
  pcDisco(213.0f, 74.0f, 7.0f, PC_C(NV_C_ACCENT), (t1 ? 1.0f : 0.4f));
  pcDisco(234.0f, 74.0f, 7.0f, PC_C(NV_C_ACCENT), (t1 ? 1.0f : 0.4f));
  pcAnel(276.0f, 74.0f, 6.0f, PC_C(NV_C_GLASS_FG), 2.0f, ((t1 ? 1.0f : 0.4f) * 0.5f));
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Trilha"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.5f), (int)(t1 ? 700.0f : 500.0f), 1, NULL);
  if (t1) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_LOGO_APP(void) {
  int t0 = !(pcV(AJ_LOGO_APP) > 0.5f);
  int t1 = pcV(AJ_LOGO_APP) > 0.5f;
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcLogo(56.0f, 38.0f, 60.0f, 0, (t0 ? 1.0f : 0.4f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Novo"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 ? 0.2f : 0.035f));
  pcLogo(204.0f, 38.0f, 60.0f, 1, (t1 ? 1.0f : 0.4f));
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Clássico"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.5f), (int)(t1 ? 700.0f : 500.0f), 1, NULL);
  if (t1) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_TECLADO_ANDROID(void) {
  int t0 = pcV(AJ_TECLADO_ANDROID) > -0.5f;
  float t1 = (t0 ? (float)(pcV(AJ_TECLADO_ANDROID) < 0.5f) : 0.0f);
  int t2 = pcV(AJ_TECLADO_ANDROID) > 0.5f;
  float t3 = (t2 ? (float)(pcV(AJ_TECLADO_ANDROID) < 1.5f) : 0.0f);
  int t4 = pcV(AJ_TECLADO_ANDROID) > 1.5f;
  float t5 = (t4 ? (float)(pcV(AJ_TECLADO_ANDROID) < 2.5f) : 0.0f);
  pcRet(16.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_wand-sparkles", 44.0f, 62.0f, 36.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(16.0f, 144.0f, 92.0f, i18n("Automático"), 10.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(114.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 0.2f : 0.035f));
  pcRet(124.0f, 46.0f, 16.0f, 18.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t3 != 0.0f ? 1.0f : 0.4f) * 0.22f));
  pcRet(143.0f, 46.0f, 16.0f, 18.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t3 != 0.0f ? 1.0f : 0.4f) * 0.22f));
  pcRet(162.0f, 46.0f, 16.0f, 18.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t3 != 0.0f ? 1.0f : 0.4f) * 0.22f));
  pcRet(181.0f, 46.0f, 16.0f, 18.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t3 != 0.0f ? 1.0f : 0.4f) * 0.22f));
  pcRet(124.0f, 68.0f, 16.0f, 18.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t3 != 0.0f ? 1.0f : 0.4f) * 0.22f));
  pcRet(143.0f, 68.0f, 16.0f, 18.0f, 6.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.4f));
  pcRet(162.0f, 68.0f, 16.0f, 18.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t3 != 0.0f ? 1.0f : 0.4f) * 0.22f));
  pcRet(181.0f, 68.0f, 16.0f, 18.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t3 != 0.0f ? 1.0f : 0.4f) * 0.22f));
  pcRet(124.0f, 90.0f, 16.0f, 18.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t3 != 0.0f ? 1.0f : 0.4f) * 0.22f));
  pcRet(143.0f, 90.0f, 16.0f, 18.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t3 != 0.0f ? 1.0f : 0.4f) * 0.22f));
  pcRet(162.0f, 90.0f, 16.0f, 18.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t3 != 0.0f ? 1.0f : 0.4f) * 0.22f));
  pcRet(181.0f, 90.0f, 16.0f, 18.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t3 != 0.0f ? 1.0f : 0.4f) * 0.22f));
  pcTexto(114.0f, 144.0f, 92.0f, i18n("Do app"), 10.5f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.5f), (int)(t3 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(212.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 0.2f : 0.035f));
  pcRet(222.0f, 46.0f, 18.0f, 14.0f, 2.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.22f));
  pcRet(241.0f, 46.0f, 18.0f, 14.0f, 2.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.22f));
  pcRet(260.0f, 46.0f, 18.0f, 14.0f, 2.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.22f));
  pcRet(279.0f, 46.0f, 18.0f, 14.0f, 2.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.22f));
  pcRet(222.0f, 68.0f, 18.0f, 14.0f, 2.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.22f));
  pcRet(241.0f, 68.0f, 18.0f, 14.0f, 2.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.4f));
  pcRet(260.0f, 68.0f, 18.0f, 14.0f, 2.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.22f));
  pcRet(279.0f, 68.0f, 18.0f, 14.0f, 2.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.22f));
  pcRet(222.0f, 90.0f, 18.0f, 14.0f, 2.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.22f));
  pcRet(241.0f, 90.0f, 18.0f, 14.0f, 2.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.22f));
  pcRet(260.0f, 90.0f, 18.0f, 14.0f, 2.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.22f));
  pcRet(279.0f, 90.0f, 18.0f, 14.0f, 2.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.22f));
  pcTexto(212.0f, 144.0f, 92.0f, i18n("Do Android"), 10.5f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.5f), (int)(t5 != 0.0f ? 700.0f : 500.0f), 1, NULL);
}
static void pc_c_DET_META_EXT(void) {
  int t0 = !(pcV(AJ_DET_META_EXT) != 0.0f);
  float t1 = pcV(AJ_DET_META_EXT);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(34.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), ((t0 ? 1.0f : 0.4f) * 0.6f));
  pcArte(36.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, ((t0 ? 1.0f : 0.4f) * 0.6f), 0);
  pcTexto(36.0f, 108.0f, 100.0f, i18n("Catálogo do Nuvio"), 9.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(182.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.6f));
  pcArte(184.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, ((t1 != 0.0f ? 1.0f : 0.4f) * 0.6f), 0);
  pcIcone("aj_puzzle", 223.0f, 58.0f, 22.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(184.0f, 108.0f, 100.0f, "AIOMetadata", 9.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 600, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_HERO_ARTE_DIF(void) {
  int t0 = !(pcV(AJ_HERO_ARTE_DIF) != 0.0f);
  float t1 = pcV(AJ_HERO_ARTE_DIF);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcArte(30.0f, 32.0f, 34.0f, 50.0f, 5.0f, 4, (t0 ? 1.0f : 0.4f), 0);
  pcArte(70.0f, 32.0f, 72.0f, 50.0f, 6.0f, 4, (t0 ? 1.0f : 0.4f), 0);
  pcTexto(26.0f, 111.0f, 120.0f, i18n("A mesma arte"), 9.5f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcArte(178.0f, 32.0f, 34.0f, 50.0f, 5.0f, 4, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcArte(218.0f, 32.0f, 72.0f, 50.0f, 6.0f, 8, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcTexto(174.0f, 111.0f, 120.0f, i18n("Outra arte"), 9.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_HERO_FUNDO(void) {
  pcArte(24.0f, 20.0f, 272.0f, 116.0f, 10.0f, (int)((const float[]){ 0.0f, 8.0f, 2.0f, 7.0f, 0.0f, 8.0f, 2.0f, 7.0f })[pcI(pcV(AJ_HERO_FUNDO), 8)], 1.0f, 0);
  pcRet(24.0f, 96.0f, 272.0f, 40.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.55f);
  pcIcone("aj_image", 36.0f, 106.0f, 20.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(64.0f, 109.0f, 220.0f, pcX(AJ_HERO_FUNDO), 12.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
}
static void pc_c_TRAILER_ZOOM_TPK(void) {
  int t0 = !(pcV(AJ_TRAILER_ZOOM_TPK) != 0.0f);
  float t1 = pcV(AJ_TRAILER_ZOOM_TPK);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(34.0f, 38.0f, 104.0f, 64.0f, 6.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t0 ? 1.0f : 0.4f));
  pcArte(36.0f, 49.0f, 100.0f, 42.0f, 2.0f, 0, (t0 ? 1.0f : 0.4f), 0);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(182.0f, 38.0f, 104.0f, 64.0f, 6.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t1 != 0.0f ? 1.0f : 0.4f));
  pcArte(184.0f, 40.0f, 100.0f, 60.0f, 4.0f, 0, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_TRAILER_ASPECTO(void) {
  pcRet(60.0f, 26.0f, 200.0f, 112.0f, 8.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f);
  pcBorda(60.0f, 26.0f, 200.0f, 112.0f, 8.0f, PC_C(NV_C_GLASS_FG), 2.0f, 0.35f);
  pcArte(60.0f, (26.0f + ((const float[]){ 8.0f, 5.0f, 0.0f, 18.0f })[pcI(pcV(AJ_TRAILER_ASPECTO), 4)]), 200.0f, (112.0f - (2.0f * ((const float[]){ 8.0f, 5.0f, 0.0f, 18.0f })[pcI(pcV(AJ_TRAILER_ASPECTO), 4)])), 4.0f, 2, 1.0f, 0);
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_TRAILER_ASPECTO), 14.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_FOCO_TRAILER(void) {
  int t0 = pcV(AJ_FOCO_TRAILER) > -0.5f;
  float t1 = (t0 ? (float)(pcV(AJ_FOCO_TRAILER) < 0.5f) : 0.0f);
  int t2 = pcV(AJ_FOCO_TRAILER) > 0.5f;
  float t3 = (t2 ? (float)(pcV(AJ_FOCO_TRAILER) < 1.5f) : 0.0f);
  int t4 = pcV(AJ_FOCO_TRAILER) > 1.5f;
  float t5 = (t4 ? (float)(pcV(AJ_FOCO_TRAILER) < 2.5f) : 0.0f);
  pcRet(16.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcArte(42.0f, 42.0f, 40.0f, 60.0f, 6.0f, 3, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcTexto(16.0f, 144.0f, 92.0f, i18n("Desligado"), 10.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(114.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 0.2f : 0.035f));
  pcArte(120.0f, 42.0f, 80.0f, 60.0f, 6.0f, 7, (t3 != 0.0f ? 1.0f : 0.4f), 0);
  pcArea("M154 63L168 72L154 81Z", PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.4f));
  pcTexto(114.0f, 144.0f, 92.0f, i18n("Tela cheia"), 10.5f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.5f), (int)(t3 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(212.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 0.2f : 0.035f));
  pcArte(218.0f, 54.0f, 24.0f, 36.0f, 4.0f, 3, ((t5 != 0.0f ? 1.0f : 0.4f) * 0.5f), 0);
  pcArte(246.0f, 50.0f, 52.0f, 44.0f, 5.0f, 7, (t5 != 0.0f ? 1.0f : 0.4f), 0);
  pcArea("M267 65L278 72L267 79Z", PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.4f));
  pcTexto(212.0f, 144.0f, 92.0f, i18n("No card"), 10.5f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.5f), (int)(t5 != 0.0f ? 700.0f : 500.0f), 1, NULL);
}
static void pc_c_PERFIL_PESQ(void) {
  int t0 = !(pcV(AJ_PERFIL_PESQ) != 0.0f);
  float t1 = pcV(AJ_PERFIL_PESQ);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcIcone("aj_search", 38.0f, 44.0f, 20.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcRet(64.0f, 46.0f, 74.0f, 16.0f, 8.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.1f));
  pcTexto(30.0f, 82.0f, 112.0f, i18n("Ninguém encontrado"), 9.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.8f), 600, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_search", 186.0f, 38.0f, 20.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(212.0f, 40.0f, 74.0f, 16.0f, 8.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.1f));
  pcRet(182.0f, 70.0f, 104.0f, 34.0f, 8.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.14f));
  pcDisco(200.0f, 87.0f, 10.0f, PC_C(NV_C_AVATAR_VIOLET), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(216.0f, 81.0f, 66.0f, i18n("Marina"), 11.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 700, 0, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_LOGIN_CODIGO(void) {
  int t0 = !(pcV(AJ_LOGIN_CODIGO) != 0.0f);
  float t1 = pcV(AJ_LOGIN_CODIGO);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcIcone("aj_qr-code", 60.0f, 44.0f, 52.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_qr-code", 180.0f, 50.0f, 42.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(228.0f, 56.0f, 66.0f, "420", 17.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcTexto(228.0f, 76.0f, 66.0f, "056", 17.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_GPU_EFEITOS(void) {
  int t0 = pcV(AJ_GPU_EFEITOS) < 1.5f;
  int t1 = pcV(AJ_GPU_EFEITOS) > 2.5f;
  pcRet(37.0f, 15.0f, 246.0f, 142.0f, 10.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcRet(40.0f, 18.0f, 240.0f, 136.0f, 8.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f);
  pcArte(40.0f, 18.0f, 240.0f, 136.0f, 8.0f, 2, ((const float[]){ 0.8f, 1.0f, 0.6f, 0.3f })[pcI(pcV(AJ_GPU_EFEITOS), 4)], 0);
  if (t0) {
    pcDisco(160.0f, 86.0f, 64.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.18f);
    pcRet(86.0f, 48.0f, 148.0f, 82.0f, 14.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.35f);
  }
  pcRet(90.0f, 46.0f, 140.0f, 80.0f, 14.0f, (t1 ? PC_C(NV_C_SOLID_ROW_FOCUS) : PC_C(NV_C_GLASS_FG)), (t1 ? 1.0f : 0.24f));
  pcRet(108.0f, 64.0f, 80.0f, 9.0f, 4.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(108.0f, 84.0f, 60.0f, 6.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.6f);
  pcRet(108.0f, 102.0f, 44.0f, 13.0f, 6.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_GPU_EFEITOS), 14.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_AMPLIAR_UI(void) {
  int t0 = pcV(AJ_AMPLIAR_UI) > -0.5f;
  float t1 = (t0 ? (float)(pcV(AJ_AMPLIAR_UI) < 0.5f) : 0.0f);
  int t2 = pcV(AJ_AMPLIAR_UI) > 0.5f;
  float t3 = (t2 ? (float)(pcV(AJ_AMPLIAR_UI) < 1.5f) : 0.0f);
  int t4 = pcV(AJ_AMPLIAR_UI) > 1.5f;
  float t5 = (t4 ? (float)(pcV(AJ_AMPLIAR_UI) < 2.5f) : 0.0f);
  pcRet(16.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcBorda(36.0f, 60.0f, 28.0f, 18.0f, 3.0f, PC_C(NV_C_GLASS_FG), 1.6f, ((t1 != 0.0f ? 1.0f : 0.4f) * 0.6f));
  pcTraco("M68 69H78", PC_C(NV_C_GLASS_FG), 1.6f, (t1 != 0.0f ? 1.0f : 0.4f));
  pcTraco("M74 65L78 69L74 73", PC_C(NV_C_GLASS_FG), 1.6f, (t1 != 0.0f ? 1.0f : 0.4f));
  pcIcone("aj_tv", 78.0f, 58.0f, 22.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(16.0f, 144.0f, 92.0f, i18n("Pela TV"), 10.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(114.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 0.2f : 0.035f));
  pcBorda(134.0f, 60.0f, 28.0f, 18.0f, 3.0f, PC_C(NV_C_GLASS_FG), 1.6f, ((t3 != 0.0f ? 1.0f : 0.4f) * 0.6f));
  pcTraco("M166 69H176", PC_C(NV_C_GLASS_FG), 1.6f, (t3 != 0.0f ? 1.0f : 0.4f));
  pcTraco("M172 65L176 69L172 73", PC_C(NV_C_GLASS_FG), 1.6f, (t3 != 0.0f ? 1.0f : 0.4f));
  pcIcone("aj_maximize-2", 176.0f, 58.0f, 22.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.4f));
  pcTexto(114.0f, 144.0f, 92.0f, i18n("Pelo app (4K)"), 10.5f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.5f), (int)(t3 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(212.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_wand-sparkles", 240.0f, 62.0f, 36.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.4f));
  pcTexto(212.0f, 144.0f, 92.0f, i18n("Automático"), 10.5f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.5f), (int)(t5 != 0.0f ? 700.0f : 500.0f), 1, NULL);
}
static void pc_c_AMPLIACAO_ALGO(void) {
  pcArte(24.0f, 22.0f, 272.0f, 118.0f, 10.0f, 0, 1.0f, 0);
  pcRet(160.0f, 22.0f, 1.5f, 118.0f, 0.0f, PC_C(NV_C_GLASS_FG), 0.8f);
  pcRet(172.0f, 120.0f, 32.0f, fmaxf(0.0f, (6.0f * ((const float[]){ 0.7f, 0.7f, 1.0f, 1.0f, 0.6f, 0.2f })[pcI(pcV(AJ_AMPLIACAO_ALGO), 6)])), 3.0f, PC_C(NV_C_GLASS_FG), (0.3f + (0.2f * ((const float[]){ 0.7f, 0.7f, 1.0f, 1.0f, 0.6f, 0.2f })[pcI(pcV(AJ_AMPLIACAO_ALGO), 6)])));
  pcRet(212.0f, 120.0f, 32.0f, fmaxf(0.0f, (6.0f * ((const float[]){ 0.7f, 0.7f, 1.0f, 1.0f, 0.6f, 0.2f })[pcI(pcV(AJ_AMPLIACAO_ALGO), 6)])), 3.0f, PC_C(NV_C_GLASS_FG), (0.3f + (0.2f * ((const float[]){ 0.7f, 0.7f, 1.0f, 1.0f, 0.6f, 0.2f })[pcI(pcV(AJ_AMPLIACAO_ALGO), 6)])));
  pcRet(252.0f, 120.0f, 32.0f, fmaxf(0.0f, (6.0f * ((const float[]){ 0.7f, 0.7f, 1.0f, 1.0f, 0.6f, 0.2f })[pcI(pcV(AJ_AMPLIACAO_ALGO), 6)])), 3.0f, PC_C(NV_C_GLASS_FG), (0.3f + (0.2f * ((const float[]){ 0.7f, 0.7f, 1.0f, 1.0f, 0.6f, 0.2f })[pcI(pcV(AJ_AMPLIACAO_ALGO), 6)])));
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_AMPLIACAO_ALGO), 14.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_AMPLIACAO_NITIDEZ(void) {
  pcArte(24.0f, 22.0f, 272.0f, 118.0f, 10.0f, 0, 1.0f, 0);
  pcRet(160.0f, 22.0f, 1.5f, 118.0f, 0.0f, PC_C(NV_C_GLASS_FG), 0.8f);
  pcRet(172.0f, 120.0f, 32.0f, fmaxf(0.0f, (6.0f * (0.2f + (0.8f * pcV(AJ_AMPLIACAO_NITIDEZ))))), 3.0f, PC_C(NV_C_GLASS_FG), (0.3f + (0.2f * (0.2f + (0.8f * pcV(AJ_AMPLIACAO_NITIDEZ))))));
  pcRet(212.0f, 120.0f, 32.0f, fmaxf(0.0f, (6.0f * (0.2f + (0.8f * pcV(AJ_AMPLIACAO_NITIDEZ))))), 3.0f, PC_C(NV_C_GLASS_FG), (0.3f + (0.2f * (0.2f + (0.8f * pcV(AJ_AMPLIACAO_NITIDEZ))))));
  pcRet(252.0f, 120.0f, 32.0f, fmaxf(0.0f, (6.0f * (0.2f + (0.8f * pcV(AJ_AMPLIACAO_NITIDEZ))))), 3.0f, PC_C(NV_C_GLASS_FG), (0.3f + (0.2f * (0.2f + (0.8f * pcV(AJ_AMPLIACAO_NITIDEZ))))));
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_AMPLIACAO_NITIDEZ), 14.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_QUALIDADE_IMG(void) {
  int t0 = pcV(AJ_QUALIDADE_IMG) > -0.5f;
  float t1 = (t0 ? (float)(pcV(AJ_QUALIDADE_IMG) < 0.5f) : 0.0f);
  int t2 = pcV(AJ_QUALIDADE_IMG) > 0.5f;
  float t3 = (t2 ? (float)(pcV(AJ_QUALIDADE_IMG) < 1.5f) : 0.0f);
  int t4 = pcV(AJ_QUALIDADE_IMG) > 1.5f;
  float t5 = (t4 ? (float)(pcV(AJ_QUALIDADE_IMG) < 2.5f) : 0.0f);
  pcRet(16.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcArte(22.0f, 36.0f, 80.0f, 60.0f, 6.0f, 0, ((t1 != 0.0f ? 1.0f : 0.4f) * 0.55f), 0);
  pcRet(38.0f, 36.0f, 16.0f, 15.0f, 0.0f, PC_C(NV_C_GLASS_FG), (0.1f * (t1 != 0.0f ? 1.0f : 0.4f)));
  pcRet(54.0f, 36.0f, 16.0f, 15.0f, 0.0f, PC_C(NV_C_GLASS_FG), (0.2f * (t1 != 0.0f ? 1.0f : 0.4f)));
  pcRet(70.0f, 36.0f, 16.0f, 15.0f, 0.0f, PC_C(NV_C_GLASS_FG), (0.05f * (t1 != 0.0f ? 1.0f : 0.4f)));
  pcRet(86.0f, 36.0f, 16.0f, 15.0f, 0.0f, PC_C(NV_C_GLASS_FG), (0.15f * (t1 != 0.0f ? 1.0f : 0.4f)));
  pcRet(38.0f, 51.0f, 16.0f, 15.0f, 0.0f, PC_C(NV_C_GLASS_FG), (0.1f * (t1 != 0.0f ? 1.0f : 0.4f)));
  pcRet(54.0f, 51.0f, 16.0f, 15.0f, 0.0f, PC_C(NV_C_GLASS_FG), (0.2f * (t1 != 0.0f ? 1.0f : 0.4f)));
  pcRet(70.0f, 51.0f, 16.0f, 15.0f, 0.0f, PC_C(NV_C_GLASS_FG), (0.05f * (t1 != 0.0f ? 1.0f : 0.4f)));
  pcRet(86.0f, 51.0f, 16.0f, 15.0f, 0.0f, PC_C(NV_C_GLASS_FG), (0.15f * (t1 != 0.0f ? 1.0f : 0.4f)));
  pcRet(38.0f, 66.0f, 16.0f, 15.0f, 0.0f, PC_C(NV_C_GLASS_FG), (0.1f * (t1 != 0.0f ? 1.0f : 0.4f)));
  pcRet(54.0f, 66.0f, 16.0f, 15.0f, 0.0f, PC_C(NV_C_GLASS_FG), (0.2f * (t1 != 0.0f ? 1.0f : 0.4f)));
  pcRet(70.0f, 66.0f, 16.0f, 15.0f, 0.0f, PC_C(NV_C_GLASS_FG), (0.05f * (t1 != 0.0f ? 1.0f : 0.4f)));
  pcRet(86.0f, 66.0f, 16.0f, 15.0f, 0.0f, PC_C(NV_C_GLASS_FG), (0.15f * (t1 != 0.0f ? 1.0f : 0.4f)));
  pcRet(38.0f, 81.0f, 16.0f, 15.0f, 0.0f, PC_C(NV_C_GLASS_FG), (0.1f * (t1 != 0.0f ? 1.0f : 0.4f)));
  pcRet(54.0f, 81.0f, 16.0f, 15.0f, 0.0f, PC_C(NV_C_GLASS_FG), (0.2f * (t1 != 0.0f ? 1.0f : 0.4f)));
  pcRet(70.0f, 81.0f, 16.0f, 15.0f, 0.0f, PC_C(NV_C_GLASS_FG), (0.05f * (t1 != 0.0f ? 1.0f : 0.4f)));
  pcRet(86.0f, 81.0f, 16.0f, 15.0f, 0.0f, PC_C(NV_C_GLASS_FG), (0.15f * (t1 != 0.0f ? 1.0f : 0.4f)));
  pcRet(44.0f, 106.0f, 10.0f, 6.0f, 2.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(58.0f, 106.0f, 10.0f, 6.0f, 2.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.2f));
  pcRet(72.0f, 106.0f, 10.0f, 6.0f, 2.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.2f));
  pcTexto(16.0f, 144.0f, 92.0f, i18n("Baixa"), 10.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(114.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 0.2f : 0.035f));
  pcArte(120.0f, 36.0f, 80.0f, 60.0f, 6.0f, 0, ((t3 != 0.0f ? 1.0f : 0.4f) * 0.8f), 0);
  pcRet(142.0f, 106.0f, 10.0f, 6.0f, 2.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.4f));
  pcRet(156.0f, 106.0f, 10.0f, 6.0f, 2.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.4f));
  pcRet(170.0f, 106.0f, 10.0f, 6.0f, 2.0f, PC_C(NV_C_GLASS_FG), ((t3 != 0.0f ? 1.0f : 0.4f) * 0.2f));
  pcTexto(114.0f, 144.0f, 92.0f, i18n("Padrão"), 10.5f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.5f), (int)(t3 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(212.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 0.2f : 0.035f));
  pcArte(218.0f, 36.0f, 80.0f, 60.0f, 6.0f, 0, (t5 != 0.0f ? 1.0f : 0.4f), 0);
  pcRet(240.0f, 106.0f, 10.0f, 6.0f, 2.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.4f));
  pcRet(254.0f, 106.0f, 10.0f, 6.0f, 2.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.4f));
  pcRet(268.0f, 106.0f, 10.0f, 6.0f, 2.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.4f));
  pcTexto(212.0f, 144.0f, 92.0f, i18n("Alta"), 10.5f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.5f), (int)(t5 != 0.0f ? 700.0f : 500.0f), 1, NULL);
}
static void pc_c_NAV_RAPIDA(void) {
  int t0 = !(pcV(AJ_NAV_RAPIDA) != 0.0f);
  float t1 = pcV(AJ_NAV_RAPIDA);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcTexto(30.0f, 60.0f, 112.0f, i18n("Continuar"), 9.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.8f), 600, 0, NULL);
  pcArte(30.0f, 74.0f, 34.0f, 42.0f, 4.0f, 0, (t0 ? 1.0f : 0.4f), 0);
  pcArte(69.0f, 74.0f, 34.0f, 42.0f, 4.0f, 8, (t0 ? 1.0f : 0.4f), 0);
  pcArte(108.0f, 74.0f, 34.0f, 42.0f, 4.0f, 2, (t0 ? 1.0f : 0.4f), 0);
  pcBorda(30.0f, 74.0f, 34.0f, 42.0f, 5.0f, PC_C(NV_C_GLASS_FG), 2.0f, (t0 ? 1.0f : 0.4f));
  pcTraco("M70 40H96", PC_C(NV_C_GLASS_FG), 1.6f, (t0 ? 1.0f : 0.4f));
  pcTraco("M92 36L96 40L92 44", PC_C(NV_C_GLASS_FG), 1.6f, (t0 ? 1.0f : 0.4f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcTexto(178.0f, 60.0f, 112.0f, i18n("Continuar"), 9.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.8f), 600, 0, NULL);
  pcArte(178.0f, 74.0f, 34.0f, 42.0f, 4.0f, 0, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcArte(217.0f, 74.0f, 34.0f, 42.0f, 4.0f, 8, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcArte(256.0f, 74.0f, 34.0f, 42.0f, 4.0f, 2, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcBorda(256.0f, 74.0f, 34.0f, 42.0f, 5.0f, PC_C(NV_C_GLASS_FG), 2.0f, (t1 != 0.0f ? 1.0f : 0.4f));
  pcTraco("M200 40H226", PC_C(NV_C_GLASS_FG), 1.6f, (t1 != 0.0f ? 1.0f : 0.4f));
  pcTraco("M222 36L226 40L222 44", PC_C(NV_C_GLASS_FG), 1.6f, (t1 != 0.0f ? 1.0f : 0.4f));
  pcTraco("M232 40H258", PC_C(NV_C_GLASS_FG), 1.6f, (t1 != 0.0f ? 1.0f : 0.4f));
  pcTraco("M254 36L258 40L254 44", PC_C(NV_C_GLASS_FG), 1.6f, (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_TV_HOME(void) {
  int t0 = !(pcV(AJ_TV_HOME) != 0.0f);
  float t1 = pcV(AJ_TV_HOME);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(34.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), ((t0 ? 1.0f : 0.4f) * 0.4f));
  pcArte(36.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, ((t0 ? 1.0f : 0.4f) * 0.4f), 0);
  pcRet(42.0f, 74.0f, 27.0f, 18.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.2f));
  pcRet(73.0f, 74.0f, 27.0f, 18.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.2f));
  pcRet(104.0f, 74.0f, 27.0f, 18.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.2f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(182.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.4f));
  pcArte(184.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, ((t1 != 0.0f ? 1.0f : 0.4f) * 0.4f), 0);
  pcTexto(190.0f, 60.0f, 80.0f, i18n("Nuvio"), 9.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 700, 0, NULL);
  pcArte(190.0f, 74.0f, 27.0f, 18.0f, 3.0f, 0, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcArte(221.0f, 74.0f, 27.0f, 18.0f, 3.0f, 8, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcArte(252.0f, 74.0f, 27.0f, 18.0f, 3.0f, 2, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_FAROL_AVISOS(void) {
  int t0 = !(pcV(AJ_FAROL_AVISOS) > 0.5f);
  int t1 = pcV(AJ_FAROL_AVISOS) > 0.5f;
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcIcone("aj_sparkles", 68.0f, 50.0f, 36.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(26.0f, 111.0f, 120.0f, i18n("Só quando eu abrir"), 9.5f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Só quando eu abrir"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 ? 0.2f : 0.035f));
  pcRet(182.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), ((t1 ? 1.0f : 0.4f) * 0.5f));
  pcArte(184.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, ((t1 ? 1.0f : 0.4f) * 0.5f), 0);
  pcRet(208.0f, 46.0f, 72.0f, 18.0f, 9.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t1 ? 1.0f : 0.4f));
  pcDisco(219.0f, 55.0f, 4.0f, PC_C(NV_C_AJ_MARCA_STALKER), (t1 ? 1.0f : 0.4f));
  pcRet(228.0f, 52.5f, 42.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.4f));
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.5f), (int)(t1 ? 700.0f : 500.0f), 1, NULL);
  if (t1) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_SENSE_SEGURAR_ILHA(void) {
  int t0 = !(pcV(AJ_SENSE_SEGURAR_ILHA) > 0.5f);
  int t1 = pcV(AJ_SENSE_SEGURAR_ILHA) > 0.5f;
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcIcone("aj_chevron-up", 40.0f, 50.0f, 36.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTraco("M80 68H92", PC_C(NV_C_GLASS_FG), 2.0f, ((t0 ? 1.0f : 0.4f) * 0.6f));
  pcIcone("aj_mic", 98.0f, 50.0f, 36.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Falar com o Sense"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 ? 0.2f : 0.035f));
  pcIcone("aj_chevron-up", 188.0f, 50.0f, 36.0f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.4f));
  pcTraco("M228 68H240", PC_C(NV_C_GLASS_FG), 2.0f, ((t1 ? 1.0f : 0.4f) * 0.6f));
  pcIcone("aj_sliders-horizontal", 246.0f, 50.0f, 36.0f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.4f));
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Central de controle"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.5f), (int)(t1 ? 700.0f : 500.0f), 1, NULL);
  if (t1) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_MEDIDOR(void) {
  float t0 = pcV(AJ_MEDIDOR);
  int t1 = pcV(AJ_MEDIDOR) > 1.5f;
  int t2 = pcV(AJ_MEDIDOR) > 2.5f;
  pcRet(37.0f, 17.0f, 246.0f, 142.0f, 10.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcArte(40.0f, 20.0f, 240.0f, 136.0f, 8.0f, 0, 1.0f, 0);
  pcRet(196.0f, 26.0f, fmaxf(0.0f, ((const float[]){ 0.0f, 46.0f, 62.0f, 78.0f })[pcI(pcV(AJ_MEDIDOR), 4)]), fmaxf(0.0f, ((const float[]){ 0.0f, 18.0f, 34.0f, 58.0f })[pcI(pcV(AJ_MEDIDOR), 4)]), 5.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.8f);
  if (t0 != 0.0f) {
    pcTexto(200.0f, 30.0f, 60.0f, "60 FPS", 10.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f, 700, 0, NULL);
  }
  if (t1) {
    pcTexto(200.0f, 45.0f, 60.0f, "214 MB", 9.0f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 0, NULL);
  }
  if (t2) {
    pcTraco("M202 78L214 68L226 74L240 64L264 70", PC_C(NV_C_AJ_MARCA_XTREAM), 1.8f, 1.0f);
  }
  pcTexto(40.0f, 168.0f, 240.0f, pcX(AJ_MEDIDOR), 14.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_QUALIDADE(void) {
  int t0 = ((const float[]){ 0.0f, 0.0f, 2.0f, 3.0f })[pcI(pcV(AJ_QUALIDADE), 4)] == 0.0f;
  int t1 = 0.0f < ((const float[]){ 0.0f, 0.0f, 2.0f, 3.0f })[pcI(pcV(AJ_QUALIDADE), 4)];
  int t2 = ((const float[]){ 0.0f, 0.0f, 2.0f, 3.0f })[pcI(pcV(AJ_QUALIDADE), 4)] == 1.0f;
  int t3 = 1.0f < ((const float[]){ 0.0f, 0.0f, 2.0f, 3.0f })[pcI(pcV(AJ_QUALIDADE), 4)];
  int t4 = ((const float[]){ 0.0f, 0.0f, 2.0f, 3.0f })[pcI(pcV(AJ_QUALIDADE), 4)] == 2.0f;
  int t5 = 2.0f < ((const float[]){ 0.0f, 0.0f, 2.0f, 3.0f })[pcI(pcV(AJ_QUALIDADE), 4)];
  int t6 = ((const float[]){ 0.0f, 0.0f, 2.0f, 3.0f })[pcI(pcV(AJ_QUALIDADE), 4)] == 3.0f;
  int t7 = 3.0f < ((const float[]){ 0.0f, 0.0f, 2.0f, 3.0f })[pcI(pcV(AJ_QUALIDADE), 4)];
  pcRet(34.0f, 18.0f, 252.0f, 27.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.18f : 0.05f));
  if (t0) {
    pcRet(34.0f, 22.0f, 3.0f, 19.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  }
  pcTexto(48.0f, 24.5f, 120.0f, "4K Remux", 12.0f, PC_C(NV_C_GLASS_FG), (t1 ? 0.3f : (t0 ? 1.0f : 0.65f)), (int)(t0 ? 700.0f : 600.0f), 0, NULL);
  pcTexto(190.0f, 25.5f, 56.0f, "62 GB", 10.0f, PC_C(NV_C_GLASS_FG), (t1 ? 0.3f : 0.7f), 500, 2, NULL);
  if (t1) {
    pcDisco(270.0f, 31.5f, 7.0f, PC_C(NV_C_PRESSURE_CRIT), 1.0f);
    pcTraco("M267.6 29.1L272.4 33.9M272.4 29.1L267.6 33.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  } else {
    if (t0) {
      pcDisco(270.0f, 31.5f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
      pcTraco("M267 31.5L269 34.1L273.4 28.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
    }
  }
  pcRet(34.0f, 49.0f, 252.0f, 27.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t2 ? 0.18f : 0.05f));
  if (t2) {
    pcRet(34.0f, 53.0f, 3.0f, 19.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  }
  pcTexto(48.0f, 55.5f, 120.0f, "4K WEB-DL", 12.0f, PC_C(NV_C_GLASS_FG), (t3 ? 0.3f : (t2 ? 1.0f : 0.65f)), (int)(t2 ? 700.0f : 600.0f), 0, NULL);
  pcTexto(190.0f, 56.5f, 56.0f, "18 GB", 10.0f, PC_C(NV_C_GLASS_FG), (t3 ? 0.3f : 0.7f), 500, 2, NULL);
  if (t3) {
    pcDisco(270.0f, 62.5f, 7.0f, PC_C(NV_C_PRESSURE_CRIT), 1.0f);
    pcTraco("M267.6 60.1L272.4 64.9M272.4 60.1L267.6 64.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  } else {
    if (t2) {
      pcDisco(270.0f, 62.5f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
      pcTraco("M267 62.5L269 65.1L273.4 59.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
    }
  }
  pcRet(34.0f, 80.0f, 252.0f, 27.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t4 ? 0.18f : 0.05f));
  if (t4) {
    pcRet(34.0f, 84.0f, 3.0f, 19.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  }
  pcTexto(48.0f, 86.5f, 120.0f, "1080p", 12.0f, PC_C(NV_C_GLASS_FG), (t5 ? 0.3f : (t4 ? 1.0f : 0.65f)), (int)(t4 ? 700.0f : 600.0f), 0, NULL);
  pcTexto(190.0f, 87.5f, 56.0f, "8 GB", 10.0f, PC_C(NV_C_GLASS_FG), (t5 ? 0.3f : 0.7f), 500, 2, NULL);
  if (t5) {
    pcDisco(270.0f, 93.5f, 7.0f, PC_C(NV_C_PRESSURE_CRIT), 1.0f);
    pcTraco("M267.6 91.1L272.4 95.9M272.4 91.1L267.6 95.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  } else {
    if (t4) {
      pcDisco(270.0f, 93.5f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
      pcTraco("M267 93.5L269 96.1L273.4 90.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
    }
  }
  pcRet(34.0f, 111.0f, 252.0f, 27.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t6 ? 0.18f : 0.05f));
  if (t6) {
    pcRet(34.0f, 115.0f, 3.0f, 19.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  }
  pcTexto(48.0f, 117.5f, 120.0f, "720p", 12.0f, PC_C(NV_C_GLASS_FG), (t7 ? 0.3f : (t6 ? 1.0f : 0.65f)), (int)(t6 ? 700.0f : 600.0f), 0, NULL);
  pcTexto(190.0f, 118.5f, 56.0f, "2 GB", 10.0f, PC_C(NV_C_GLASS_FG), (t7 ? 0.3f : 0.7f), 500, 2, NULL);
  if (t7) {
    pcDisco(270.0f, 124.5f, 7.0f, PC_C(NV_C_PRESSURE_CRIT), 1.0f);
    pcTraco("M267.6 122.1L272.4 126.9M272.4 122.1L267.6 126.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  } else {
    if (t6) {
      pcDisco(270.0f, 124.5f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
      pcTraco("M267 124.5L269 127.1L273.4 121.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
    }
  }
  pcTexto(24.0f, 154.0f, 272.0f, pcX(AJ_QUALIDADE), 14.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_FONTE_HDR(void) {
  int t0 = pcV(AJ_FONTE_HDR) > -0.5f;
  float t1 = (t0 ? (float)(pcV(AJ_FONTE_HDR) < 0.5f) : 0.0f);
  int t2 = pcV(AJ_FONTE_HDR) > 0.5f;
  float t3 = (t2 ? (float)(pcV(AJ_FONTE_HDR) < 1.5f) : 0.0f);
  int t4 = pcV(AJ_FONTE_HDR) > 1.5f;
  float t5 = (t4 ? (float)(pcV(AJ_FONTE_HDR) < 2.5f) : 0.0f);
  pcRet(16.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(26.0f, 40.0f, 72.0f, 16.0f, 8.0f, PC_C(NV_C_GOLD), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(26.0f, 43.0f, 72.0f, i18n("HDR"), 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t1 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcRet(26.0f, 64.0f, 72.0f, 16.0f, 8.0f, PC_C(NV_C_GLASS_FG), (((t1 != 0.0f ? 1.0f : 0.4f) * 0.7f) * 0.16f));
  pcTexto(26.0f, 67.0f, 72.0f, i18n("SDR"), 9.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.7f), 700, 1, NULL);
  pcRet(26.0f, 88.0f, 72.0f, 16.0f, 8.0f, PC_C(NV_C_GLASS_FG), (((t1 != 0.0f ? 1.0f : 0.4f) * 0.7f) * 0.16f));
  pcTexto(26.0f, 91.0f, 72.0f, i18n("SDR"), 9.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.7f), 700, 1, NULL);
  pcTexto(16.0f, 144.0f, 92.0f, i18n("Preferir"), 10.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(114.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 0.2f : 0.035f));
  pcRet(124.0f, 40.0f, 72.0f, 16.0f, 8.0f, PC_C(NV_C_GLASS_FG), ((t3 != 0.0f ? 1.0f : 0.4f) * 0.16f));
  pcTexto(124.0f, 43.0f, 72.0f, i18n("SDR"), 9.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcRet(124.0f, 64.0f, 72.0f, 16.0f, 8.0f, PC_C(NV_C_GOLD), (t3 != 0.0f ? 1.0f : 0.4f));
  pcTexto(124.0f, 67.0f, 72.0f, i18n("HDR"), 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t3 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcRet(124.0f, 88.0f, 72.0f, 16.0f, 8.0f, PC_C(NV_C_GLASS_FG), ((t3 != 0.0f ? 1.0f : 0.4f) * 0.16f));
  pcTexto(124.0f, 91.0f, 72.0f, i18n("SDR"), 9.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcTexto(114.0f, 144.0f, 92.0f, i18n("Indiferente"), 10.5f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.5f), (int)(t3 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(212.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 0.2f : 0.035f));
  pcRet(222.0f, 40.0f, 72.0f, 16.0f, 8.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.16f));
  pcTexto(222.0f, 43.0f, 72.0f, i18n("SDR"), 9.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcRet(222.0f, 64.0f, 72.0f, 16.0f, 8.0f, PC_C(NV_C_GLASS_FG), (((t5 != 0.0f ? 1.0f : 0.4f) * 0.7f) * 0.16f));
  pcTexto(222.0f, 67.0f, 72.0f, i18n("SDR"), 9.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.7f), 700, 1, NULL);
  pcRet(222.0f, 88.0f, 72.0f, 16.0f, 8.0f, PC_C(NV_C_GOLD), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.45f));
  pcTexto(222.0f, 91.0f, 72.0f, i18n("HDR"), 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.45f), 700, 1, NULL);
  pcTexto(212.0f, 144.0f, 92.0f, i18n("Evitar"), 10.5f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.5f), (int)(t5 != 0.0f ? 700.0f : 500.0f), 1, NULL);
}
static void pc_c_FONTE_PRIORIDADE(void) {
  float t0 = pcV(AJ_FONTE_PRIORIDADE);
  int t1 = ((const float[]){ 1.0f, 0.0f, 3.0f, 2.0f })[pcI(t0, 4)] == 0.0f;
  int t2 = ((const float[]){ 1.0f, 0.0f, 3.0f, 2.0f })[pcI(t0, 4)] == 1.0f;
  int t3 = ((const float[]){ 1.0f, 0.0f, 3.0f, 2.0f })[pcI(t0, 4)] == 2.0f;
  int t4 = ((const float[]){ 1.0f, 0.0f, 3.0f, 2.0f })[pcI(t0, 4)] == 3.0f;
  pcRet(34.0f, 18.0f, 252.0f, 27.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t1 ? 0.18f : 0.05f));
  if (t1) {
    pcRet(34.0f, 22.0f, 3.0f, 19.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  }
  pcTexto(48.0f, 24.5f, 120.0f, "4K Remux", 12.0f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.65f), (int)(t1 ? 700.0f : 600.0f), 0, NULL);
  pcTexto(190.0f, 25.5f, 56.0f, "62 GB", 10.0f, PC_C(NV_C_GLASS_FG), 0.7f, 500, 2, NULL);
  if (t1) {
    pcDisco(270.0f, 31.5f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
    pcTraco("M267 31.5L269 34.1L273.4 28.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  }
  pcRet(34.0f, 49.0f, 252.0f, 27.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t2 ? 0.18f : 0.05f));
  if (t2) {
    pcRet(34.0f, 53.0f, 3.0f, 19.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  }
  pcTexto(48.0f, 55.5f, 120.0f, "4K WEB-DL", 12.0f, PC_C(NV_C_GLASS_FG), (t2 ? 1.0f : 0.65f), (int)(t2 ? 700.0f : 600.0f), 0, NULL);
  pcTexto(190.0f, 56.5f, 56.0f, "18 GB", 10.0f, PC_C(NV_C_GLASS_FG), 0.7f, 500, 2, NULL);
  if (t2) {
    pcDisco(270.0f, 62.5f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
    pcTraco("M267 62.5L269 65.1L273.4 59.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  }
  pcRet(34.0f, 80.0f, 252.0f, 27.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t3 ? 0.18f : 0.05f));
  if (t3) {
    pcRet(34.0f, 84.0f, 3.0f, 19.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  }
  pcTexto(48.0f, 86.5f, 120.0f, "1080p", 12.0f, PC_C(NV_C_GLASS_FG), (t3 ? 1.0f : 0.65f), (int)(t3 ? 700.0f : 600.0f), 0, NULL);
  pcTexto(190.0f, 87.5f, 56.0f, "8 GB", 10.0f, PC_C(NV_C_GLASS_FG), 0.7f, 500, 2, NULL);
  if (t3) {
    pcDisco(270.0f, 93.5f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
    pcTraco("M267 93.5L269 96.1L273.4 90.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  }
  pcRet(34.0f, 111.0f, 252.0f, 27.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t4 ? 0.18f : 0.05f));
  if (t4) {
    pcRet(34.0f, 115.0f, 3.0f, 19.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  }
  pcTexto(48.0f, 117.5f, 120.0f, "720p", 12.0f, PC_C(NV_C_GLASS_FG), (t4 ? 1.0f : 0.65f), (int)(t4 ? 700.0f : 600.0f), 0, NULL);
  pcTexto(190.0f, 118.5f, 56.0f, "2 GB", 10.0f, PC_C(NV_C_GLASS_FG), 0.7f, 500, 2, NULL);
  if (t4) {
    pcDisco(270.0f, 124.5f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
    pcTraco("M267 124.5L269 127.1L273.4 121.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  }
  pcRet(62.0f, 154.0f, 80.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.15f);
  pcRet(62.0f, 154.0f, fmaxf(0.0f, (80.0f * ((const float[]){ 0.62f, 1.0f, 0.3f, 0.5f })[pcI(t0, 4)])), 5.0f, 2.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(178.0f, 154.0f, 80.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.15f);
  pcRet(178.0f, 154.0f, fmaxf(0.0f, (80.0f * ((const float[]){ 0.62f, 0.25f, 1.0f, 0.5f })[pcI(t0, 4)])), 5.0f, 2.5f, PC_C(NV_C_GOLD), 1.0f);
  pcTexto(62.0f, 163.0f, 80.0f, i18n("Qualidade"), 10.0f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 1, NULL);
  pcTexto(178.0f, 163.0f, 80.0f, i18n("Rapidez"), 10.0f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 1, NULL);
}
static void pc_c_FONTE_REPOR(void) {
  float t0 = pcV(AJ_FONTE_REPOR);
  pcArte(22.0f, 52.0f, 60.0f, 42.0f, 6.0f, 0, (0.0f <= t0 ? 1.0f : 0.18f), 0);
  if (0.0f < t0) {
    pcDisco(52.0f, 73.0f, 7.0f, PC_C(NV_C_PRESSURE_CRIT), 1.0f);
    pcTraco("M49.6 70.6L54.4 75.4M54.4 70.6L49.6 75.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  } else {
    if (0.0f == t0) {
      pcDisco(52.0f, 73.0f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
      pcTraco("M49 73L51 75.6L55.4 70.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
    }
  }
  if (0.0f < t0) {
    pcTraco("M83 73H93", PC_C(NV_C_GLASS_FG), 1.6f, 0.9f);
    pcTraco("M89 69L93 73L89 77", PC_C(NV_C_GLASS_FG), 1.6f, 0.9f);
  }
  pcArte(94.0f, 52.0f, 60.0f, 42.0f, 6.0f, 8, (1.0f <= t0 ? 1.0f : 0.18f), 0);
  if (1.0f < t0) {
    pcDisco(124.0f, 73.0f, 7.0f, PC_C(NV_C_PRESSURE_CRIT), 1.0f);
    pcTraco("M121.6 70.6L126.4 75.4M126.4 70.6L121.6 75.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  } else {
    if (1.0f == t0) {
      pcDisco(124.0f, 73.0f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
      pcTraco("M121 73L123 75.6L127.4 70.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
    }
  }
  if (1.0f < t0) {
    pcTraco("M155 73H165", PC_C(NV_C_GLASS_FG), 1.6f, 0.9f);
    pcTraco("M161 69L165 73L161 77", PC_C(NV_C_GLASS_FG), 1.6f, 0.9f);
  }
  pcArte(166.0f, 52.0f, 60.0f, 42.0f, 6.0f, 2, (2.0f <= t0 ? 1.0f : 0.18f), 0);
  if (2.0f < t0) {
    pcDisco(196.0f, 73.0f, 7.0f, PC_C(NV_C_PRESSURE_CRIT), 1.0f);
    pcTraco("M193.6 70.6L198.4 75.4M198.4 70.6L193.6 75.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  } else {
    if (2.0f == t0) {
      pcDisco(196.0f, 73.0f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
      pcTraco("M193 73L195 75.6L199.4 70.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
    }
  }
  if (2.0f < t0) {
    pcTraco("M227 73H237", PC_C(NV_C_GLASS_FG), 1.6f, 0.9f);
    pcTraco("M233 69L237 73L233 77", PC_C(NV_C_GLASS_FG), 1.6f, 0.9f);
  }
  pcArte(238.0f, 52.0f, 60.0f, 42.0f, 6.0f, 7, (3.0f <= t0 ? 1.0f : 0.18f), 0);
  if (3.0f < t0) {
    pcDisco(268.0f, 73.0f, 7.0f, PC_C(NV_C_PRESSURE_CRIT), 1.0f);
    pcTraco("M265.6 70.6L270.4 75.4M270.4 70.6L265.6 75.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  } else {
    if (3.0f == t0) {
      pcDisco(268.0f, 73.0f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
      pcTraco("M265 73L267 75.6L271.4 70.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
    }
  }
  if (3.0f < t0) {
    pcTraco("M299 73H309", PC_C(NV_C_GLASS_FG), 1.6f, 0.9f);
    pcTraco("M305 69L309 73L305 77", PC_C(NV_C_GLASS_FG), 1.6f, 0.9f);
  }
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_FONTE_REPOR), 18.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_TAM_MAX(void) {
  float t0 = ((const float[]){ 999.0f, 1.0f, 2.0f, 4.0f, 8.0f, 15.0f, 30.0f })[pcI(pcV(AJ_TAM_MAX), 7)];
  int t1 = ((const float[]){ 0.0f, 3.0f, 3.0f, 3.0f, 2.0f, 2.0f, 1.0f })[pcI(pcV(AJ_TAM_MAX), 7)] == 0.0f;
  int t2 = ((const float[]){ 0.0f, 3.0f, 3.0f, 3.0f, 2.0f, 2.0f, 1.0f })[pcI(pcV(AJ_TAM_MAX), 7)] == 1.0f;
  int t3 = ((const float[]){ 0.0f, 3.0f, 3.0f, 3.0f, 2.0f, 2.0f, 1.0f })[pcI(pcV(AJ_TAM_MAX), 7)] == 2.0f;
  int t4 = ((const float[]){ 0.0f, 3.0f, 3.0f, 3.0f, 2.0f, 2.0f, 1.0f })[pcI(pcV(AJ_TAM_MAX), 7)] == 3.0f;
  pcRet(34.0f, 18.0f, 252.0f, 27.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t1 ? 0.18f : 0.05f));
  if (t1) {
    pcRet(34.0f, 22.0f, 3.0f, 19.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  }
  pcTexto(48.0f, 24.5f, 120.0f, "4K Remux", 12.0f, PC_C(NV_C_GLASS_FG), (62.0f > t0 ? 0.3f : (t1 ? 1.0f : 0.65f)), (int)(t1 ? 700.0f : 600.0f), 0, NULL);
  pcTexto(190.0f, 25.5f, 56.0f, "62 GB", 10.0f, PC_C(NV_C_GLASS_FG), (62.0f > t0 ? 0.3f : 0.7f), 500, 2, NULL);
  if (62.0f > t0) {
    pcDisco(270.0f, 31.5f, 7.0f, PC_C(NV_C_PRESSURE_CRIT), 1.0f);
    pcTraco("M267.6 29.1L272.4 33.9M272.4 29.1L267.6 33.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  } else {
    if (t1) {
      pcDisco(270.0f, 31.5f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
      pcTraco("M267 31.5L269 34.1L273.4 28.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
    }
  }
  pcRet(34.0f, 49.0f, 252.0f, 27.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t2 ? 0.18f : 0.05f));
  if (t2) {
    pcRet(34.0f, 53.0f, 3.0f, 19.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  }
  pcTexto(48.0f, 55.5f, 120.0f, "4K WEB-DL", 12.0f, PC_C(NV_C_GLASS_FG), (18.0f > t0 ? 0.3f : (t2 ? 1.0f : 0.65f)), (int)(t2 ? 700.0f : 600.0f), 0, NULL);
  pcTexto(190.0f, 56.5f, 56.0f, "18 GB", 10.0f, PC_C(NV_C_GLASS_FG), (18.0f > t0 ? 0.3f : 0.7f), 500, 2, NULL);
  if (18.0f > t0) {
    pcDisco(270.0f, 62.5f, 7.0f, PC_C(NV_C_PRESSURE_CRIT), 1.0f);
    pcTraco("M267.6 60.1L272.4 64.9M272.4 60.1L267.6 64.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  } else {
    if (t2) {
      pcDisco(270.0f, 62.5f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
      pcTraco("M267 62.5L269 65.1L273.4 59.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
    }
  }
  pcRet(34.0f, 80.0f, 252.0f, 27.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t3 ? 0.18f : 0.05f));
  if (t3) {
    pcRet(34.0f, 84.0f, 3.0f, 19.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  }
  pcTexto(48.0f, 86.5f, 120.0f, "1080p", 12.0f, PC_C(NV_C_GLASS_FG), (8.0f > t0 ? 0.3f : (t3 ? 1.0f : 0.65f)), (int)(t3 ? 700.0f : 600.0f), 0, NULL);
  pcTexto(190.0f, 87.5f, 56.0f, "8 GB", 10.0f, PC_C(NV_C_GLASS_FG), (8.0f > t0 ? 0.3f : 0.7f), 500, 2, NULL);
  if (8.0f > t0) {
    pcDisco(270.0f, 93.5f, 7.0f, PC_C(NV_C_PRESSURE_CRIT), 1.0f);
    pcTraco("M267.6 91.1L272.4 95.9M272.4 91.1L267.6 95.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  } else {
    if (t3) {
      pcDisco(270.0f, 93.5f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
      pcTraco("M267 93.5L269 96.1L273.4 90.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
    }
  }
  pcRet(34.0f, 111.0f, 252.0f, 27.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t4 ? 0.18f : 0.05f));
  if (t4) {
    pcRet(34.0f, 115.0f, 3.0f, 19.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  }
  pcTexto(48.0f, 117.5f, 120.0f, "720p", 12.0f, PC_C(NV_C_GLASS_FG), (2.0f > t0 ? 0.3f : (t4 ? 1.0f : 0.65f)), (int)(t4 ? 700.0f : 600.0f), 0, NULL);
  pcTexto(190.0f, 118.5f, 56.0f, "2 GB", 10.0f, PC_C(NV_C_GLASS_FG), (2.0f > t0 ? 0.3f : 0.7f), 500, 2, NULL);
  if (2.0f > t0) {
    pcDisco(270.0f, 124.5f, 7.0f, PC_C(NV_C_PRESSURE_CRIT), 1.0f);
    pcTraco("M267.6 122.1L272.4 126.9M272.4 122.1L267.6 126.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  } else {
    if (t4) {
      pcDisco(270.0f, 124.5f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
      pcTraco("M267 124.5L269 127.1L273.4 121.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
    }
  }
  pcTexto(24.0f, 154.0f, 272.0f, pcX(AJ_TAM_MAX), 14.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_TAM_MIN(void) {
  float t0 = ((const float[]){ 0.0f, 1.0f, 2.0f, 4.0f, 8.0f, 15.0f, 30.0f })[pcI(pcV(AJ_TAM_MIN), 7)];
  int t1 = pcV(AJ_TAM_MIN) > 5.5f;
  int t2 = (t1 ? 0.0f : 1.0f) == 0.0f;
  int t3 = (t1 ? 0.0f : 1.0f) == 1.0f;
  int t4 = (t1 ? 0.0f : 1.0f) == 2.0f;
  int t5 = (t1 ? 0.0f : 1.0f) == 3.0f;
  pcRet(34.0f, 18.0f, 252.0f, 27.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t2 ? 0.18f : 0.05f));
  if (t2) {
    pcRet(34.0f, 22.0f, 3.0f, 19.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  }
  pcTexto(48.0f, 24.5f, 120.0f, "4K Remux", 12.0f, PC_C(NV_C_GLASS_FG), (62.0f < t0 ? 0.3f : (t2 ? 1.0f : 0.65f)), (int)(t2 ? 700.0f : 600.0f), 0, NULL);
  pcTexto(190.0f, 25.5f, 56.0f, "62 GB", 10.0f, PC_C(NV_C_GLASS_FG), (62.0f < t0 ? 0.3f : 0.7f), 500, 2, NULL);
  if (62.0f < t0) {
    pcDisco(270.0f, 31.5f, 7.0f, PC_C(NV_C_PRESSURE_CRIT), 1.0f);
    pcTraco("M267.6 29.1L272.4 33.9M272.4 29.1L267.6 33.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  } else {
    if (t2) {
      pcDisco(270.0f, 31.5f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
      pcTraco("M267 31.5L269 34.1L273.4 28.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
    }
  }
  pcRet(34.0f, 49.0f, 252.0f, 27.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t3 ? 0.18f : 0.05f));
  if (t3) {
    pcRet(34.0f, 53.0f, 3.0f, 19.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  }
  pcTexto(48.0f, 55.5f, 120.0f, "4K WEB-DL", 12.0f, PC_C(NV_C_GLASS_FG), (18.0f < t0 ? 0.3f : (t3 ? 1.0f : 0.65f)), (int)(t3 ? 700.0f : 600.0f), 0, NULL);
  pcTexto(190.0f, 56.5f, 56.0f, "18 GB", 10.0f, PC_C(NV_C_GLASS_FG), (18.0f < t0 ? 0.3f : 0.7f), 500, 2, NULL);
  if (18.0f < t0) {
    pcDisco(270.0f, 62.5f, 7.0f, PC_C(NV_C_PRESSURE_CRIT), 1.0f);
    pcTraco("M267.6 60.1L272.4 64.9M272.4 60.1L267.6 64.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  } else {
    if (t3) {
      pcDisco(270.0f, 62.5f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
      pcTraco("M267 62.5L269 65.1L273.4 59.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
    }
  }
  pcRet(34.0f, 80.0f, 252.0f, 27.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t4 ? 0.18f : 0.05f));
  if (t4) {
    pcRet(34.0f, 84.0f, 3.0f, 19.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  }
  pcTexto(48.0f, 86.5f, 120.0f, "1080p", 12.0f, PC_C(NV_C_GLASS_FG), (8.0f < t0 ? 0.3f : (t4 ? 1.0f : 0.65f)), (int)(t4 ? 700.0f : 600.0f), 0, NULL);
  pcTexto(190.0f, 87.5f, 56.0f, "8 GB", 10.0f, PC_C(NV_C_GLASS_FG), (8.0f < t0 ? 0.3f : 0.7f), 500, 2, NULL);
  if (8.0f < t0) {
    pcDisco(270.0f, 93.5f, 7.0f, PC_C(NV_C_PRESSURE_CRIT), 1.0f);
    pcTraco("M267.6 91.1L272.4 95.9M272.4 91.1L267.6 95.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  } else {
    if (t4) {
      pcDisco(270.0f, 93.5f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
      pcTraco("M267 93.5L269 96.1L273.4 90.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
    }
  }
  pcRet(34.0f, 111.0f, 252.0f, 27.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t5 ? 0.18f : 0.05f));
  if (t5) {
    pcRet(34.0f, 115.0f, 3.0f, 19.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  }
  pcTexto(48.0f, 117.5f, 120.0f, "720p", 12.0f, PC_C(NV_C_GLASS_FG), (2.0f < t0 ? 0.3f : (t5 ? 1.0f : 0.65f)), (int)(t5 ? 700.0f : 600.0f), 0, NULL);
  pcTexto(190.0f, 118.5f, 56.0f, "2 GB", 10.0f, PC_C(NV_C_GLASS_FG), (2.0f < t0 ? 0.3f : 0.7f), 500, 2, NULL);
  if (2.0f < t0) {
    pcDisco(270.0f, 124.5f, 7.0f, PC_C(NV_C_PRESSURE_CRIT), 1.0f);
    pcTraco("M267.6 122.1L272.4 126.9M272.4 122.1L267.6 126.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  } else {
    if (t5) {
      pcDisco(270.0f, 124.5f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
      pcTraco("M267 124.5L269 127.1L273.4 121.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
    }
  }
  pcTexto(24.0f, 154.0f, 272.0f, pcX(AJ_TAM_MIN), 14.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_FONTE_ORDEM_USO(void) {
  int t0 = pcV(AJ_FONTE_ORDEM_USO) > -0.5f;
  float t1 = (t0 ? (float)(pcV(AJ_FONTE_ORDEM_USO) < 0.5f) : 0.0f);
  int t2 = pcV(AJ_FONTE_ORDEM_USO) > 0.5f;
  float t3 = (t2 ? (float)(pcV(AJ_FONTE_ORDEM_USO) < 1.5f) : 0.0f);
  int t4 = pcV(AJ_FONTE_ORDEM_USO) > 1.5f;
  float t5 = (t4 ? (float)(pcV(AJ_FONTE_ORDEM_USO) < 2.5f) : 0.0f);
  pcRet(16.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(26.0f, 36.0f, 72.0f, 20.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.28f));
  pcTexto(32.0f, 41.0f, 60.0f, "4K", 9.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(26.0f, 61.0f, 72.0f, 20.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.08f));
  pcTexto(32.0f, 66.0f, 60.0f, "1080p", 9.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(26.0f, 86.0f, 72.0f, 20.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.08f));
  pcTexto(32.0f, 91.0f, 60.0f, "720p", 9.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcTexto(16.0f, 144.0f, 92.0f, i18n("Não"), 10.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(114.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 0.2f : 0.035f));
  pcRet(124.0f, 36.0f, 72.0f, 20.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t3 != 0.0f ? 1.0f : 0.4f) * 0.28f));
  pcTexto(130.0f, 41.0f, 60.0f, "1º · 4K", 9.5f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(124.0f, 61.0f, 72.0f, 20.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t3 != 0.0f ? 1.0f : 0.4f) * 0.08f));
  pcTexto(130.0f, 66.0f, 60.0f, "2º · 4K", 9.5f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(124.0f, 86.0f, 72.0f, 20.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t3 != 0.0f ? 1.0f : 0.4f) * 0.08f));
  pcTexto(130.0f, 91.0f, 60.0f, "1080p", 9.5f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcTexto(114.0f, 144.0f, 92.0f, i18n("Para desempatar"), 10.5f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.5f), (int)(t3 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(212.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 0.2f : 0.035f));
  pcRet(222.0f, 36.0f, 72.0f, 20.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.28f));
  pcTexto(228.0f, 41.0f, 60.0f, "1º", 9.5f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(222.0f, 61.0f, 72.0f, 20.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.08f));
  pcTexto(228.0f, 66.0f, 60.0f, "2º", 9.5f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(222.0f, 86.0f, 72.0f, 20.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.08f));
  pcTexto(228.0f, 91.0f, 60.0f, "3º", 9.5f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcTexto(212.0f, 144.0f, 92.0f, i18n("Ordem estrita"), 10.5f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.5f), (int)(t5 != 0.0f ? 700.0f : 500.0f), 1, NULL);
}
static void pc_c_FONTE_AUTO(void) {
  int t0 = !(pcV(AJ_FONTE_AUTO) > 0.5f);
  int t1 = pcV(AJ_FONTE_AUTO) > 0.5f;
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(30.0f, 32.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.28f));
  pcTexto(38.0f, 35.6f, 96.0f, "1080p", 9.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(30.0f, 54.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.07f));
  pcTexto(38.0f, 57.6f, 96.0f, "4K", 9.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(30.0f, 76.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.07f));
  pcTexto(38.0f, 79.6f, 96.0f, "720p", 9.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 0, NULL);
  pcBorda(30.0f, 54.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_ACCENT), 1.7f, (t0 ? 1.0f : 0.4f));
  pcDisco(130.0f, 63.0f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), (t0 ? 1.0f : 0.4f));
  pcTraco("M127 63L129 65.6L133.4 60.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, (t0 ? 1.0f : 0.4f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Melhor fonte"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 ? 0.2f : 0.035f));
  pcRet(178.0f, 32.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.28f));
  pcTexto(186.0f, 35.6f, 96.0f, "1080p", 9.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(178.0f, 54.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.07f));
  pcTexto(186.0f, 57.6f, 96.0f, "4K", 9.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(178.0f, 76.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.07f));
  pcTexto(186.0f, 79.6f, 96.0f, "720p", 9.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.4f), 600, 0, NULL);
  pcBorda(178.0f, 32.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_ACCENT), 1.7f, (t1 ? 1.0f : 0.4f));
  pcDisco(278.0f, 41.0f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), (t1 ? 1.0f : 0.4f));
  pcTraco("M275 41L277 43.6L281.4 38.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, (t1 ? 1.0f : 0.4f));
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Primeira da lista"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.5f), (int)(t1 ? 700.0f : 500.0f), 1, NULL);
  if (t1) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_FONTE_ORDEM_ADDON(void) {
  int t0 = !(pcV(AJ_FONTE_ORDEM_ADDON) > 0.5f);
  int t1 = pcV(AJ_FONTE_ORDEM_ADDON) > 0.5f;
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(30.0f, 32.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.28f));
  pcTexto(38.0f, 35.6f, 96.0f, "4K", 9.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(30.0f, 54.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.07f));
  pcTexto(38.0f, 57.6f, 96.0f, "4K", 9.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(30.0f, 76.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.07f));
  pcTexto(38.0f, 79.6f, 96.0f, "1080p", 9.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(30.0f, 98.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.07f));
  pcTexto(38.0f, 101.6f, 96.0f, "720p", 9.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 0, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Por qualidade"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 ? 0.2f : 0.035f));
  pcRet(178.0f, 32.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.28f));
  pcTexto(186.0f, 35.6f, 96.0f, "1080p", 9.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(178.0f, 54.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.07f));
  pcTexto(186.0f, 57.6f, 96.0f, "4K", 9.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(178.0f, 76.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.07f));
  pcTexto(186.0f, 79.6f, 96.0f, "720p", 9.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(178.0f, 98.0f, 112.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.07f));
  pcTexto(186.0f, 101.6f, 96.0f, "4K", 9.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.4f), 600, 0, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Do add-on"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.5f), (int)(t1 ? 700.0f : 500.0f), 1, NULL);
  if (t1) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_FONTE_TOCAR_CONFERINDO(void) {
  int t0 = !(pcV(AJ_FONTE_TOCAR_CONFERINDO) != 0.0f);
  float t1 = pcV(AJ_FONTE_TOCAR_CONFERINDO);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(34.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), ((t0 ? 1.0f : 0.4f) * 0.4f));
  pcArte(36.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, ((t0 ? 1.0f : 0.4f) * 0.4f), 0);
  pcAnel(86.0f, 70.0f, 12.0f, PC_C(NV_C_GLASS_FG), 2.6f, ((t0 ? 1.0f : 0.4f) * 0.9f));
  pcTexto(26.0f, 111.0f, 120.0f, i18n("Confere, depois toca"), 9.5f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(182.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t1 != 0.0f ? 1.0f : 0.4f));
  pcArte(184.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcArea("M228 60L244 70L228 80Z", PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(174.0f, 111.0f, 120.0f, i18n("Toca enquanto confere"), 9.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_FONTE_REGEX_MODELO(void) {
  float t0 = pcV(AJ_FONTE_REGEX_MODELO);
  float t1 = pcOuN(pcOuN(pcOuN(pcOuN(pcOuN(pcOuN((float)(t0 < 0.5f), (float)((t0 == 1.0f && 0))), (float)((t0 == 2.0f && 1))), (float)((t0 == 3.0f && 0))), (float)((t0 == 4.0f && 0))), (float)((t0 == 5.0f && 0))), (float)((t0 == 6.0f && 0)));
  float t2 = pcOuN(pcOuN(pcOuN(pcOuN(pcOuN(pcOuN((float)(t0 < 0.5f), (float)((t0 == 1.0f && 1))), (float)((t0 == 2.0f && 0))), (float)((t0 == 3.0f && 0))), (float)((t0 == 4.0f && 0))), (float)((t0 == 5.0f && 0))), (float)((t0 == 6.0f && 1)));
  float t3 = pcOuN(pcOuN(pcOuN(pcOuN(pcOuN(pcOuN((float)(t0 < 0.5f), (float)((t0 == 1.0f && 0))), (float)((t0 == 2.0f && 0))), (float)((t0 == 3.0f && 1))), (float)((t0 == 4.0f && 0))), (float)((t0 == 5.0f && 0))), (float)((t0 == 6.0f && 0)));
  float t4 = pcOuN(pcOuN(pcOuN(pcOuN(pcOuN(pcOuN((float)(t0 < 0.5f), (float)((t0 == 1.0f && 0))), (float)((t0 == 2.0f && 0))), (float)((t0 == 3.0f && 0))), (float)((t0 == 4.0f && 1))), (float)((t0 == 5.0f && 0))), (float)((t0 == 6.0f && 1)));
  float t5 = pcOuN(pcOuN(pcOuN(pcOuN(pcOuN(pcOuN((float)(t0 < 0.5f), (float)((t0 == 1.0f && 0))), (float)((t0 == 2.0f && 0))), (float)((t0 == 3.0f && 0))), (float)((t0 == 4.0f && 0))), (float)((t0 == 5.0f && 1))), (float)((t0 == 6.0f && 0)));
  float t6 = pcOuN(pcOuN(pcOuN(pcOuN(pcOuN(pcOuN((float)(t0 < 0.5f), (float)((t0 == 1.0f && 0))), (float)((t0 == 2.0f && 0))), (float)((t0 == 3.0f && 0))), (float)((t0 == 4.0f && 0))), (float)((t0 == 5.0f && 0))), (float)((t0 == 6.0f && 1)));
  pcIcone("aj_regex", 34.0f, 28.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(68.0f, 30.0f, 220.0f, pcX(AJ_FONTE_REGEX_MODELO), 15.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcRet(24.0f, 66.0f, 132.0f, 27.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.17f : 0.04f));
  pcTexto(36.0f, 73.0f, 90.0f, "PT-BR 1080p", 10.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.35f), 600, 0, NULL);
  if (t1 != 0.0f) {
    pcDisco(142.0f, 79.5f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
    pcTraco("M139 79.5L141 82.1L145.4 76.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  }
  pcRet(164.0f, 66.0f, 132.0f, 27.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t2 != 0.0f ? 0.17f : 0.04f));
  pcTexto(176.0f, 73.0f, 90.0f, "ES 4K", 10.5f, PC_C(NV_C_GLASS_FG), (t2 != 0.0f ? 1.0f : 0.35f), 600, 0, NULL);
  if (t2 != 0.0f) {
    pcDisco(282.0f, 79.5f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
    pcTraco("M279 79.5L281 82.1L285.4 76.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  }
  pcRet(24.0f, 100.0f, 132.0f, 27.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 0.17f : 0.04f));
  pcTexto(36.0f, 107.0f, 90.0f, "EN 1080p", 10.5f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.35f), 600, 0, NULL);
  if (t3 != 0.0f) {
    pcDisco(142.0f, 113.5f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
    pcTraco("M139 113.5L141 116.1L145.4 110.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  }
  pcRet(164.0f, 100.0f, 132.0f, 27.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t4 != 0.0f ? 0.17f : 0.04f));
  pcTexto(176.0f, 107.0f, 90.0f, "MULTI 4K", 10.5f, PC_C(NV_C_GLASS_FG), (t4 != 0.0f ? 1.0f : 0.35f), 600, 0, NULL);
  if (t4 != 0.0f) {
    pcDisco(282.0f, 113.5f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
    pcTraco("M279 113.5L281 116.1L285.4 110.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  }
  pcRet(24.0f, 134.0f, 132.0f, 27.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 0.17f : 0.04f));
  pcTexto(36.0f, 141.0f, 90.0f, "DUAL 1080p", 10.5f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.35f), 600, 0, NULL);
  if (t5 != 0.0f) {
    pcDisco(142.0f, 147.5f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
    pcTraco("M139 147.5L141 150.1L145.4 144.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  }
  pcRet(164.0f, 134.0f, 132.0f, 27.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t6 != 0.0f ? 0.17f : 0.04f));
  pcTexto(176.0f, 141.0f, 90.0f, "4K Remux", 10.5f, PC_C(NV_C_GLASS_FG), (t6 != 0.0f ? 1.0f : 0.35f), 600, 0, NULL);
  if (t6 != 0.0f) {
    pcDisco(282.0f, 147.5f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
    pcTraco("M279 147.5L281 150.1L285.4 144.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  }
}
static void pc_c_FONTE_TEXTO(void) {
  int t0 = pcV(AJ_FONTE_TEXTO) > 2.5f;
  int t1 = (t0 ? 1.0f : pcV(AJ_FONTE_TEXTO)) > -0.5f;
  float t2 = (t1 ? (float)((t0 ? 1.0f : pcV(AJ_FONTE_TEXTO)) < 0.5f) : 0.0f);
  int t3 = (t0 ? 1.0f : pcV(AJ_FONTE_TEXTO)) > 0.5f;
  float t4 = (t3 ? (float)((t0 ? 1.0f : pcV(AJ_FONTE_TEXTO)) < 1.5f) : 0.0f);
  int t5 = (t0 ? 1.0f : pcV(AJ_FONTE_TEXTO)) > 1.5f;
  float t6 = (t5 ? (float)((t0 ? 1.0f : pcV(AJ_FONTE_TEXTO)) < 2.5f) : 0.0f);
  pcRet(16.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t2 != 0.0f ? 0.2f : 0.035f));
  pcTexto(26.0f, 46.0f, 74.0f, "4K WEB-DL", 12.0f, PC_C(NV_C_GLASS_FG), (t2 != 0.0f ? 1.0f : 0.4f), 700, 0, NULL);
  pcRet(26.0f, 68.0f, 34.0f, 16.0f, 8.0f, PC_C(NV_C_GOLD), (t2 != 0.0f ? 1.0f : 0.4f));
  pcTexto(26.0f, 71.0f, 34.0f, i18n("HDR"), 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t2 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcTexto(26.0f, 94.0f, 74.0f, "18 GB", 10.0f, PC_C(NV_C_GLASS_FG), ((t2 != 0.0f ? 1.0f : 0.4f) * 0.7f), 500, 0, NULL);
  pcTexto(16.0f, 144.0f, 92.0f, i18n("Do Nuvio"), 10.5f, PC_C(NV_C_GLASS_FG), (t2 != 0.0f ? 1.0f : 0.5f), (int)(t2 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(114.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t4 != 0.0f ? 0.2f : 0.035f));
  pcRet(124.0f, 46.0f, 72.0f, 5.0f, 2.0f, PC_C(NV_C_GLASS_FG), ((t4 != 0.0f ? 1.0f : 0.4f) * 0.7f));
  pcRet(124.0f, 59.0f, 64.0f, 5.0f, 2.0f, PC_C(NV_C_GLASS_FG), ((t4 != 0.0f ? 1.0f : 0.4f) * 0.7f));
  pcRet(124.0f, 72.0f, 70.0f, 5.0f, 2.0f, PC_C(NV_C_GLASS_FG), ((t4 != 0.0f ? 1.0f : 0.4f) * 0.7f));
  pcRet(124.0f, 85.0f, 40.0f, 5.0f, 2.0f, PC_C(NV_C_GLASS_FG), ((t4 != 0.0f ? 1.0f : 0.4f) * 0.7f));
  pcTexto(114.0f, 144.0f, 92.0f, (t0 ? i18n("Completo") : i18n("Do add-on")), 10.5f, PC_C(NV_C_GLASS_FG), (t4 != 0.0f ? 1.0f : 0.5f), (int)(t4 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(212.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t6 != 0.0f ? 0.2f : 0.035f));
  pcArte(222.0f, 50.0f, 72.0f, 40.0f, 0.0f, 12, (t6 != 0.0f ? 1.0f : 0.4f), 1);
  pcTexto(212.0f, 144.0f, 92.0f, i18n("Logo do título"), 10.5f, PC_C(NV_C_GLASS_FG), (t6 != 0.0f ? 1.0f : 0.5f), (int)(t6 != 0.0f ? 700.0f : 500.0f), 1, NULL);
}
static void pc_c_SELOS_CORES(void) {
  int t0 = !(pcV(AJ_SELOS_CORES) != 0.0f);
  float t1 = pcV(AJ_SELOS_CORES);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(36.0f, 44.0f, 46.0f, 16.0f, 8.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.16f));
  pcTexto(36.0f, 47.0f, 46.0f, "4K", 9.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 700, 1, NULL);
  pcRet(88.0f, 44.0f, 46.0f, 16.0f, 8.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.16f));
  pcTexto(88.0f, 47.0f, 46.0f, i18n("HDR"), 9.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 700, 1, NULL);
  pcRet(36.0f, 70.0f, 46.0f, 16.0f, 8.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.16f));
  pcTexto(36.0f, 73.0f, 46.0f, "Atmos", 9.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 700, 1, NULL);
  pcRet(88.0f, 70.0f, 46.0f, 16.0f, 8.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.16f));
  pcTexto(88.0f, 73.0f, 46.0f, "DV", 9.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 700, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(184.0f, 44.0f, 46.0f, 16.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(184.0f, 47.0f, 46.0f, "4K", 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t1 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcRet(236.0f, 44.0f, 46.0f, 16.0f, 8.0f, PC_C(NV_C_GOLD), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(236.0f, 47.0f, 46.0f, i18n("HDR"), 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t1 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcRet(184.0f, 70.0f, 46.0f, 16.0f, 8.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(184.0f, 73.0f, 46.0f, "Atmos", 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t1 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcRet(236.0f, 70.0f, 46.0f, 16.0f, 8.0f, PC_C(NV_C_DOCK_ASSISTINDO), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(236.0f, 73.0f, 46.0f, "DV", 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t1 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_SOURCE_BADGE_POSITION(void) {
  int t0 = !(pcV(AJ_SOURCE_BADGE_POSITION) > 0.5f);
  int t1 = pcV(AJ_SOURCE_BADGE_POSITION) > 0.5f;
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(32.0f, 34.0f, 108.0f, 70.0f, 9.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.08f));
  pcRet(40.0f, 42.0f, 34.0f, 16.0f, 8.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t0 ? 1.0f : 0.4f));
  pcTexto(40.0f, 45.0f, 34.0f, "4K", 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t0 ? 1.0f : 0.4f), 700, 1, NULL);
  pcRet(78.0f, 42.0f, 40.0f, 16.0f, 8.0f, PC_C(NV_C_GOLD), (t0 ? 1.0f : 0.4f));
  pcTexto(78.0f, 45.0f, 40.0f, i18n("HDR"), 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t0 ? 1.0f : 0.4f), 700, 1, NULL);
  pcRet(40.0f, 70.0f, 80.0f, 6.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcRet(40.0f, 84.0f, 54.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.5f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("No topo"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 ? 0.2f : 0.035f));
  pcRet(180.0f, 34.0f, 108.0f, 70.0f, 9.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.08f));
  pcRet(188.0f, 45.0f, 80.0f, 6.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.4f));
  pcRet(188.0f, 59.0f, 54.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.5f));
  pcRet(188.0f, 79.0f, 34.0f, 16.0f, 8.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 ? 1.0f : 0.4f));
  pcTexto(188.0f, 82.0f, 34.0f, "4K", 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t1 ? 1.0f : 0.4f), 700, 1, NULL);
  pcRet(226.0f, 79.0f, 40.0f, 16.0f, 8.0f, PC_C(NV_C_GOLD), (t1 ? 1.0f : 0.4f));
  pcTexto(226.0f, 82.0f, 40.0f, i18n("HDR"), 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t1 ? 1.0f : 0.4f), 700, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Embaixo"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.5f), (int)(t1 ? 700.0f : 500.0f), 1, NULL);
  if (t1) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_PLR_FORMATO(void) {
  int t0 = (pcV(AJ_PLR_FORMATO) > -0.5f && (pcV(AJ_PLR_FORMATO) < 0.5f));
  int t1 = (pcV(AJ_PLR_FORMATO) > 0.5f && (pcV(AJ_PLR_FORMATO) < 1.5f));
  int t2 = (pcV(AJ_PLR_FORMATO) > 1.5f && (pcV(AJ_PLR_FORMATO) < 2.5f));
  int t3 = (pcV(AJ_PLR_FORMATO) > 2.5f && (pcV(AJ_PLR_FORMATO) < 3.5f));
  pcRet(37.0f, 17.0f, 246.0f, 142.0f, 10.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcArte(40.0f, 20.0f, 240.0f, 136.0f, 8.0f, 0, 1.0f, 0);
  pcRet(40.0f, 112.0f, 240.0f, 44.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.55f);
  pcTexto(54.0f, 118.0f, 150.0f, i18n("Duna: Parte 2"), 13.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  if (t0) {
    pcTexto(54.0f, 136.0f, 150.0f, "4K · Dolby Vision", 10.0f, PC_C(NV_C_GLASS_FG), 0.8f, 600, 0, NULL);
  }
  if (t1) {
    pcRet(54.0f, 136.0f, 104.0f, 15.0f, 7.5f, PC_C(NV_C_GLASS_FG), 0.2f);
    pcTexto(54.0f, 138.0f, 104.0f, "4K · Dolby Vision", 9.0f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 1, NULL);
  }
  if (t2) {
    pcIcone("aj_sparkles", 54.0f, 136.0f, 14.0f, PC_C(NV_C_GLASS_FG), 1.0f);
    pcTexto(72.0f, 137.0f, 120.0f, i18n("Dolby Vision"), 10.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  }
  if (t3) {
    pcRet(54.0f, 135.0f, 30.0f, 16.0f, 8.0f, PC_C(NV_C_GLASS_FG), 1.0f);
    pcTexto(54.0f, 138.0f, 30.0f, "4K", 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f, 700, 1, NULL);
    pcRet(88.0f, 135.0f, 30.0f, 16.0f, 8.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
    pcTexto(88.0f, 138.0f, 30.0f, "DV", 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f, 700, 1, NULL);
  }
  pcTexto(40.0f, 168.0f, 240.0f, pcX(AJ_PLR_FORMATO), 14.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_PLR_FORMATO_POS(void) {
  int t0 = !(pcV(AJ_PLR_FORMATO_POS) > 0.5f);
  int t1 = pcV(AJ_PLR_FORMATO_POS) > 0.5f;
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(34.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t0 ? 1.0f : 0.4f));
  pcArte(36.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t0 ? 1.0f : 0.4f), 0);
  pcRet(36.0f, 72.0f, 100.0f, 28.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), ((t0 ? 1.0f : 0.4f) * 0.6f));
  pcRet(42.0f, 79.0f, 46.0f, 6.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcRet(42.0f, 87.0f, 34.0f, 16.0f, 8.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t0 ? 1.0f : 0.4f));
  pcTexto(42.0f, 90.0f, 34.0f, "4K", 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t0 ? 1.0f : 0.4f), 700, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Embaixo do título"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 ? 0.2f : 0.035f));
  pcRet(182.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t1 ? 1.0f : 0.4f));
  pcArte(184.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t1 ? 1.0f : 0.4f), 0);
  pcRet(184.0f, 72.0f, 100.0f, 28.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), ((t1 ? 1.0f : 0.4f) * 0.6f));
  pcRet(190.0f, 79.0f, 46.0f, 6.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.4f));
  pcRet(246.0f, 45.0f, 34.0f, 16.0f, 8.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 ? 1.0f : 0.4f));
  pcTexto(246.0f, 48.0f, 34.0f, "4K", 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t1 ? 1.0f : 0.4f), 700, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Original"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.5f), (int)(t1 ? 700.0f : 500.0f), 1, NULL);
  if (t1) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_PLR_CODEC(void) {
  int t0 = !(pcV(AJ_PLR_CODEC) != 0.0f);
  float t1 = pcV(AJ_PLR_CODEC);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(34.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t0 ? 1.0f : 0.4f));
  pcArte(36.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t0 ? 1.0f : 0.4f), 0);
  pcRet(36.0f, 72.0f, 100.0f, 28.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), ((t0 ? 1.0f : 0.4f) * 0.6f));
  pcRet(42.0f, 79.0f, 46.0f, 6.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(42.0f, 88.0f, 80.0f, "4K", 8.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 0, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(182.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t1 != 0.0f ? 1.0f : 0.4f));
  pcArte(184.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcRet(184.0f, 72.0f, 100.0f, 28.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.6f));
  pcRet(190.0f, 79.0f, 46.0f, 6.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(190.0f, 88.0f, 90.0f, "4K · TrueHD 7.1", 8.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_ABERTURA_ADDON(void) {
  int t0 = !(pcV(AJ_ABERTURA_ADDON) != 0.0f);
  float t1 = pcV(AJ_ABERTURA_ADDON);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(34.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), ((t0 ? 1.0f : 0.4f) * 0.6f));
  pcArte(36.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, ((t0 ? 1.0f : 0.4f) * 0.6f), 0);
  pcAnel(86.0f, 64.0f, 10.0f, PC_C(NV_C_GLASS_FG), 2.4f, (t0 ? 1.0f : 0.4f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(182.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.6f));
  pcArte(184.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, ((t1 != 0.0f ? 1.0f : 0.4f) * 0.6f), 0);
  pcAnel(234.0f, 64.0f, 10.0f, PC_C(NV_C_GLASS_FG), 2.4f, (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(184.0f, 82.0f, 100.0f, i18n("AIOStreams"), 9.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_SAIDA_PLAYER(void) {
  int t0 = !(pcV(AJ_SAIDA_PLAYER) > 0.5f);
  int t1 = pcV(AJ_SAIDA_PLAYER) > 0.5f;
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(34.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), ((t0 ? 1.0f : 0.4f) * 0.35f));
  pcArte(36.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, ((t0 ? 1.0f : 0.4f) * 0.35f), 0);
  pcRet(40.0f, 80.0f, 20.0f, 14.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.5f));
  pcRet(64.0f, 80.0f, 20.0f, 14.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.5f));
  pcRet(88.0f, 80.0f, 20.0f, 14.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.5f));
  pcRet(112.0f, 80.0f, 20.0f, 14.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.5f));
  pcRet(82.0f, 42.0f, 48.0f, 18.0f, 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t0 ? 1.0f : 0.4f));
  pcArte(86.0f, 45.0f, 18.0f, 12.0f, 3.0f, 0, (t0 ? 1.0f : 0.4f), 0);
  pcRet(108.0f, 49.0f, 16.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Home, na ilha"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 ? 0.2f : 0.035f));
  pcRet(182.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t1 ? 1.0f : 0.4f));
  pcArte(184.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t1 ? 1.0f : 0.4f), 0);
  pcRet(190.0f, 76.0f, 50.0f, 7.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.4f));
  pcRet(190.0f, 87.0f, 30.0f, 9.0f, 4.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.4f));
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Página do título"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.5f), (int)(t1 ? 700.0f : 500.0f), 1, NULL);
  if (t1) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_BRILHO_PLAYER(void) {
  float t0 = ((const float[]){ 1.0f, 0.8f, 0.65f, 0.5f })[pcI(pcV(AJ_BRILHO_PLAYER), 4)];
  pcRet(37.0f, 17.0f, 246.0f, 142.0f, 10.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcArte(40.0f, 20.0f, 240.0f, 136.0f, 8.0f, 0, 1.0f, 0);
  pcRet(40.0f, 112.0f, 240.0f, 44.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.6f);
  pcRet(54.0f, 122.0f, 96.0f, 8.0f, 4.0f, PC_C(NV_C_GLASS_FG), t0);
  pcRet(54.0f, 140.0f, 212.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), (t0 * 0.35f));
  pcRet(54.0f, 140.0f, 90.0f, 4.0f, 2.0f, PC_C(NV_C_ACCENT), t0);
  pcDisco(144.0f, 142.0f, 5.0f, PC_C(NV_C_GLASS_FG), t0);
  pcTexto(40.0f, 168.0f, 240.0f, pcX(AJ_BRILHO_PLAYER), 14.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_COR_PLAYER_VERMELHA(void) {
  int t0 = pcV(AJ_COR_PLAYER_VERMELHA) > 0.5f;
  int t1 = (pcV(AJ_COR_PLAYER_VERMELHA) > -0.5f && (pcV(AJ_COR_PLAYER_VERMELHA) < 0.5f));
  int t2 = (pcV(AJ_COR_PLAYER_VERMELHA) > 0.5f && (pcV(AJ_COR_PLAYER_VERMELHA) < 1.5f));
  int t3 = (pcV(AJ_COR_PLAYER_VERMELHA) > 1.5f && (pcV(AJ_COR_PLAYER_VERMELHA) < 2.5f));
  int t4 = (pcV(AJ_COR_PLAYER_VERMELHA) > 2.5f && (pcV(AJ_COR_PLAYER_VERMELHA) < 3.5f));
  int t5 = (pcV(AJ_COR_PLAYER_VERMELHA) > 3.5f && (pcV(AJ_COR_PLAYER_VERMELHA) < 4.5f));
  int t6 = (pcV(AJ_COR_PLAYER_VERMELHA) > 4.5f && (pcV(AJ_COR_PLAYER_VERMELHA) < 5.5f));
  pcRet(52.0f, 14.0f, 62.0f, 150.0f, 24.0f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcBorda(52.0f, 14.0f, 62.0f, 150.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.2f, 0.2f);
  pcDisco(83.0f, 50.0f, 19.0f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcDisco(83.0f, 50.0f, 7.0f, PC_C(NV_C_GLASS_FG), 0.3f);
  pcRet(62.0f, 88.0f, 17.0f, 10.0f, 5.0f, PC_C(NV_C_PRESSURE_CRIT), 1.0f);
  pcBorda(59.0f, 85.0f, 23.0f, 16.0f, 8.0f, PC_C(NV_C_GLASS_FG), 1.6f, 1.0f);
  pcRet(88.0f, 88.0f, 17.0f, 10.0f, 5.0f, PC_C(NV_C_DOCK_ASSISTINDO), 0.28f);
  pcRet(62.0f, 112.0f, 17.0f, 10.0f, 5.0f, PC_C(NV_C_GOLD), 0.28f);
  pcRet(88.0f, 112.0f, 17.0f, 10.0f, 5.0f, PC_C(NV_C_PROFILE_5), 0.28f);
  pcTraco("M130 84H168", PC_C(NV_C_GLASS_FG), 1.6f, (t0 ? 0.9f : 0.3f));
  pcTraco("M164 80L168 84L164 88", PC_C(NV_C_GLASS_FG), 1.6f, (t0 ? 0.9f : 0.3f));
  pcRet(182.0f, 42.0f, 96.0f, 70.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.09f);
  if (t1) {
    pcIcone("aj_ban", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t2) {
    pcIcone("aj_chart-column", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t3) {
    pcIcone("aj_proportions", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t4) {
    pcIcone("aj_layout-list", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t5) {
    pcIcone("aj_captions", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t6) {
    pcIcone("aj_sliders-horizontal", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  pcTexto(166.0f, 124.0f, 128.0f, pcX(AJ_COR_PLAYER_VERMELHA), 11.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_COR_PLAYER_VERDE(void) {
  int t0 = pcV(AJ_COR_PLAYER_VERDE) > 0.5f;
  int t1 = (pcV(AJ_COR_PLAYER_VERDE) > -0.5f && (pcV(AJ_COR_PLAYER_VERDE) < 0.5f));
  int t2 = (pcV(AJ_COR_PLAYER_VERDE) > 0.5f && (pcV(AJ_COR_PLAYER_VERDE) < 1.5f));
  int t3 = (pcV(AJ_COR_PLAYER_VERDE) > 1.5f && (pcV(AJ_COR_PLAYER_VERDE) < 2.5f));
  int t4 = (pcV(AJ_COR_PLAYER_VERDE) > 2.5f && (pcV(AJ_COR_PLAYER_VERDE) < 3.5f));
  int t5 = (pcV(AJ_COR_PLAYER_VERDE) > 3.5f && (pcV(AJ_COR_PLAYER_VERDE) < 4.5f));
  int t6 = (pcV(AJ_COR_PLAYER_VERDE) > 4.5f && (pcV(AJ_COR_PLAYER_VERDE) < 5.5f));
  pcRet(52.0f, 14.0f, 62.0f, 150.0f, 24.0f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcBorda(52.0f, 14.0f, 62.0f, 150.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.2f, 0.2f);
  pcDisco(83.0f, 50.0f, 19.0f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcDisco(83.0f, 50.0f, 7.0f, PC_C(NV_C_GLASS_FG), 0.3f);
  pcRet(62.0f, 88.0f, 17.0f, 10.0f, 5.0f, PC_C(NV_C_PRESSURE_CRIT), 0.28f);
  pcRet(88.0f, 88.0f, 17.0f, 10.0f, 5.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  pcBorda(85.0f, 85.0f, 23.0f, 16.0f, 8.0f, PC_C(NV_C_GLASS_FG), 1.6f, 1.0f);
  pcRet(62.0f, 112.0f, 17.0f, 10.0f, 5.0f, PC_C(NV_C_GOLD), 0.28f);
  pcRet(88.0f, 112.0f, 17.0f, 10.0f, 5.0f, PC_C(NV_C_PROFILE_5), 0.28f);
  pcTraco("M130 84H168", PC_C(NV_C_GLASS_FG), 1.6f, (t0 ? 0.9f : 0.3f));
  pcTraco("M164 80L168 84L164 88", PC_C(NV_C_GLASS_FG), 1.6f, (t0 ? 0.9f : 0.3f));
  pcRet(182.0f, 42.0f, 96.0f, 70.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.09f);
  if (t1) {
    pcIcone("aj_ban", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t2) {
    pcIcone("aj_chart-column", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t3) {
    pcIcone("aj_proportions", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t4) {
    pcIcone("aj_layout-list", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t5) {
    pcIcone("aj_captions", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t6) {
    pcIcone("aj_sliders-horizontal", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  pcTexto(166.0f, 124.0f, 128.0f, pcX(AJ_COR_PLAYER_VERDE), 11.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_COR_PLAYER_AMARELA(void) {
  int t0 = pcV(AJ_COR_PLAYER_AMARELA) > 0.5f;
  int t1 = (pcV(AJ_COR_PLAYER_AMARELA) > -0.5f && (pcV(AJ_COR_PLAYER_AMARELA) < 0.5f));
  int t2 = (pcV(AJ_COR_PLAYER_AMARELA) > 0.5f && (pcV(AJ_COR_PLAYER_AMARELA) < 1.5f));
  int t3 = (pcV(AJ_COR_PLAYER_AMARELA) > 1.5f && (pcV(AJ_COR_PLAYER_AMARELA) < 2.5f));
  int t4 = (pcV(AJ_COR_PLAYER_AMARELA) > 2.5f && (pcV(AJ_COR_PLAYER_AMARELA) < 3.5f));
  int t5 = (pcV(AJ_COR_PLAYER_AMARELA) > 3.5f && (pcV(AJ_COR_PLAYER_AMARELA) < 4.5f));
  int t6 = (pcV(AJ_COR_PLAYER_AMARELA) > 4.5f && (pcV(AJ_COR_PLAYER_AMARELA) < 5.5f));
  pcRet(52.0f, 14.0f, 62.0f, 150.0f, 24.0f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcBorda(52.0f, 14.0f, 62.0f, 150.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.2f, 0.2f);
  pcDisco(83.0f, 50.0f, 19.0f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcDisco(83.0f, 50.0f, 7.0f, PC_C(NV_C_GLASS_FG), 0.3f);
  pcRet(62.0f, 88.0f, 17.0f, 10.0f, 5.0f, PC_C(NV_C_PRESSURE_CRIT), 0.28f);
  pcRet(88.0f, 88.0f, 17.0f, 10.0f, 5.0f, PC_C(NV_C_DOCK_ASSISTINDO), 0.28f);
  pcRet(62.0f, 112.0f, 17.0f, 10.0f, 5.0f, PC_C(NV_C_GOLD), 1.0f);
  pcBorda(59.0f, 109.0f, 23.0f, 16.0f, 8.0f, PC_C(NV_C_GLASS_FG), 1.6f, 1.0f);
  pcRet(88.0f, 112.0f, 17.0f, 10.0f, 5.0f, PC_C(NV_C_PROFILE_5), 0.28f);
  pcTraco("M130 84H168", PC_C(NV_C_GLASS_FG), 1.6f, (t0 ? 0.9f : 0.3f));
  pcTraco("M164 80L168 84L164 88", PC_C(NV_C_GLASS_FG), 1.6f, (t0 ? 0.9f : 0.3f));
  pcRet(182.0f, 42.0f, 96.0f, 70.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.09f);
  if (t1) {
    pcIcone("aj_ban", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t2) {
    pcIcone("aj_chart-column", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t3) {
    pcIcone("aj_proportions", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t4) {
    pcIcone("aj_layout-list", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t5) {
    pcIcone("aj_captions", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t6) {
    pcIcone("aj_sliders-horizontal", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  pcTexto(166.0f, 124.0f, 128.0f, pcX(AJ_COR_PLAYER_AMARELA), 11.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_COR_PLAYER_AZUL(void) {
  int t0 = pcV(AJ_COR_PLAYER_AZUL) > 0.5f;
  int t1 = (pcV(AJ_COR_PLAYER_AZUL) > -0.5f && (pcV(AJ_COR_PLAYER_AZUL) < 0.5f));
  int t2 = (pcV(AJ_COR_PLAYER_AZUL) > 0.5f && (pcV(AJ_COR_PLAYER_AZUL) < 1.5f));
  int t3 = (pcV(AJ_COR_PLAYER_AZUL) > 1.5f && (pcV(AJ_COR_PLAYER_AZUL) < 2.5f));
  int t4 = (pcV(AJ_COR_PLAYER_AZUL) > 2.5f && (pcV(AJ_COR_PLAYER_AZUL) < 3.5f));
  int t5 = (pcV(AJ_COR_PLAYER_AZUL) > 3.5f && (pcV(AJ_COR_PLAYER_AZUL) < 4.5f));
  int t6 = (pcV(AJ_COR_PLAYER_AZUL) > 4.5f && (pcV(AJ_COR_PLAYER_AZUL) < 5.5f));
  pcRet(52.0f, 14.0f, 62.0f, 150.0f, 24.0f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcBorda(52.0f, 14.0f, 62.0f, 150.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.2f, 0.2f);
  pcDisco(83.0f, 50.0f, 19.0f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcDisco(83.0f, 50.0f, 7.0f, PC_C(NV_C_GLASS_FG), 0.3f);
  pcRet(62.0f, 88.0f, 17.0f, 10.0f, 5.0f, PC_C(NV_C_PRESSURE_CRIT), 0.28f);
  pcRet(88.0f, 88.0f, 17.0f, 10.0f, 5.0f, PC_C(NV_C_DOCK_ASSISTINDO), 0.28f);
  pcRet(62.0f, 112.0f, 17.0f, 10.0f, 5.0f, PC_C(NV_C_GOLD), 0.28f);
  pcRet(88.0f, 112.0f, 17.0f, 10.0f, 5.0f, PC_C(NV_C_PROFILE_5), 1.0f);
  pcBorda(85.0f, 109.0f, 23.0f, 16.0f, 8.0f, PC_C(NV_C_GLASS_FG), 1.6f, 1.0f);
  pcTraco("M130 84H168", PC_C(NV_C_GLASS_FG), 1.6f, (t0 ? 0.9f : 0.3f));
  pcTraco("M164 80L168 84L164 88", PC_C(NV_C_GLASS_FG), 1.6f, (t0 ? 0.9f : 0.3f));
  pcRet(182.0f, 42.0f, 96.0f, 70.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.09f);
  if (t1) {
    pcIcone("aj_ban", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t2) {
    pcIcone("aj_chart-column", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t3) {
    pcIcone("aj_proportions", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t4) {
    pcIcone("aj_layout-list", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t5) {
    pcIcone("aj_captions", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t6) {
    pcIcone("aj_sliders-horizontal", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  pcTexto(166.0f, 124.0f, 128.0f, pcX(AJ_COR_PLAYER_AZUL), 11.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_COR_GUIA_VERMELHA(void) {
  int t0 = pcV(AJ_COR_GUIA_VERMELHA) > 0.5f;
  int t1 = (pcV(AJ_COR_GUIA_VERMELHA) > -0.5f && (pcV(AJ_COR_GUIA_VERMELHA) < 0.5f));
  int t2 = (pcV(AJ_COR_GUIA_VERMELHA) > 0.5f && (pcV(AJ_COR_GUIA_VERMELHA) < 1.5f));
  int t3 = (pcV(AJ_COR_GUIA_VERMELHA) > 1.5f && (pcV(AJ_COR_GUIA_VERMELHA) < 2.5f));
  int t4 = (pcV(AJ_COR_GUIA_VERMELHA) > 2.5f && (pcV(AJ_COR_GUIA_VERMELHA) < 3.5f));
  int t5 = (pcV(AJ_COR_GUIA_VERMELHA) > 3.5f && (pcV(AJ_COR_GUIA_VERMELHA) < 4.5f));
  int t6 = (pcV(AJ_COR_GUIA_VERMELHA) > 4.5f && (pcV(AJ_COR_GUIA_VERMELHA) < 5.5f));
  pcRet(52.0f, 14.0f, 62.0f, 150.0f, 24.0f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcBorda(52.0f, 14.0f, 62.0f, 150.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.2f, 0.2f);
  pcDisco(83.0f, 50.0f, 19.0f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcDisco(83.0f, 50.0f, 7.0f, PC_C(NV_C_GLASS_FG), 0.3f);
  pcRet(62.0f, 88.0f, 17.0f, 10.0f, 5.0f, PC_C(NV_C_PRESSURE_CRIT), 1.0f);
  pcBorda(59.0f, 85.0f, 23.0f, 16.0f, 8.0f, PC_C(NV_C_GLASS_FG), 1.6f, 1.0f);
  pcRet(88.0f, 88.0f, 17.0f, 10.0f, 5.0f, PC_C(NV_C_DOCK_ASSISTINDO), 0.28f);
  pcRet(62.0f, 112.0f, 17.0f, 10.0f, 5.0f, PC_C(NV_C_GOLD), 0.28f);
  pcRet(88.0f, 112.0f, 17.0f, 10.0f, 5.0f, PC_C(NV_C_PROFILE_5), 0.28f);
  pcTraco("M130 84H168", PC_C(NV_C_GLASS_FG), 1.6f, (t0 ? 0.9f : 0.3f));
  pcTraco("M164 80L168 84L164 88", PC_C(NV_C_GLASS_FG), 1.6f, (t0 ? 0.9f : 0.3f));
  pcRet(182.0f, 42.0f, 96.0f, 70.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.09f);
  if (t1) {
    pcIcone("aj_ban", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t2) {
    pcIcone("aj_star", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t3) {
    pcIcone("aj_volleyball", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t4) {
    pcIcone("aj_layout-grid", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t5) {
    pcIcone("aj_refresh-cw", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t6) {
    pcIcone("aj_stethoscope", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  pcTexto(166.0f, 124.0f, 128.0f, pcX(AJ_COR_GUIA_VERMELHA), 11.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_COR_GUIA_VERDE(void) {
  int t0 = pcV(AJ_COR_GUIA_VERDE) > 0.5f;
  int t1 = (pcV(AJ_COR_GUIA_VERDE) > -0.5f && (pcV(AJ_COR_GUIA_VERDE) < 0.5f));
  int t2 = (pcV(AJ_COR_GUIA_VERDE) > 0.5f && (pcV(AJ_COR_GUIA_VERDE) < 1.5f));
  int t3 = (pcV(AJ_COR_GUIA_VERDE) > 1.5f && (pcV(AJ_COR_GUIA_VERDE) < 2.5f));
  int t4 = (pcV(AJ_COR_GUIA_VERDE) > 2.5f && (pcV(AJ_COR_GUIA_VERDE) < 3.5f));
  int t5 = (pcV(AJ_COR_GUIA_VERDE) > 3.5f && (pcV(AJ_COR_GUIA_VERDE) < 4.5f));
  int t6 = (pcV(AJ_COR_GUIA_VERDE) > 4.5f && (pcV(AJ_COR_GUIA_VERDE) < 5.5f));
  pcRet(52.0f, 14.0f, 62.0f, 150.0f, 24.0f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcBorda(52.0f, 14.0f, 62.0f, 150.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.2f, 0.2f);
  pcDisco(83.0f, 50.0f, 19.0f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcDisco(83.0f, 50.0f, 7.0f, PC_C(NV_C_GLASS_FG), 0.3f);
  pcRet(62.0f, 88.0f, 17.0f, 10.0f, 5.0f, PC_C(NV_C_PRESSURE_CRIT), 0.28f);
  pcRet(88.0f, 88.0f, 17.0f, 10.0f, 5.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  pcBorda(85.0f, 85.0f, 23.0f, 16.0f, 8.0f, PC_C(NV_C_GLASS_FG), 1.6f, 1.0f);
  pcRet(62.0f, 112.0f, 17.0f, 10.0f, 5.0f, PC_C(NV_C_GOLD), 0.28f);
  pcRet(88.0f, 112.0f, 17.0f, 10.0f, 5.0f, PC_C(NV_C_PROFILE_5), 0.28f);
  pcTraco("M130 84H168", PC_C(NV_C_GLASS_FG), 1.6f, (t0 ? 0.9f : 0.3f));
  pcTraco("M164 80L168 84L164 88", PC_C(NV_C_GLASS_FG), 1.6f, (t0 ? 0.9f : 0.3f));
  pcRet(182.0f, 42.0f, 96.0f, 70.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.09f);
  if (t1) {
    pcIcone("aj_ban", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t2) {
    pcIcone("aj_star", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t3) {
    pcIcone("aj_volleyball", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t4) {
    pcIcone("aj_layout-grid", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t5) {
    pcIcone("aj_refresh-cw", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t6) {
    pcIcone("aj_stethoscope", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  pcTexto(166.0f, 124.0f, 128.0f, pcX(AJ_COR_GUIA_VERDE), 11.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_COR_GUIA_AMARELA(void) {
  int t0 = pcV(AJ_COR_GUIA_AMARELA) > 0.5f;
  int t1 = (pcV(AJ_COR_GUIA_AMARELA) > -0.5f && (pcV(AJ_COR_GUIA_AMARELA) < 0.5f));
  int t2 = (pcV(AJ_COR_GUIA_AMARELA) > 0.5f && (pcV(AJ_COR_GUIA_AMARELA) < 1.5f));
  int t3 = (pcV(AJ_COR_GUIA_AMARELA) > 1.5f && (pcV(AJ_COR_GUIA_AMARELA) < 2.5f));
  int t4 = (pcV(AJ_COR_GUIA_AMARELA) > 2.5f && (pcV(AJ_COR_GUIA_AMARELA) < 3.5f));
  int t5 = (pcV(AJ_COR_GUIA_AMARELA) > 3.5f && (pcV(AJ_COR_GUIA_AMARELA) < 4.5f));
  int t6 = (pcV(AJ_COR_GUIA_AMARELA) > 4.5f && (pcV(AJ_COR_GUIA_AMARELA) < 5.5f));
  pcRet(52.0f, 14.0f, 62.0f, 150.0f, 24.0f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcBorda(52.0f, 14.0f, 62.0f, 150.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.2f, 0.2f);
  pcDisco(83.0f, 50.0f, 19.0f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcDisco(83.0f, 50.0f, 7.0f, PC_C(NV_C_GLASS_FG), 0.3f);
  pcRet(62.0f, 88.0f, 17.0f, 10.0f, 5.0f, PC_C(NV_C_PRESSURE_CRIT), 0.28f);
  pcRet(88.0f, 88.0f, 17.0f, 10.0f, 5.0f, PC_C(NV_C_DOCK_ASSISTINDO), 0.28f);
  pcRet(62.0f, 112.0f, 17.0f, 10.0f, 5.0f, PC_C(NV_C_GOLD), 1.0f);
  pcBorda(59.0f, 109.0f, 23.0f, 16.0f, 8.0f, PC_C(NV_C_GLASS_FG), 1.6f, 1.0f);
  pcRet(88.0f, 112.0f, 17.0f, 10.0f, 5.0f, PC_C(NV_C_PROFILE_5), 0.28f);
  pcTraco("M130 84H168", PC_C(NV_C_GLASS_FG), 1.6f, (t0 ? 0.9f : 0.3f));
  pcTraco("M164 80L168 84L164 88", PC_C(NV_C_GLASS_FG), 1.6f, (t0 ? 0.9f : 0.3f));
  pcRet(182.0f, 42.0f, 96.0f, 70.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.09f);
  if (t1) {
    pcIcone("aj_ban", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t2) {
    pcIcone("aj_star", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t3) {
    pcIcone("aj_volleyball", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t4) {
    pcIcone("aj_layout-grid", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t5) {
    pcIcone("aj_refresh-cw", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t6) {
    pcIcone("aj_stethoscope", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  pcTexto(166.0f, 124.0f, 128.0f, pcX(AJ_COR_GUIA_AMARELA), 11.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_COR_GUIA_AZUL(void) {
  int t0 = pcV(AJ_COR_GUIA_AZUL) > 0.5f;
  int t1 = (pcV(AJ_COR_GUIA_AZUL) > -0.5f && (pcV(AJ_COR_GUIA_AZUL) < 0.5f));
  int t2 = (pcV(AJ_COR_GUIA_AZUL) > 0.5f && (pcV(AJ_COR_GUIA_AZUL) < 1.5f));
  int t3 = (pcV(AJ_COR_GUIA_AZUL) > 1.5f && (pcV(AJ_COR_GUIA_AZUL) < 2.5f));
  int t4 = (pcV(AJ_COR_GUIA_AZUL) > 2.5f && (pcV(AJ_COR_GUIA_AZUL) < 3.5f));
  int t5 = (pcV(AJ_COR_GUIA_AZUL) > 3.5f && (pcV(AJ_COR_GUIA_AZUL) < 4.5f));
  int t6 = (pcV(AJ_COR_GUIA_AZUL) > 4.5f && (pcV(AJ_COR_GUIA_AZUL) < 5.5f));
  pcRet(52.0f, 14.0f, 62.0f, 150.0f, 24.0f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcBorda(52.0f, 14.0f, 62.0f, 150.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.2f, 0.2f);
  pcDisco(83.0f, 50.0f, 19.0f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcDisco(83.0f, 50.0f, 7.0f, PC_C(NV_C_GLASS_FG), 0.3f);
  pcRet(62.0f, 88.0f, 17.0f, 10.0f, 5.0f, PC_C(NV_C_PRESSURE_CRIT), 0.28f);
  pcRet(88.0f, 88.0f, 17.0f, 10.0f, 5.0f, PC_C(NV_C_DOCK_ASSISTINDO), 0.28f);
  pcRet(62.0f, 112.0f, 17.0f, 10.0f, 5.0f, PC_C(NV_C_GOLD), 0.28f);
  pcRet(88.0f, 112.0f, 17.0f, 10.0f, 5.0f, PC_C(NV_C_PROFILE_5), 1.0f);
  pcBorda(85.0f, 109.0f, 23.0f, 16.0f, 8.0f, PC_C(NV_C_GLASS_FG), 1.6f, 1.0f);
  pcTraco("M130 84H168", PC_C(NV_C_GLASS_FG), 1.6f, (t0 ? 0.9f : 0.3f));
  pcTraco("M164 80L168 84L164 88", PC_C(NV_C_GLASS_FG), 1.6f, (t0 ? 0.9f : 0.3f));
  pcRet(182.0f, 42.0f, 96.0f, 70.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.09f);
  if (t1) {
    pcIcone("aj_ban", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t2) {
    pcIcone("aj_star", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t3) {
    pcIcone("aj_volleyball", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t4) {
    pcIcone("aj_layout-grid", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t5) {
    pcIcone("aj_refresh-cw", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t6) {
    pcIcone("aj_stethoscope", 212.0f, 56.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  pcTexto(166.0f, 124.0f, 128.0f, pcX(AJ_COR_GUIA_AZUL), 11.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_PREVIA_PROVEDOR(void) {
  int t0 = (pcV(AJ_PREVIA_PROVEDOR) > -0.5f && (pcV(AJ_PREVIA_PROVEDOR) < 0.5f));
  int t1 = (pcV(AJ_PREVIA_PROVEDOR) > 0.5f && (pcV(AJ_PREVIA_PROVEDOR) < 1.5f));
  int t2 = (pcV(AJ_PREVIA_PROVEDOR) > 1.5f && (pcV(AJ_PREVIA_PROVEDOR) < 2.5f));
  if (t0) {
    pcIcone("aj_cloud", 138.0f, 22.0f, 44.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t1) {
    pcIcone("aj_server", 138.0f, 22.0f, 44.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t2) {
    pcIcone("aj_tv", 138.0f, 22.0f, 44.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  pcTraco("M160 74V88", PC_C(NV_C_DOCK_ASSISTINDO), 2.2f, 1.0f);
  pcArte(38.0f, 96.0f, 56.0f, 38.0f, 5.0f, 0, 1.0f, 0);
  pcArte(100.0f, 96.0f, 56.0f, 38.0f, 5.0f, 8, 1.0f, 0);
  pcArte(162.0f, 96.0f, 56.0f, 38.0f, 5.0f, 2, 1.0f, 0);
  pcArte(224.0f, 96.0f, 56.0f, 38.0f, 5.0f, 7, 1.0f, 0);
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_PREVIA_PROVEDOR), 14.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_DTS_AC3(void) {
  int t0 = pcIgual(pcR(AJ_DTS_AC3), "Desligado");
  int t1 = pcIgual(pcR(AJ_DTS_AC3), "Original");
  if (t0) {
    pcRet(24.0f, 56.0f, 92.0f, 74.0f, 12.0f, PC_C(NV_C_GLASS_FG), 0.08f);
    pcIcone("aj_audio-lines", 55.0f, 66.0f, 30.0f, PC_C(NV_C_GLASS_FG), 1.0f);
    pcTexto(24.0f, 104.0f, 92.0f, i18n("DTS"), 10.5f, PC_C(NV_C_GLASS_FG), 0.85f, 600, 1, NULL);
    pcRet(204.0f, 56.0f, 92.0f, 74.0f, 12.0f, PC_C(NV_C_GLASS_FG), 0.08f);
    pcIcone("aj_volume-x", 235.0f, 66.0f, 30.0f, PC_C(NV_C_GLASS_FG), 1.0f);
    pcTexto(204.0f, 104.0f, 92.0f, pcX(AJ_DTS_AC3), 10.5f, PC_C(NV_C_GLASS_FG), 0.85f, 600, 1, NULL);
    pcTraco("M122 93H196", PC_C(NV_C_PRESSURE_CRIT), 2.4f, 1.0f);
    pcTraco("M189 87L196 93L189 99", PC_C(NV_C_PRESSURE_CRIT), 2.4f, 1.0f);
  } else {
    if (t1) {
      pcRet(24.0f, 56.0f, 92.0f, 74.0f, 12.0f, PC_C(NV_C_GLASS_FG), 0.08f);
      pcIcone("aj_audio-lines", 55.0f, 66.0f, 30.0f, PC_C(NV_C_GLASS_FG), 1.0f);
      pcTexto(24.0f, 104.0f, 92.0f, i18n("DTS"), 10.5f, PC_C(NV_C_GLASS_FG), 0.85f, 600, 1, NULL);
      pcRet(204.0f, 56.0f, 92.0f, 74.0f, 12.0f, PC_C(NV_C_GLASS_FG), 0.08f);
      pcIcone("aj_speaker", 235.0f, 66.0f, 30.0f, PC_C(NV_C_GLASS_FG), 1.0f);
      pcTexto(204.0f, 104.0f, 92.0f, pcX(AJ_DTS_AC3), 10.5f, PC_C(NV_C_GLASS_FG), 0.85f, 600, 1, NULL);
      pcTraco("M122 93H196", PC_C(NV_C_DOCK_ASSISTINDO), 2.4f, 1.0f);
      pcTraco("M189 87L196 93L189 99", PC_C(NV_C_DOCK_ASSISTINDO), 2.4f, 1.0f);
      pcTexto(116.0f, 70.0f, 88.0f, i18n("direto"), 10.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f, 700, 1, NULL);
    } else {
      pcRet(24.0f, 56.0f, 92.0f, 74.0f, 12.0f, PC_C(NV_C_GLASS_FG), 0.08f);
      pcIcone("aj_audio-lines", 55.0f, 66.0f, 30.0f, PC_C(NV_C_GLASS_FG), 1.0f);
      pcTexto(24.0f, 104.0f, 92.0f, i18n("DTS"), 10.5f, PC_C(NV_C_GLASS_FG), 0.85f, 600, 1, NULL);
      pcRet(204.0f, 56.0f, 92.0f, 74.0f, 12.0f, PC_C(NV_C_GLASS_FG), 0.08f);
      pcIcone("aj_speaker", 235.0f, 66.0f, 30.0f, PC_C(NV_C_GLASS_FG), 1.0f);
      pcTexto(204.0f, 104.0f, 92.0f, pcX(AJ_DTS_AC3), 10.5f, PC_C(NV_C_GLASS_FG), 0.85f, 600, 1, NULL);
      pcTraco("M122 93H196", PC_C(NV_C_AJ_MARCA_XTREAM), 2.4f, 1.0f);
      pcTraco("M189 87L196 93L189 99", PC_C(NV_C_AJ_MARCA_XTREAM), 2.4f, 1.0f);
      pcTexto(116.0f, 70.0f, 88.0f, i18n("converte"), 10.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f, 700, 1, NULL);
    }
  }
}
static void pc_c_EXT_AUDIO_PASSO(void) {
  float t0 = ((const float[]){ 14.0f, 34.0f, 68.0f })[pcI(pcV(AJ_EXT_AUDIO_PASSO), 3)];
  pcRet(70.0f, 54.0f, 3.0f, 4.0f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(76.0f, 46.9027f, 3.0f, 18.1945f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(82.0f, 49.4111f, 3.0f, 13.1779f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(88.0f, 49.8699f, 3.0f, 12.2603f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(94.0f, 46.7406f, 3.0f, 18.5188f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(100.0f, 53.4364f, 3.0f, 5.1273f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(106.0f, 47.105f, 3.0f, 17.7899f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(112.0f, 48.9782f, 3.0f, 14.0435f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(118.0f, 50.352f, 3.0f, 11.296f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(124.0f, 46.6195f, 3.0f, 18.761f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(130.0f, 52.8759f, 3.0f, 6.2482f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(136.0f, 47.3463f, 3.0f, 17.3074f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(142.0f, 48.5738f, 3.0f, 14.8524f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(148.0f, 50.8548f, 3.0f, 10.2904f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(154.0f, 46.5402f, 3.0f, 18.9197f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(160.0f, 52.3218f, 3.0f, 7.3563f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(166.0f, 47.6252f, 3.0f, 16.7495f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(172.0f, 48.2f, 3.0f, 15.5999f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(178.0f, 51.3754f, 3.0f, 9.2493f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(184.0f, 46.503f, 3.0f, 18.994f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(190.0f, 51.7772f, 3.0f, 8.4455f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(196.0f, 47.9402f, 3.0f, 16.1196f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(202.0f, 47.8591f, 3.0f, 16.2818f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(208.0f, 51.9108f, 3.0f, 8.1784f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(214.0f, 46.5082f, 3.0f, 18.9835f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(220.0f, 51.2452f, 3.0f, 9.5096f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(226.0f, 48.2894f, 3.0f, 15.4211f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(232.0f, 47.5529f, 3.0f, 16.8942f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(238.0f, 52.458f, 3.0f, 7.084f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet(244.0f, 46.5559f, 3.0f, 18.8883f, 1.5f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.9f);
  pcRet((70.0f + t0), 102.0f, 3.0f, 4.0f, 1.5f, PC_C(NV_C_ACCENT), 0.9f);
  pcRet(((70.0f + t0) + 6.0f), 94.9027f, 3.0f, 18.1945f, 1.5f, PC_C(NV_C_ACCENT), 0.9f);
  pcRet(((70.0f + t0) + 12.0f), 97.4111f, 3.0f, 13.1779f, 1.5f, PC_C(NV_C_ACCENT), 0.9f);
  pcRet(((70.0f + t0) + 18.0f), 97.8699f, 3.0f, 12.2603f, 1.5f, PC_C(NV_C_ACCENT), 0.9f);
  pcRet(((70.0f + t0) + 24.0f), 94.7406f, 3.0f, 18.5188f, 1.5f, PC_C(NV_C_ACCENT), 0.9f);
  pcRet(((70.0f + t0) + 30.0f), 101.4364f, 3.0f, 5.1273f, 1.5f, PC_C(NV_C_ACCENT), 0.9f);
  pcRet(((70.0f + t0) + 36.0f), 95.105f, 3.0f, 17.7899f, 1.5f, PC_C(NV_C_ACCENT), 0.9f);
  pcRet(((70.0f + t0) + 42.0f), 96.9782f, 3.0f, 14.0435f, 1.5f, PC_C(NV_C_ACCENT), 0.9f);
  pcRet(((70.0f + t0) + 48.0f), 98.352f, 3.0f, 11.296f, 1.5f, PC_C(NV_C_ACCENT), 0.9f);
  pcRet(((70.0f + t0) + 54.0f), 94.6195f, 3.0f, 18.761f, 1.5f, PC_C(NV_C_ACCENT), 0.9f);
  pcRet(((70.0f + t0) + 60.0f), 100.8759f, 3.0f, 6.2482f, 1.5f, PC_C(NV_C_ACCENT), 0.9f);
  pcRet(((70.0f + t0) + 66.0f), 95.3463f, 3.0f, 17.3074f, 1.5f, PC_C(NV_C_ACCENT), 0.9f);
  pcRet(((70.0f + t0) + 72.0f), 96.5738f, 3.0f, 14.8524f, 1.5f, PC_C(NV_C_ACCENT), 0.9f);
  pcRet(((70.0f + t0) + 78.0f), 98.8548f, 3.0f, 10.2904f, 1.5f, PC_C(NV_C_ACCENT), 0.9f);
  pcRet(((70.0f + t0) + 84.0f), 94.5402f, 3.0f, 18.9197f, 1.5f, PC_C(NV_C_ACCENT), 0.9f);
  pcRet(((70.0f + t0) + 90.0f), 100.3218f, 3.0f, 7.3563f, 1.5f, PC_C(NV_C_ACCENT), 0.9f);
  pcRet(((70.0f + t0) + 96.0f), 95.6252f, 3.0f, 16.7495f, 1.5f, PC_C(NV_C_ACCENT), 0.9f);
  pcRet(((70.0f + t0) + 102.0f), 96.2f, 3.0f, 15.5999f, 1.5f, PC_C(NV_C_ACCENT), 0.9f);
  pcRet(((70.0f + t0) + 108.0f), 99.3754f, 3.0f, 9.2493f, 1.5f, PC_C(NV_C_ACCENT), 0.9f);
  pcRet(((70.0f + t0) + 114.0f), 94.503f, 3.0f, 18.994f, 1.5f, PC_C(NV_C_ACCENT), 0.9f);
  pcRet(((70.0f + t0) + 120.0f), 99.7772f, 3.0f, 8.4455f, 1.5f, PC_C(NV_C_ACCENT), 0.9f);
  pcRet(((70.0f + t0) + 126.0f), 95.9402f, 3.0f, 16.1196f, 1.5f, PC_C(NV_C_ACCENT), 0.9f);
  pcRet(((70.0f + t0) + 132.0f), 95.8591f, 3.0f, 16.2818f, 1.5f, PC_C(NV_C_ACCENT), 0.9f);
  pcRet(((70.0f + t0) + 138.0f), 99.9108f, 3.0f, 8.1784f, 1.5f, PC_C(NV_C_ACCENT), 0.9f);
  pcRet(((70.0f + t0) + 144.0f), 94.5082f, 3.0f, 18.9835f, 1.5f, PC_C(NV_C_ACCENT), 0.9f);
  pcRet(((70.0f + t0) + 150.0f), 99.2452f, 3.0f, 9.5096f, 1.5f, PC_C(NV_C_ACCENT), 0.9f);
  pcRet(((70.0f + t0) + 156.0f), 96.2894f, 3.0f, 15.4211f, 1.5f, PC_C(NV_C_ACCENT), 0.9f);
  pcRet(((70.0f + t0) + 162.0f), 95.5529f, 3.0f, 16.8942f, 1.5f, PC_C(NV_C_ACCENT), 0.9f);
  pcRet(((70.0f + t0) + 168.0f), 100.458f, 3.0f, 7.084f, 1.5f, PC_C(NV_C_ACCENT), 0.9f);
  pcRet(((70.0f + t0) + 174.0f), 94.5559f, 3.0f, 18.8883f, 1.5f, PC_C(NV_C_ACCENT), 0.9f);
  pcTraco(pcD("M70 74V88H%gV96", (double)(70.0f + t0)), PC_C(NV_C_GLASS_FG), 1.8f, 0.8f);
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_EXT_AUDIO_PASSO), 19.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_EXT_AUDIO_MODO(void) {
  int t0 = !(pcV(AJ_EXT_AUDIO_MODO) > 0.5f);
  int t1 = pcV(AJ_EXT_AUDIO_MODO) > 0.5f;
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcIcone("aj_film", 42.0f, 46.0f, 34.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcIcone("aj_audio-lines", 96.0f, 46.0f, 34.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(26.0f, 111.0f, 120.0f, i18n("Vídeo e áudio"), 9.5f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Arquivo inteiro"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 ? 0.2f : 0.035f));
  pcIcone("aj_film", 190.0f, 46.0f, 34.0f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.2f));
  pcIcone("aj_audio-lines", 244.0f, 46.0f, 34.0f, PC_C(NV_C_DOCK_ASSISTINDO), (t1 ? 1.0f : 0.4f));
  pcTexto(174.0f, 111.0f, 120.0f, i18n("Baixa menos"), 9.5f, PC_C(NV_C_GLASS_FG), ((t1 ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Só áudio"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.5f), (int)(t1 ? 700.0f : 500.0f), 1, NULL);
  if (t1) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_CASA_AJUDAR(void) {
  int t0 = !(pcV(AJ_CASA_AJUDAR) != 0.0f);
  float t1 = pcV(AJ_CASA_AJUDAR);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcIcone("aj_tv", 36.0f, 50.0f, 34.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcIcone("aj_tv", 102.0f, 50.0f, 34.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.4f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_tv", 184.0f, 50.0f, 34.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTraco("M222 68H246", PC_C(NV_C_DOCK_ASSISTINDO), 2.6f, (t1 != 0.0f ? 1.0f : 0.4f));
  pcIcone("aj_tv", 250.0f, 50.0f, 34.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(174.0f, 111.0f, 120.0f, i18n("Divide os pedaços"), 9.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_IDIOMA(void) {
  pcRet(24.0f, 28.0f, 272.0f, 56.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.09f);
  pcIcone("aj_languages", 40.0f, 43.0f, 26.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(80.0f, 45.0f, 200.0f, pcX(AJ_IDIOMA), 19.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcRet(24.0f, 98.0f, 86.0f, 74.0f, 9.0f, PC_C(NV_C_GLASS_FG), 0.08f);
  pcRet(34.0f, 108.0f, 60.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.9f);
  pcRet(34.0f, 123.0f, 46.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(34.0f, 138.0f, 56.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(34.0f, 153.0f, 38.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(118.0f, 98.0f, 178.0f, 74.0f, 9.0f, PC_C(NV_C_GLASS_FG), 0.05f);
  pcIcone("aj_monitor", 190.0f, 118.0f, 34.0f, PC_C(NV_C_GLASS_FG), 0.6f);
}
static void pc_c_AUD_LINGUA2(void) {
  pcRet(24.0f, 26.0f, 272.0f, 46.0f, 12.0f, PC_C(NV_C_GLASS_FG), 0.05f);
  pcTexto(40.0f, 32.0f, 150.0f, i18n("1ª escolha"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 600, 0, NULL);
  pcTexto(40.0f, 46.0f, 180.0f, pcX(AJ_AUD_LINGUA), 14.0f, PC_C(NV_C_GLASS_FG), 0.55f, 700, 0, NULL);
  pcDisco(276.0f, 49.0f, 7.0f, PC_C(NV_C_PRESSURE_CRIT), 0.9f);
  pcTraco("M273.6 46.6L278.4 51.4M278.4 46.6L273.6 51.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 0.9f);
  pcTraco("M160 76V92", PC_C(NV_C_GLASS_FG), 1.8f, 0.6f);
  pcRet(24.0f, 96.0f, 272.0f, 56.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.12f);
  pcTexto(40.0f, 104.0f, 150.0f, i18n("Se não tiver"), 9.0f, PC_C(NV_C_GLASS_FG), 0.6f, 600, 0, NULL);
  pcTexto(40.0f, 120.0f, 200.0f, pcX(AJ_AUD_LINGUA2), 18.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcDisco(276.0f, 124.0f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  pcTraco("M273 124L275 126.6L279.4 121.4", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
}
static void pc_c_TMDB_IDIOMA(void) {
  pcRet(24.0f, 28.0f, 272.0f, 56.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.09f);
  pcIcone("aj_book-open-text", 40.0f, 43.0f, 26.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(80.0f, 45.0f, 200.0f, pcX(AJ_TMDB_IDIOMA), 19.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcArte(24.0f, 98.0f, 50.0f, 74.0f, 6.0f, 1, 1.0f, 0);
  pcRet(88.0f, 102.0f, 120.0f, 8.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(88.0f, 116.0f, 200.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcRet(88.0f, 130.0f, 190.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcRet(88.0f, 144.0f, 196.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcRet(88.0f, 158.0f, 110.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.4f);
}
static void pc_c_TRAILER_AUDIO(void) {
  pcRet(24.0f, 28.0f, 272.0f, 56.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.09f);
  pcIcone("aj_volume-2", 40.0f, 43.0f, 26.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(80.0f, 45.0f, 200.0f, pcX(AJ_TRAILER_AUDIO), 19.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcArte(24.0f, 98.0f, 272.0f, 72.0f, 9.0f, 2, 1.0f, 0);
  pcDisco(160.0f, 134.0f, 15.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.55f);
  pcArea("M155 126L169 134L155 142Z", PC_C(NV_C_GLASS_FG), 1.0f);
}
static void pc_c_LEG_FORCADA(void) {
  int t0 = !(pcV(AJ_LEG_FORCADA) != 0.0f);
  float t1 = pcV(AJ_LEG_FORCADA);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(34.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t0 ? 1.0f : 0.4f));
  pcArte(36.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t0 ? 1.0f : 0.4f), 0);
  pcTexto(26.0f, 111.0f, 120.0f, i18n("Fala estrangeira sem legenda"), 9.5f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(182.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t1 != 0.0f ? 1.0f : 0.4f));
  pcArte(184.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcRet(202.0f, 84.0f, 64.0f, 7.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(174.0f, 111.0f, 120.0f, i18n("Só o que não é do seu idioma"), 9.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_LEG_EVITAR_SDH(void) {
  int t0 = !(pcV(AJ_LEG_EVITAR_SDH) != 0.0f);
  float t1 = pcV(AJ_LEG_EVITAR_SDH);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(34.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t0 ? 1.0f : 0.4f));
  pcArte(36.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t0 ? 1.0f : 0.4f), 0);
  pcRet(36.0f, 78.0f, 100.0f, 22.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), ((t0 ? 1.0f : 0.4f) * 0.6f));
  pcTexto(36.0f, 80.0f, 100.0f, i18n("[porta range]"), 8.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 1, NULL);
  pcTexto(36.0f, 90.0f, 100.0f, i18n("Quem é?"), 8.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(182.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t1 != 0.0f ? 1.0f : 0.4f));
  pcArte(184.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcRet(184.0f, 86.0f, 100.0f, 14.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.6f));
  pcTexto(184.0f, 89.0f, 100.0f, i18n("Quem é?"), 8.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 600, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_LEG_TEMPORARIA(void) {
  int t0 = !(pcV(AJ_LEG_TEMPORARIA) != 0.0f);
  float t1 = pcV(AJ_LEG_TEMPORARIA);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(34.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t0 ? 1.0f : 0.4f));
  pcArte(36.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t0 ? 1.0f : 0.4f), 0);
  pcIcone("aj_volume-x", 112.0f, 42.0f, 18.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(182.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t1 != 0.0f ? 1.0f : 0.4f));
  pcArte(184.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcIcone("aj_volume-x", 260.0f, 42.0f, 18.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(198.0f, 84.0f, 72.0f, 7.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(174.0f, 111.0f, 120.0f, i18n("Sem som, com legenda"), 9.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_ASS_MOTOR(void) {
  int t0 = !(pcV(AJ_ASS_MOTOR) != 0.0f);
  float t1 = pcV(AJ_ASS_MOTOR);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(34.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t0 ? 1.0f : 0.4f));
  pcArte(36.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t0 ? 1.0f : 0.4f), 0);
  pcRet(50.0f, 84.0f, 72.0f, 7.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(182.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t1 != 0.0f ? 1.0f : 0.4f));
  pcArte(184.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcTexto(188.0f, 44.0f, 50.0f, "We", 12.0f, PC_C(NV_C_GOLD), (t1 != 0.0f ? 1.0f : 0.4f), 700, 0, NULL);
  pcTexto(234.0f, 58.0f, 50.0f, "go", 15.0f, PC_C(NV_C_ACCENT), (t1 != 0.0f ? 1.0f : 0.4f), 700, 0, NULL);
  pcTexto(198.0f, 80.0f, 70.0f, "back.", 13.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f), 700, 0, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_LEG2_FUNDO(void) {
  pcRet(37.0f, 17.0f, 246.0f, 142.0f, 10.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcArte(40.0f, 20.0f, 240.0f, 136.0f, 8.0f, 0, 1.0f, 0);
  pcTexto(40.0f, 130.0f, 240.0f, "We have to go back.", 14.0f, PC_C(NV_C_AC_BRANCO), 0.5f, 700, 1, NULL);
  pcRet(66.0f, 26.0f, 188.0f, 26.0f, 6.0f, PC_C(NV_C_AJ_FOCO_TINTA), ((const float[]){ 0.25f, 0.0f, 0.25f, 0.5f, 0.75f, 1.0f })[pcI(pcV(AJ_LEG2_FUNDO), 6)]);
  pcTexto(40.0f, 31.0f, 240.0f, "We have to go back.", 15.0f, PC_C(NV_C_AC_BRANCO), 1.0f, 700, 1, NULL);
  pcTexto(40.0f, 168.0f, 240.0f, pcX(AJ_LEG2_FUNDO), 14.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_BUSCA_ORIGEM(void) {
  int t0 = !(pcV(AJ_BUSCA_ORIGEM) != 0.0f);
  float t1 = pcV(AJ_BUSCA_ORIGEM);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcArte(32.0f, 34.0f, 44.0f, 30.0f, 4.0f, 0, (t0 ? 1.0f : 0.4f), 0);
  pcRet(84.0f, 40.0f, 48.0f, 6.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcArte(32.0f, 72.0f, 44.0f, 30.0f, 4.0f, 2, (t0 ? 1.0f : 0.4f), 0);
  pcRet(84.0f, 78.0f, 48.0f, 6.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcArte(180.0f, 34.0f, 44.0f, 30.0f, 4.0f, 0, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcRet(232.0f, 40.0f, 48.0f, 6.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(232.0f, 51.0f, 62.0f, i18n("Nuvio"), 8.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcArte(180.0f, 72.0f, 44.0f, 30.0f, 4.0f, 2, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcRet(232.0f, 78.0f, 48.0f, 6.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(232.0f, 89.0f, 62.0f, i18n("Cinemeta"), 8.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_FALHA_ADDON_LIMITE(void) {
  int t0 = 0.0f <= ((pcV(AJ_FALHA_ADDON_LIMITE) * 4.0f) + 0.5f);
  int t1 = 1.0f <= ((pcV(AJ_FALHA_ADDON_LIMITE) * 4.0f) + 0.5f);
  int t2 = 2.0f <= ((pcV(AJ_FALHA_ADDON_LIMITE) * 4.0f) + 0.5f);
  int t3 = 3.0f <= ((pcV(AJ_FALHA_ADDON_LIMITE) * 4.0f) + 0.5f);
  int t4 = 4.0f <= ((pcV(AJ_FALHA_ADDON_LIMITE) * 4.0f) + 0.5f);
  pcRet(30.0f, 66.0f, 44.0f, 40.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.05f));
  pcIcone("aj_link", 42.0f, 76.0f, 20.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.25f));
  pcRet(84.0f, 66.0f, 44.0f, 40.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t1 ? 0.2f : 0.05f));
  pcIcone("aj_link", 96.0f, 76.0f, 20.0f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.25f));
  pcRet(138.0f, 66.0f, 44.0f, 40.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t2 ? 0.2f : 0.05f));
  pcIcone("aj_link", 150.0f, 76.0f, 20.0f, PC_C(NV_C_GLASS_FG), (t2 ? 1.0f : 0.25f));
  pcRet(192.0f, 66.0f, 44.0f, 40.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t3 ? 0.2f : 0.05f));
  pcIcone("aj_link", 204.0f, 76.0f, 20.0f, PC_C(NV_C_GLASS_FG), (t3 ? 1.0f : 0.25f));
  pcRet(246.0f, 66.0f, 44.0f, 40.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t4 ? 0.2f : 0.05f));
  pcIcone("aj_link", 258.0f, 76.0f, 20.0f, PC_C(NV_C_GLASS_FG), (t4 ? 1.0f : 0.25f));
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_FALHA_ADDON_LIMITE), 19.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_EPG_PAIS(void) {
  pcRet(24.0f, 28.0f, 272.0f, 56.0f, 14.0f, PC_C(NV_C_GLASS_FG), 0.09f);
  pcIcone("aj_globe", 40.0f, 43.0f, 26.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(80.0f, 45.0f, 200.0f, pcX(AJ_EPG_PAIS), 19.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  pcRet(24.0f, 98.0f, 54.0f, 20.0f, 5.0f, PC_C(NV_C_GLASS_FG), 0.14f);
  pcRet(84.0f, 98.0f, 90.0f, 20.0f, 5.0f, PC_C(NV_C_GLASS_FG), 0.07f);
  pcRet(180.0f, 98.0f, 116.0f, 20.0f, 5.0f, PC_C(NV_C_GLASS_FG), 0.07f);
  pcRet(24.0f, 124.0f, 54.0f, 20.0f, 5.0f, PC_C(NV_C_GLASS_FG), 0.14f);
  pcRet(84.0f, 124.0f, 60.0f, 20.0f, 5.0f, PC_C(NV_C_GLASS_FG), 0.07f);
  pcRet(150.0f, 124.0f, 146.0f, 20.0f, 5.0f, PC_C(NV_C_GLASS_FG), 0.07f);
  pcRet(24.0f, 150.0f, 54.0f, 20.0f, 5.0f, PC_C(NV_C_GLASS_FG), 0.14f);
  pcRet(84.0f, 150.0f, 120.0f, 20.0f, 5.0f, PC_C(NV_C_GLASS_FG), 0.07f);
  pcRet(210.0f, 150.0f, 86.0f, 20.0f, 5.0f, PC_C(NV_C_GLASS_FG), 0.07f);
}
static void pc_c_EPG_MEMORIA(void) {
  int t0 = pcV(AJ_EPG_MEMORIA) > -0.5f;
  float t1 = (t0 ? (float)(pcV(AJ_EPG_MEMORIA) < 0.5f) : 0.0f);
  int t2 = pcV(AJ_EPG_MEMORIA) > 0.5f;
  float t3 = (t2 ? (float)(pcV(AJ_EPG_MEMORIA) < 1.5f) : 0.0f);
  int t4 = pcV(AJ_EPG_MEMORIA) > 1.5f;
  float t5 = (t4 ? (float)(pcV(AJ_EPG_MEMORIA) < 2.5f) : 0.0f);
  pcRet(16.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_wand-sparkles", 44.0f, 62.0f, 36.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(16.0f, 144.0f, 92.0f, i18n("Automático"), 10.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(114.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 0.2f : 0.035f));
  pcRet(122.0f, 40.0f, 23.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t3 != 0.0f ? 1.0f : 0.4f) * 0.4f));
  pcRet(148.0f, 40.0f, 23.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t3 != 0.0f ? 1.0f : 0.4f) * 0.16f));
  pcRet(174.0f, 40.0f, 23.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t3 != 0.0f ? 1.0f : 0.4f) * 0.16f));
  pcRet(122.0f, 57.0f, 23.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t3 != 0.0f ? 1.0f : 0.4f) * 0.4f));
  pcRet(148.0f, 57.0f, 23.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t3 != 0.0f ? 1.0f : 0.4f) * 0.16f));
  pcRet(174.0f, 57.0f, 23.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t3 != 0.0f ? 1.0f : 0.4f) * 0.16f));
  pcTexto(114.0f, 144.0f, 92.0f, i18n("Pouca memória"), 10.5f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.5f), (int)(t3 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(212.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 0.2f : 0.035f));
  pcRet(220.0f, 40.0f, 23.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.4f));
  pcRet(246.0f, 40.0f, 23.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.16f));
  pcRet(272.0f, 40.0f, 23.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.16f));
  pcRet(220.0f, 57.0f, 23.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.4f));
  pcRet(246.0f, 57.0f, 23.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.16f));
  pcRet(272.0f, 57.0f, 23.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.16f));
  pcRet(220.0f, 74.0f, 23.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.4f));
  pcRet(246.0f, 74.0f, 23.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.16f));
  pcRet(272.0f, 74.0f, 23.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.16f));
  pcRet(220.0f, 91.0f, 23.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.4f));
  pcRet(246.0f, 91.0f, 23.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.16f));
  pcRet(272.0f, 91.0f, 23.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.16f));
  pcRet(220.0f, 108.0f, 23.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.4f));
  pcRet(246.0f, 108.0f, 23.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.16f));
  pcRet(272.0f, 108.0f, 23.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.16f));
  pcTexto(212.0f, 144.0f, 92.0f, i18n("Grade completa"), 10.5f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.5f), (int)(t5 != 0.0f ? 700.0f : 500.0f), 1, NULL);
}
static void pc_c_GUIA_NOMES_LIMPOS(void) {
  int t0 = !(pcV(AJ_GUIA_NOMES_LIMPOS) != 0.0f);
  float t1 = pcV(AJ_GUIA_NOMES_LIMPOS);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(30.0f, 36.0f, 112.0f, 20.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.07f));
  pcDisco(42.0f, 46.0f, 5.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t0 ? 1.0f : 0.4f));
  pcTexto(52.0f, 40.5f, 84.0f, "BR| Um HD", 9.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(30.0f, 62.0f, 112.0f, 20.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.07f));
  pcDisco(42.0f, 72.0f, 5.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t0 ? 1.0f : 0.4f));
  pcTexto(52.0f, 66.5f, 84.0f, "BR| Dois FHD", 9.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 0, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(178.0f, 36.0f, 112.0f, 20.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.07f));
  pcDisco(190.0f, 46.0f, 5.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(200.0f, 40.5f, 84.0f, "Um HD", 9.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(178.0f, 62.0f, 112.0f, 20.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.07f));
  pcDisco(190.0f, 72.0f, 5.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(200.0f, 66.5f, 84.0f, "Dois FHD", 9.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_LIVETV_SUGERIR(void) {
  int t0 = !(pcV(AJ_LIVETV_SUGERIR) != 0.0f);
  float t1 = pcV(AJ_LIVETV_SUGERIR);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(30.0f, 32.0f, 112.0f, 20.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.07f));
  pcDisco(42.0f, 42.0f, 5.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t0 ? 1.0f : 0.4f));
  pcTexto(52.0f, 36.5f, 84.0f, "TV 1 HD", 9.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(30.0f, 57.0f, 112.0f, 20.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.07f));
  pcDisco(42.0f, 67.0f, 5.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t0 ? 1.0f : 0.4f));
  pcTexto(52.0f, 61.5f, 84.0f, "TV 2 FHD", 9.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(30.0f, 82.0f, 112.0f, 20.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.07f));
  pcDisco(42.0f, 92.0f, 5.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t0 ? 1.0f : 0.4f));
  pcTexto(52.0f, 86.5f, 84.0f, "TV 3 4K", 9.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 0, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(178.0f, 30.0f, 54.0f, 16.0f, 8.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(178.0f, 33.0f, 54.0f, i18n("Filmes"), 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t1 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcRet(178.0f, 49.0f, 112.0f, 20.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.07f));
  pcDisco(190.0f, 59.0f, 5.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(200.0f, 53.5f, 84.0f, "Um HD", 9.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(178.0f, 76.0f, 54.0f, 16.0f, 8.0f, PC_C(NV_C_DOCK_ASSISTINDO), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(178.0f, 79.0f, 54.0f, i18n("Esportes"), 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t1 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcRet(178.0f, 95.0f, 112.0f, 20.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.07f));
  pcDisco(190.0f, 105.0f, 5.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(200.0f, 99.5f, 84.0f, "Dois FHD", 9.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_LIVETV_AGRUPAR(void) {
  int t0 = !(pcV(AJ_LIVETV_AGRUPAR) != 0.0f);
  float t1 = pcV(AJ_LIVETV_AGRUPAR);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(30.0f, 32.0f, 112.0f, 20.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.07f));
  pcDisco(42.0f, 42.0f, 5.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t0 ? 1.0f : 0.4f));
  pcTexto(52.0f, 36.5f, 84.0f, "TV 1 HD", 9.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(30.0f, 57.0f, 112.0f, 20.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.07f));
  pcDisco(42.0f, 67.0f, 5.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t0 ? 1.0f : 0.4f));
  pcTexto(52.0f, 61.5f, 84.0f, "TV 1 FHD", 9.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(30.0f, 82.0f, 112.0f, 20.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.07f));
  pcDisco(42.0f, 92.0f, 5.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t0 ? 1.0f : 0.4f));
  pcTexto(52.0f, 86.5f, 84.0f, "TV 1 4K", 9.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 0, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(178.0f, 44.0f, 112.0f, 20.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.2f));
  pcDisco(190.0f, 54.0f, 5.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(200.0f, 48.5f, 84.0f, "TV 1", 9.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(190.0f, 72.0f, 28.0f, 16.0f, 8.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.16f));
  pcTexto(190.0f, 75.0f, 28.0f, "HD", 9.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcRet(222.0f, 72.0f, 30.0f, 16.0f, 8.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.16f));
  pcTexto(222.0f, 75.0f, 30.0f, "FHD", 9.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcRet(256.0f, 72.0f, 28.0f, 16.0f, 8.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(256.0f, 75.0f, 28.0f, "4K", 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t1 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_ESPORTES_SEM_SPOILER(void) {
  int t0 = !(pcV(AJ_ESPORTES_SEM_SPOILER) != 0.0f);
  float t1 = pcV(AJ_ESPORTES_SEM_SPOILER);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcDisco(50.0f, 66.0f, 15.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t0 ? 1.0f : 0.4f));
  pcDisco(122.0f, 66.0f, 15.0f, PC_C(NV_C_AJ_MARCA_M3U), (t0 ? 1.0f : 0.4f));
  pcTexto(62.0f, 57.0f, 48.0f, "2 x 1", 15.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 700, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcDisco(198.0f, 66.0f, 15.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcDisco(270.0f, 66.0f, 15.0f, PC_C(NV_C_AJ_MARCA_M3U), (t1 != 0.0f ? 1.0f : 0.4f));
  pcIcone("aj_eye-off", 223.0f, 55.0f, 22.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_LIVETV_FORMATO(void) {
  int t0 = pcV(AJ_LIVETV_FORMATO) > -0.5f;
  float t1 = (t0 ? (float)(pcV(AJ_LIVETV_FORMATO) < 0.5f) : 0.0f);
  int t2 = pcV(AJ_LIVETV_FORMATO) > 0.5f;
  float t3 = (t2 ? (float)(pcV(AJ_LIVETV_FORMATO) < 1.5f) : 0.0f);
  int t4 = pcV(AJ_LIVETV_FORMATO) > 1.5f;
  float t5 = (t4 ? (float)(pcV(AJ_LIVETV_FORMATO) < 2.5f) : 0.0f);
  pcRet(16.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_wand-sparkles", 44.0f, 58.0f, 36.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(16.0f, 144.0f, 92.0f, i18n("Automático"), 10.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(114.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 0.2f : 0.035f));
  pcRet(124.0f, 70.0f, 15.0f, 18.0f, 4.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t3 != 0.0f ? 1.0f : 0.4f));
  pcRet(143.0f, 70.0f, 15.0f, 18.0f, 4.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t3 != 0.0f ? 1.0f : 0.4f));
  pcRet(162.0f, 70.0f, 15.0f, 18.0f, 4.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t3 != 0.0f ? 1.0f : 0.4f));
  pcRet(181.0f, 70.0f, 15.0f, 18.0f, 4.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t3 != 0.0f ? 1.0f : 0.4f));
  pcTexto(114.0f, 144.0f, 92.0f, "HLS (.m3u8)", 10.5f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.5f), (int)(t3 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(212.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 0.2f : 0.035f));
  pcRet(222.0f, 70.0f, 72.0f, 18.0f, 4.0f, PC_C(NV_C_DOCK_ASSISTINDO), (t5 != 0.0f ? 1.0f : 0.4f));
  pcTexto(212.0f, 144.0f, 92.0f, "TS (.ts)", 10.5f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.5f), (int)(t5 != 0.0f ? 700.0f : 500.0f), 1, NULL);
}
static void pc_c_HERO_GENERO(void) {
  int t0 = !(pcV(AJ_HERO_GENERO) != 0.0f);
  float t1 = pcV(AJ_HERO_GENERO);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcArte(28.0f, 30.0f, 116.0f, 98.0f, 8.0f, 0, ((t0 ? 1.0f : 0.4f) * 0.7f), 0);
  pcRet(28.0f, 82.0f, 116.0f, 46.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), ((t0 ? 1.0f : 0.4f) * 0.55f));
  pcRet(36.0f, 88.0f, 62.0f, 8.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(36.0f, 102.0f, 100.0f, "2024 · 2 h 46", 8.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 0, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcArte(176.0f, 30.0f, 116.0f, 98.0f, 8.0f, 0, ((t1 != 0.0f ? 1.0f : 0.4f) * 0.7f), 0);
  pcRet(176.0f, 82.0f, 116.0f, 46.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.55f));
  pcRet(184.0f, 88.0f, 62.0f, 8.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(184.0f, 102.0f, 104.0f, i18n("Ficção · 2024 · 2 h 46"), 8.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_HERO_ANO(void) {
  int t0 = !(pcV(AJ_HERO_ANO) != 0.0f);
  float t1 = pcV(AJ_HERO_ANO);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcArte(28.0f, 30.0f, 116.0f, 98.0f, 8.0f, 0, ((t0 ? 1.0f : 0.4f) * 0.7f), 0);
  pcRet(28.0f, 82.0f, 116.0f, 46.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), ((t0 ? 1.0f : 0.4f) * 0.55f));
  pcRet(36.0f, 88.0f, 62.0f, 8.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(36.0f, 102.0f, 100.0f, i18n("Ficção · 2 h 46"), 8.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 0, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcArte(176.0f, 30.0f, 116.0f, 98.0f, 8.0f, 0, ((t1 != 0.0f ? 1.0f : 0.4f) * 0.7f), 0);
  pcRet(176.0f, 82.0f, 116.0f, 46.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.55f));
  pcRet(184.0f, 88.0f, 62.0f, 8.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(184.0f, 102.0f, 104.0f, i18n("Ficção · 2024 · 2 h 46"), 8.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_HERO_DURACAO(void) {
  int t0 = !(pcV(AJ_HERO_DURACAO) != 0.0f);
  float t1 = pcV(AJ_HERO_DURACAO);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcArte(28.0f, 30.0f, 116.0f, 98.0f, 8.0f, 0, ((t0 ? 1.0f : 0.4f) * 0.7f), 0);
  pcRet(28.0f, 82.0f, 116.0f, 46.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), ((t0 ? 1.0f : 0.4f) * 0.55f));
  pcRet(36.0f, 88.0f, 62.0f, 8.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(36.0f, 102.0f, 100.0f, i18n("Ficção · 2024"), 8.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 0, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcArte(176.0f, 30.0f, 116.0f, 98.0f, 8.0f, 0, ((t1 != 0.0f ? 1.0f : 0.4f) * 0.7f), 0);
  pcRet(176.0f, 82.0f, 116.0f, 46.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.55f));
  pcRet(184.0f, 88.0f, 62.0f, 8.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(184.0f, 102.0f, 104.0f, i18n("Ficção · 2024 · 2 h 46"), 8.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_HERO_NOTAS(void) {
  int t0 = !(pcV(AJ_HERO_NOTAS) != 0.0f);
  float t1 = pcV(AJ_HERO_NOTAS);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcArte(28.0f, 30.0f, 116.0f, 98.0f, 8.0f, 0, ((t0 ? 1.0f : 0.4f) * 0.7f), 0);
  pcRet(28.0f, 82.0f, 116.0f, 46.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), ((t0 ? 1.0f : 0.4f) * 0.55f));
  pcRet(36.0f, 88.0f, 62.0f, 8.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(36.0f, 102.0f, 100.0f, i18n("Ficção · 2024"), 8.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 600, 0, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcArte(176.0f, 30.0f, 116.0f, 98.0f, 8.0f, 0, ((t1 != 0.0f ? 1.0f : 0.4f) * 0.7f), 0);
  pcRet(176.0f, 82.0f, 116.0f, 46.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.55f));
  pcRet(184.0f, 88.0f, 62.0f, 8.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(184.0f, 102.0f, 60.0f, i18n("Ficção · 2024"), 8.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(250.0f, 99.0f, 36.0f, 16.0f, 8.0f, PC_C(NV_C_GOLD), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(250.0f, 102.0f, 36.0f, "8,5", 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t1 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_ROTULOS(void) {
  int t0 = !(pcV(AJ_ROTULOS) != 0.0f);
  float t1 = pcV(AJ_ROTULOS);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcArte(58.0f, 28.0f, 56.0f, 82.0f, 6.0f, 4, (t0 ? 1.0f : 0.4f), 0);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcArte(206.0f, 28.0f, 56.0f, 82.0f, 6.0f, 4, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcTexto(184.0f, 114.0f, 100.0f, "The Batman", 9.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_NOME_ADDON(void) {
  int t0 = !(pcV(AJ_NOME_ADDON) != 0.0f);
  float t1 = pcV(AJ_NOME_ADDON);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcTexto(32.0f, 38.0f, 110.0f, i18n("Em alta"), 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 700, 0, NULL);
  pcArte(32.0f, 60.0f, 33.0f, 46.0f, 4.0f, 0, (t0 ? 1.0f : 0.4f), 0);
  pcArte(70.0f, 60.0f, 33.0f, 46.0f, 4.0f, 8, (t0 ? 1.0f : 0.4f), 0);
  pcArte(108.0f, 60.0f, 33.0f, 46.0f, 4.0f, 2, (t0 ? 1.0f : 0.4f), 0);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcTexto(180.0f, 38.0f, 60.0f, i18n("Em alta"), 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 700, 0, NULL);
  pcTexto(234.0f, 40.5f, 62.0f, i18n("Cinemeta"), 8.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.6f), 600, 0, NULL);
  pcArte(180.0f, 60.0f, 33.0f, 46.0f, 4.0f, 0, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcArte(218.0f, 60.0f, 33.0f, 46.0f, 4.0f, 8, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcArte(256.0f, 60.0f, 33.0f, 46.0f, 4.0f, 2, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_SUFIXO_TIPO(void) {
  int t0 = !(pcV(AJ_SUFIXO_TIPO) != 0.0f);
  float t1 = pcV(AJ_SUFIXO_TIPO);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcTexto(32.0f, 38.0f, 110.0f, i18n("Em alta"), 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 700, 0, NULL);
  pcArte(32.0f, 60.0f, 33.0f, 46.0f, 4.0f, 0, (t0 ? 1.0f : 0.4f), 0);
  pcArte(70.0f, 60.0f, 33.0f, 46.0f, 4.0f, 8, (t0 ? 1.0f : 0.4f), 0);
  pcArte(108.0f, 60.0f, 33.0f, 46.0f, 4.0f, 2, (t0 ? 1.0f : 0.4f), 0);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcTexto(180.0f, 38.0f, 116.0f, i18n("Em alta · Filmes"), 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 700, 0, NULL);
  pcArte(180.0f, 60.0f, 33.0f, 46.0f, 4.0f, 0, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcArte(218.0f, 60.0f, 33.0f, 46.0f, 4.0f, 8, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcArte(256.0f, 60.0f, 33.0f, 46.0f, 4.0f, 2, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_COLECAO_EXIBICAO(void) {
  int t0 = (pcV(AJ_COLECAO_EXIBICAO) > -0.5f && (pcV(AJ_COLECAO_EXIBICAO) < 0.5f));
  int t1 = (pcV(AJ_COLECAO_EXIBICAO) > 0.5f && (pcV(AJ_COLECAO_EXIBICAO) < 1.5f));
  int t2 = (pcV(AJ_COLECAO_EXIBICAO) > 1.5f && (pcV(AJ_COLECAO_EXIBICAO) < 2.5f));
  int t3 = (pcV(AJ_COLECAO_EXIBICAO) > 2.5f && (pcV(AJ_COLECAO_EXIBICAO) < 3.5f));
  int t4 = (pcV(AJ_COLECAO_EXIBICAO) > 3.5f && (pcV(AJ_COLECAO_EXIBICAO) < 4.5f));
  int t5 = (pcV(AJ_COLECAO_EXIBICAO) > 4.5f && (pcV(AJ_COLECAO_EXIBICAO) < 5.5f));
  int t6 = (pcV(AJ_COLECAO_EXIBICAO) > 5.5f && (pcV(AJ_COLECAO_EXIBICAO) < 6.5f));
  int t7 = (pcV(AJ_COLECAO_EXIBICAO) > 6.5f && (pcV(AJ_COLECAO_EXIBICAO) < 7.5f));
  int t8 = (pcV(AJ_COLECAO_EXIBICAO) > 7.5f && (pcV(AJ_COLECAO_EXIBICAO) < 8.5f));
  pcRet(37.0f, 15.0f, 246.0f, 142.0f, 10.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcRet(40.0f, 18.0f, 240.0f, 136.0f, 8.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f);
  if (t0) {
    pcIcone("aj_wand-sparkles", 138.0f, 64.0f, 44.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t1) {
    pcArte(52.0f, 30.0f, 38.0f, 50.0f, 4.0f, 0, 1.0f, 0);
    pcArte(96.0f, 30.0f, 38.0f, 50.0f, 4.0f, 8, 1.0f, 0);
    pcArte(140.0f, 30.0f, 38.0f, 50.0f, 4.0f, 2, 1.0f, 0);
    pcArte(184.0f, 30.0f, 38.0f, 50.0f, 4.0f, 7, 1.0f, 0);
    pcArte(228.0f, 30.0f, 38.0f, 50.0f, 4.0f, 5, 1.0f, 0);
    pcArte(52.0f, 88.0f, 38.0f, 50.0f, 4.0f, 0, 1.0f, 0);
    pcArte(96.0f, 88.0f, 38.0f, 50.0f, 4.0f, 8, 1.0f, 0);
    pcArte(140.0f, 88.0f, 38.0f, 50.0f, 4.0f, 2, 1.0f, 0);
    pcArte(184.0f, 88.0f, 38.0f, 50.0f, 4.0f, 7, 1.0f, 0);
    pcArte(228.0f, 88.0f, 38.0f, 50.0f, 4.0f, 5, 1.0f, 0);
  }
  if (t2) {
    pcTraco("M56 120H264", PC_C(NV_C_GLASS_FG), 2.0f, 0.5f);
    pcArte(56.0f, 50.0f, 44.0f, 56.0f, 4.0f, 0, 1.0f, 0);
    pcDisco(78.0f, 120.0f, 5.0f, PC_C(NV_C_ACCENT), 1.0f);
    pcArte(110.0f, 50.0f, 44.0f, 56.0f, 4.0f, 8, 1.0f, 0);
    pcDisco(132.0f, 120.0f, 5.0f, PC_C(NV_C_ACCENT), 1.0f);
    pcArte(164.0f, 50.0f, 44.0f, 56.0f, 4.0f, 2, 1.0f, 0);
    pcDisco(186.0f, 120.0f, 5.0f, PC_C(NV_C_ACCENT), 1.0f);
    pcArte(218.0f, 50.0f, 44.0f, 56.0f, 4.0f, 7, 1.0f, 0);
    pcDisco(240.0f, 120.0f, 5.0f, PC_C(NV_C_ACCENT), 1.0f);
  }
  if (t3) {
    pcTexto(50.0f, 86.0f, 40.0f, "1", 44.0f, PC_C(NV_C_GLASS_FG), 0.9f, 800, 0, NULL);
    pcArte(80.0f, 40.0f, 44.0f, 84.0f, 5.0f, 3, 1.0f, 0);
    pcTexto(126.0f, 86.0f, 40.0f, "2", 44.0f, PC_C(NV_C_GLASS_FG), 0.9f, 800, 0, NULL);
    pcArte(156.0f, 40.0f, 44.0f, 84.0f, 5.0f, 4, 1.0f, 0);
    pcTexto(202.0f, 86.0f, 40.0f, "3", 44.0f, PC_C(NV_C_GLASS_FG), 0.9f, 800, 0, NULL);
    pcArte(232.0f, 40.0f, 44.0f, 84.0f, 5.0f, 5, 1.0f, 0);
  }
  if (t4) {
    pcArte(52.0f, 32.0f, 110.0f, 110.0f, 7.0f, 0, 1.0f, 0);
    pcArte(172.0f, 58.0f, 30.0f, 50.0f, 4.0f, 0, 1.0f, 0);
    pcArte(208.0f, 58.0f, 30.0f, 50.0f, 4.0f, 8, 1.0f, 0);
    pcArte(244.0f, 58.0f, 30.0f, 50.0f, 4.0f, 2, 1.0f, 0);
  }
  if (t5) {
    pcTexto(54.0f, 34.0f, 46.0f, "1980", 11.0f, PC_C(NV_C_GLASS_FG), 0.8f, 700, 0, NULL);
    pcArte(104.0f, 28.0f, 34.0f, 30.0f, 4.0f, 0, 1.0f, 0);
    pcArte(144.0f, 28.0f, 34.0f, 30.0f, 4.0f, 8, 1.0f, 0);
    pcArte(184.0f, 28.0f, 34.0f, 30.0f, 4.0f, 2, 1.0f, 0);
    pcArte(224.0f, 28.0f, 34.0f, 30.0f, 4.0f, 7, 1.0f, 0);
    pcTexto(54.0f, 72.0f, 46.0f, "2000", 11.0f, PC_C(NV_C_GLASS_FG), 0.8f, 700, 0, NULL);
    pcArte(104.0f, 66.0f, 34.0f, 30.0f, 4.0f, 0, 1.0f, 0);
    pcArte(144.0f, 66.0f, 34.0f, 30.0f, 4.0f, 8, 1.0f, 0);
    pcArte(184.0f, 66.0f, 34.0f, 30.0f, 4.0f, 2, 1.0f, 0);
    pcArte(224.0f, 66.0f, 34.0f, 30.0f, 4.0f, 7, 1.0f, 0);
    pcTexto(54.0f, 110.0f, 46.0f, "2020", 11.0f, PC_C(NV_C_GLASS_FG), 0.8f, 700, 0, NULL);
    pcArte(104.0f, 104.0f, 34.0f, 30.0f, 4.0f, 0, 1.0f, 0);
    pcArte(144.0f, 104.0f, 34.0f, 30.0f, 4.0f, 8, 1.0f, 0);
    pcArte(184.0f, 104.0f, 34.0f, 30.0f, 4.0f, 2, 1.0f, 0);
    pcArte(224.0f, 104.0f, 34.0f, 30.0f, 4.0f, 7, 1.0f, 0);
  }
  if (t6) {
    pcArte(44.0f, 24.0f, 36.0f, 59.0f, 2.0f, 0, 1.0f, 0);
    pcArte(83.0f, 24.0f, 36.0f, 59.0f, 2.0f, 4, 1.0f, 0);
    pcArte(122.0f, 24.0f, 36.0f, 59.0f, 2.0f, 5, 1.0f, 0);
    pcArte(161.0f, 24.0f, 36.0f, 59.0f, 2.0f, 7, 1.0f, 0);
    pcArte(200.0f, 24.0f, 36.0f, 59.0f, 2.0f, 2, 1.0f, 0);
    pcArte(239.0f, 24.0f, 36.0f, 59.0f, 2.0f, 8, 1.0f, 0);
    pcArte(44.0f, 86.0f, 36.0f, 59.0f, 2.0f, 0, 1.0f, 0);
    pcArte(83.0f, 86.0f, 36.0f, 59.0f, 2.0f, 4, 1.0f, 0);
    pcArte(122.0f, 86.0f, 36.0f, 59.0f, 2.0f, 5, 1.0f, 0);
    pcArte(161.0f, 86.0f, 36.0f, 59.0f, 2.0f, 7, 1.0f, 0);
    pcArte(200.0f, 86.0f, 36.0f, 59.0f, 2.0f, 2, 1.0f, 0);
    pcArte(239.0f, 86.0f, 36.0f, 59.0f, 2.0f, 8, 1.0f, 0);
  }
  if (t7) {
    pcArte(40.0f, 18.0f, 240.0f, 136.0f, 8.0f, 7, 1.0f, 0);
    pcRet(56.0f, 120.0f, 90.0f, 9.0f, 4.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  }
  if (t8) {
    pcArte(56.0f, 50.0f, 44.0f, 70.0f, 4.0f, 8, 0.5f, 0);
    pcArte(220.0f, 50.0f, 44.0f, 70.0f, 4.0f, 2, 0.5f, 0);
    pcArte(92.0f, 42.0f, 54.0f, 86.0f, 5.0f, 7, 0.75f, 0);
    pcArte(174.0f, 42.0f, 54.0f, 86.0f, 5.0f, 5, 0.75f, 0);
    pcArte(126.0f, 32.0f, 68.0f, 106.0f, 6.0f, 0, 1.0f, 0);
  }
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_COLECAO_EXIBICAO), 14.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_CW_PROXIMO(void) {
  int t0 = !(pcV(AJ_CW_PROXIMO) != 0.0f);
  float t1 = pcV(AJ_CW_PROXIMO);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcArte(36.0f, 40.0f, 46.0f, 46.0f, 6.0f, 8, (t0 ? 1.0f : 0.4f), 0);
  pcRet(36.0f, 92.0f, 46.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.2f));
  pcRet(36.0f, 92.0f, 46.0f, 4.0f, 2.0f, PC_C(NV_C_ACCENT), (t0 ? 1.0f : 0.4f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcArte(184.0f, 40.0f, 46.0f, 46.0f, 6.0f, 8, ((t1 != 0.0f ? 1.0f : 0.4f) * 0.4f), 0);
  pcTraco("M234 63H244", PC_C(NV_C_GLASS_FG), 1.6f, (t1 != 0.0f ? 1.0f : 0.4f));
  pcTraco("M240 59L244 63L240 67", PC_C(NV_C_GLASS_FG), 1.6f, (t1 != 0.0f ? 1.0f : 0.4f));
  pcArte(248.0f, 40.0f, 46.0f, 46.0f, 6.0f, 7, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcTexto(174.0f, 111.0f, 120.0f, i18n("Episódio 2"), 9.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_PS_CONTINUAR(void) {
  int t0 = !(pcV(AJ_PS_CONTINUAR) != 0.0f);
  float t1 = pcV(AJ_PS_CONTINUAR);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcDisco(86.0f, 58.0f, 20.0f, PC_C(NV_C_AVATAR_VIOLET), (t0 ? 1.0f : 0.4f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcDisco(234.0f, 58.0f, 20.0f, PC_C(NV_C_AVATAR_VIOLET), (t1 != 0.0f ? 1.0f : 0.4f));
  pcArte(198.0f, 88.0f, 34.0f, 22.0f, 3.0f, 0, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcArte(236.0f, 88.0f, 34.0f, 22.0f, 3.0f, 8, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_FONTE_UI(void) {
  int t0 = (pcV(AJ_FONTE_UI) > -0.5f && (pcV(AJ_FONTE_UI) < 0.5f));
  int t1 = (pcV(AJ_FONTE_UI) > 0.5f && (pcV(AJ_FONTE_UI) < 1.5f));
  int t2 = (pcV(AJ_FONTE_UI) > 1.5f && (pcV(AJ_FONTE_UI) < 2.5f));
  int t3 = (pcV(AJ_FONTE_UI) > 2.5f && (pcV(AJ_FONTE_UI) < 3.5f));
  int t4 = (pcV(AJ_FONTE_UI) > 3.5f && (pcV(AJ_FONTE_UI) < 4.5f));
  int t5 = (pcV(AJ_FONTE_UI) > 4.5f && (pcV(AJ_FONTE_UI) < 5.5f));
  int t6 = (pcV(AJ_FONTE_UI) > 5.5f && (pcV(AJ_FONTE_UI) < 6.5f));
  if (t0) {
    pcTexto(24.0f, 26.0f, 272.0f, "Aa", 62.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
    pcTexto(24.0f, 108.0f, 272.0f, i18n("Em alta"), 20.0f, PC_C(NV_C_GLASS_FG), 0.8f, 500, 1, NULL);
  }
  if (t1) {
    pcTexto(24.0f, 26.0f, 272.0f, "Aa", 62.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, "LG Display");
    pcTexto(24.0f, 108.0f, 272.0f, i18n("Em alta"), 20.0f, PC_C(NV_C_GLASS_FG), 0.8f, 500, 1, "LG Display");
  }
  if (t2) {
    pcTexto(24.0f, 26.0f, 272.0f, "Aa", 62.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, "Droid Sans");
    pcTexto(24.0f, 108.0f, 272.0f, i18n("Em alta"), 20.0f, PC_C(NV_C_GLASS_FG), 0.8f, 500, 1, "Droid Sans");
  }
  if (t3) {
    pcTexto(24.0f, 26.0f, 272.0f, "Aa", 62.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, "Montserrat");
    pcTexto(24.0f, 108.0f, 272.0f, i18n("Em alta"), 20.0f, PC_C(NV_C_GLASS_FG), 0.8f, 500, 1, "Montserrat");
  }
  if (t4) {
    pcTexto(24.0f, 26.0f, 272.0f, "Aa", 62.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, "Roboto");
    pcTexto(24.0f, 108.0f, 272.0f, i18n("Em alta"), 20.0f, PC_C(NV_C_GLASS_FG), 0.8f, 500, 1, "Roboto");
  }
  if (t5) {
    pcTexto(24.0f, 26.0f, 272.0f, "Aa", 62.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, "Atkinson Hyperlegible Next");
    pcTexto(24.0f, 108.0f, 272.0f, i18n("Em alta"), 20.0f, PC_C(NV_C_GLASS_FG), 0.8f, 500, 1, "Atkinson Hyperlegible Next");
  }
  if (t6) {
    pcTexto(24.0f, 26.0f, 272.0f, "Aa", 62.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, "JetBrains Sans");
    pcTexto(24.0f, 108.0f, 272.0f, i18n("Em alta"), 20.0f, PC_C(NV_C_GLASS_FG), 0.8f, 500, 1, "JetBrains Sans");
  }
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_FONTE_UI), 14.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_ESCALA_TEXTO(void) {
  float t0 = (pcInt(pcR(AJ_ESCALA_TEXTO)) / 100.0f);
  pcTexto(24.0f, (84.0f - (30.0f * t0)), 272.0f, i18n("Em alta"), (34.0f * t0), PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcTexto(24.0f, (96.0f + (8.0f * t0)), 272.0f, i18n("Filmes"), (18.0f * t0), PC_C(NV_C_GLASS_FG), 0.7f, 500, 1, NULL);
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_ESCALA_TEXTO), 14.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_ANIM(void) {
  int t0 = pcV(AJ_ANIM) > -0.5f;
  float t1 = (t0 ? (float)(pcV(AJ_ANIM) < 0.5f) : 0.0f);
  int t2 = pcV(AJ_ANIM) > 0.5f;
  float t3 = (t2 ? (float)(pcV(AJ_ANIM) < 1.5f) : 0.0f);
  int t4 = pcV(AJ_ANIM) > 1.5f;
  float t5 = (t4 ? (float)(pcV(AJ_ANIM) < 2.5f) : 0.0f);
  pcRet(16.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(26.0f, 58.0f, 24.0f, 40.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.12f));
  pcRet(38.0f, 58.0f, 24.0f, 40.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.25f));
  pcRet(52.0f, 58.0f, 24.0f, 40.0f, 5.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.45f));
  pcRet(70.0f, 58.0f, 26.0f, 40.0f, 5.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(16.0f, 144.0f, 92.0f, i18n("Completas"), 10.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(114.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 0.2f : 0.035f));
  pcRet(147.0f, 58.0f, 26.0f, 40.0f, 5.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.4f));
  pcTexto(114.0f, 144.0f, 92.0f, i18n("Reduzidas"), 10.5f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.5f), (int)(t3 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(212.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_wand-sparkles", 240.0f, 62.0f, 36.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.4f));
  pcTexto(212.0f, 144.0f, 92.0f, i18n("Automático"), 10.5f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.5f), (int)(t5 != 0.0f ? 700.0f : 500.0f), 1, NULL);
}
static void pc_c_ABERTURA(void) {
  int t0 = pcV(AJ_ABERTURA) > -0.5f;
  float t1 = (t0 ? (float)(pcV(AJ_ABERTURA) < 0.5f) : 0.0f);
  int t2 = pcV(AJ_ABERTURA) > 0.5f;
  float t3 = (t2 ? (float)(pcV(AJ_ABERTURA) < 1.5f) : 0.0f);
  int t4 = pcV(AJ_ABERTURA) > 1.5f;
  float t5 = (t4 ? (float)(pcV(AJ_ABERTURA) < 2.5f) : 0.0f);
  pcRet(16.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(24.0f, 46.0f, 76.0f, 48.0f, 6.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t1 != 0.0f ? 1.0f : 0.4f));
  pcArea("M54 58L74 70L54 82Z", PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcAnel(62.0f, 70.0f, 20.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.5f, ((t1 != 0.0f ? 1.0f : 0.4f) * 0.5f));
  pcTexto(16.0f, 144.0f, 92.0f, i18n("Padrão"), 10.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(114.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 0.2f : 0.035f));
  pcRet(122.0f, 46.0f, 76.0f, 48.0f, 6.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t3 != 0.0f ? 1.0f : 0.4f));
  pcArea("M152 58L172 70L152 82Z", PC_C(NV_C_GLASS_FG), ((t3 != 0.0f ? 1.0f : 0.4f) * 0.45f));
  pcTexto(114.0f, 144.0f, 92.0f, i18n("Só esmaece"), 10.5f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.5f), (int)(t3 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(212.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 0.2f : 0.035f));
  pcRet(220.0f, 46.0f, 76.0f, 48.0f, 6.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t5 != 0.0f ? 1.0f : 0.4f));
  pcRet(225.0f, 72.0f, 20.0f, 16.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.7f));
  pcRet(249.0f, 72.0f, 20.0f, 16.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.7f));
  pcRet(273.0f, 72.0f, 20.0f, 16.0f, 3.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.7f));
  pcTexto(212.0f, 144.0f, 92.0f, i18n("Direto"), 10.5f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.5f), (int)(t5 != 0.0f ? 700.0f : 500.0f), 1, NULL);
}
static void pc_c_DESCANSO_ESTILO(void) {
  int t0 = pcV(AJ_DESCANSO_ESTILO) > -0.5f;
  float t1 = (t0 ? (float)(pcV(AJ_DESCANSO_ESTILO) < 0.5f) : 0.0f);
  int t2 = pcV(AJ_DESCANSO_ESTILO) > 0.5f;
  float t3 = (t2 ? (float)(pcV(AJ_DESCANSO_ESTILO) < 1.5f) : 0.0f);
  int t4 = pcV(AJ_DESCANSO_ESTILO) > 1.5f;
  float t5 = (t4 ? (float)(pcV(AJ_DESCANSO_ESTILO) < 2.5f) : 0.0f);
  pcRet(16.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(24.0f, 46.0f, 76.0f, 48.0f, 6.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t1 != 0.0f ? 1.0f : 0.4f));
  pcArte(24.0f, 46.0f, 76.0f, 48.0f, 6.0f, 2, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcTexto(16.0f, 144.0f, 92.0f, i18n("Vitrine"), 10.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(114.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 0.2f : 0.035f));
  pcRet(122.0f, 46.0f, 76.0f, 48.0f, 6.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t3 != 0.0f ? 1.0f : 0.4f));
  pcTexto(122.0f, 60.0f, 76.0f, "21:20", 18.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcTexto(114.0f, 144.0f, 92.0f, i18n("Relógio"), 10.5f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.5f), (int)(t3 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(212.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 0.2f : 0.035f));
  pcRet(220.0f, 46.0f, 76.0f, 48.0f, 6.0f, PC_C(NV_C_AJ_FOCO_TINTA), (t5 != 0.0f ? 1.0f : 0.4f));
  pcArte(220.0f, 46.0f, 76.0f, 48.0f, 6.0f, 0, ((t5 != 0.0f ? 1.0f : 0.4f) * 0.25f), 0);
  pcTexto(212.0f, 144.0f, 92.0f, i18n("Só escurecer"), 10.5f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.5f), (int)(t5 != 0.0f ? 700.0f : 500.0f), 1, NULL);
}
static void pc_c_DESCANSO_FONTE(void) {
  int t0 = pcV(AJ_DESCANSO_FONTE) > 1.5f;
  int t1 = !(pcV(AJ_DESCANSO_FONTE) > 0.5f);
  int t2 = pcV(AJ_DESCANSO_FONTE) > 0.5f;
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 ? 0.2f : 0.035f));
  pcArte(32.0f, 46.0f, 33.0f, 50.0f, 4.0f, 0, (t1 ? 1.0f : 0.4f), 0);
  pcArte(70.0f, 46.0f, 33.0f, 50.0f, 4.0f, 8, (t1 ? 1.0f : 0.4f), 0);
  pcArte(108.0f, 46.0f, 33.0f, 50.0f, 4.0f, 2, (t1 ? 1.0f : 0.4f), 0);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Catálogo"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 ? 1.0f : 0.5f), (int)(t1 ? 700.0f : 500.0f), 1, NULL);
  if (t1) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t2 ? 0.2f : 0.035f));
  pcArte(180.0f, 46.0f, 33.0f, 50.0f, 4.0f, 7, (t2 ? 1.0f : 0.4f), 0);
  pcArte(218.0f, 46.0f, 33.0f, 50.0f, 4.0f, 5, (t2 ? 1.0f : 0.4f), 0);
  pcArte(256.0f, 46.0f, 33.0f, 50.0f, 4.0f, 4, (t2 ? 1.0f : 0.4f), 0);
  if (t0) {
    pcIcone("aj_sparkles", 184.0f, 50.0f, 14.0f, PC_C(NV_C_GLASS_FG), (t2 ? 1.0f : 0.4f));
  } else {
    pcIcone("aj_bookmark", 184.0f, 50.0f, 14.0f, PC_C(NV_C_GLASS_FG), (t2 ? 1.0f : 0.4f));
  }
  pcRet(218.0f, 99.0f, 33.0f, 4.0f, 2.0f, PC_C(NV_C_ACCENT), (t2 ? 1.0f : 0.4f));
  pcTexto(168.0f, 147.0f, 132.0f, (t0 ? i18n("Sense") : i18n("Minha lista")), 11.5f, PC_C(NV_C_GLASS_FG), (t2 ? 1.0f : 0.5f), (int)(t2 ? 700.0f : 500.0f), 1, NULL);
  if (t2) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_INTERFACE_MODO(void) {
  int t0 = pcV(AJ_INTERFACE_MODO) > -0.5f;
  float t1 = (t0 ? (float)(pcV(AJ_INTERFACE_MODO) < 0.5f) : 0.0f);
  int t2 = pcV(AJ_INTERFACE_MODO) > 0.5f;
  float t3 = (t2 ? (float)(pcV(AJ_INTERFACE_MODO) < 1.5f) : 0.0f);
  int t4 = pcV(AJ_INTERFACE_MODO) > 1.5f;
  float t5 = (t4 ? (float)(pcV(AJ_INTERFACE_MODO) < 2.5f) : 0.0f);
  pcRet(16.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_tv", 42.0f, 56.0f, 40.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(16.0f, 144.0f, 92.0f, i18n("TV"), 10.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(114.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_smartphone", 140.0f, 56.0f, 40.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.4f));
  pcTexto(114.0f, 144.0f, 92.0f, i18n("Mobile"), 10.5f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.5f), (int)(t3 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(212.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_wand-sparkles", 238.0f, 56.0f, 40.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.4f));
  pcTexto(212.0f, 144.0f, 92.0f, i18n("Automático"), 10.5f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.5f), (int)(t5 != 0.0f ? 700.0f : 500.0f), 1, NULL);
}
static void pc_c_DET_DATA_CHEIA(void) {
  int t0 = !(pcV(AJ_DET_DATA_CHEIA) != 0.0f);
  float t1 = pcV(AJ_DET_DATA_CHEIA);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcArte(30.0f, 28.0f, 112.0f, 44.0f, 6.0f, 0, (t0 ? 1.0f : 0.4f), 0);
  pcRet(36.0f, 58.0f, 44.0f, 7.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(32.0f, 86.0f, 110.0f, "2024", 14.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 700, 0, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcArte(178.0f, 28.0f, 112.0f, 44.0f, 6.0f, 0, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcRet(184.0f, 58.0f, 44.0f, 7.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(180.0f, 86.0f, 114.0f, "29/02/2024", 14.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 700, 0, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_DET_ELENCO_VISTO(void) {
  int t0 = !(pcV(AJ_DET_ELENCO_VISTO) != 0.0f);
  float t1 = pcV(AJ_DET_ELENCO_VISTO);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcDisco(86.0f, 60.0f, 20.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t0 ? 1.0f : 0.4f));
  pcIcone("aj_user-round", 74.0f, 48.0f, 24.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcDisco(234.0f, 54.0f, 18.0f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcIcone("aj_user-round", 223.0f, 43.0f, 22.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcArte(192.0f, 84.0f, 26.0f, 18.0f, 3.0f, 0, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcArte(222.0f, 84.0f, 26.0f, 18.0f, 3.0f, 8, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcArte(252.0f, 84.0f, 26.0f, 18.0f, 3.0f, 2, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcTexto(174.0f, 111.0f, 120.0f, i18n("em 3 que você viu"), 9.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_DET_TOPO(void) {
  int t0 = pcV(AJ_DET_TOPO) > -0.5f;
  float t1 = (t0 ? (float)(pcV(AJ_DET_TOPO) < 0.5f) : 0.0f);
  int t2 = pcV(AJ_DET_TOPO) > 0.5f;
  float t3 = (t2 ? (float)(pcV(AJ_DET_TOPO) < 1.5f) : 0.0f);
  int t4 = pcV(AJ_DET_TOPO) > 1.5f;
  float t5 = (t4 ? (float)(pcV(AJ_DET_TOPO) < 2.5f) : 0.0f);
  pcRet(16.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcArte(24.0f, 34.0f, 76.0f, 34.0f, 5.0f, 0, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcRet(24.0f, 76.0f, 76.0f, 12.0f, 4.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.5f));
  pcTexto(16.0f, 144.0f, 92.0f, i18n("Versão pronta"), 10.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(114.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 0.2f : 0.035f));
  pcArte(122.0f, 34.0f, 76.0f, 34.0f, 5.0f, 0, (t3 != 0.0f ? 1.0f : 0.4f), 0);
  pcDisco(130.0f, 84.0f, 6.0f, PC_C(NV_C_AVATAR_VIOLET), (t3 != 0.0f ? 1.0f : 0.4f));
  pcRet(141.0f, 81.0f, 50.0f, 6.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.4f));
  pcTexto(114.0f, 144.0f, 92.0f, i18n("Pessoal"), 10.5f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.5f), (int)(t3 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(212.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 0.2f : 0.035f));
  pcArte(220.0f, 34.0f, 76.0f, 34.0f, 5.0f, 0, (t5 != 0.0f ? 1.0f : 0.4f), 0);
  pcRet(220.0f, 76.0f, 76.0f, 12.0f, 4.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.5f));
  pcDisco(228.0f, 100.0f, 6.0f, PC_C(NV_C_AVATAR_VIOLET), (t5 != 0.0f ? 1.0f : 0.4f));
  pcRet(239.0f, 97.0f, 50.0f, 6.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.4f));
  pcTexto(212.0f, 144.0f, 92.0f, i18n("As duas"), 10.5f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.5f), (int)(t5 != 0.0f ? 700.0f : 500.0f), 1, NULL);
}
static void pc_c_NT_EP(void) {
  int t0 = (pcV(AJ_NT_EP) > -0.5f && (pcV(AJ_NT_EP) < 0.5f));
  int t1 = (pcV(AJ_NT_EP) > 0.5f && (pcV(AJ_NT_EP) < 1.5f));
  int t2 = (pcV(AJ_NT_EP) > 1.5f && (pcV(AJ_NT_EP) < 2.5f));
  int t3 = (pcV(AJ_NT_EP) > 2.5f && (pcV(AJ_NT_EP) < 3.5f));
  pcArte(24.0f, 34.0f, 118.0f, 70.0f, 8.0f, 8, 1.0f, 0);
  pcTexto(156.0f, 40.0f, 140.0f, i18n("Episódio 1"), 14.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
  if (t0) {
    pcRet(156.0f, 66.0f, 50.0f, 16.0f, 8.0f, PC_C(NV_C_GOLD), 1.0f);
    pcTexto(156.0f, 69.0f, 50.0f, "8,5", 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f, 700, 1, NULL);
  }
  if (t1) {
    pcRet(156.0f, 66.0f, 58.0f, 16.0f, 8.0f, PC_C(NV_C_GOLD), 1.0f);
    pcTexto(156.0f, 69.0f, 58.0f, "IMDb 8,5", 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f, 700, 1, NULL);
  }
  if (t2) {
    pcRet(156.0f, 66.0f, 58.0f, 16.0f, 8.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
    pcTexto(156.0f, 69.0f, 58.0f, "TMDB 8,2", 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f, 700, 1, NULL);
  }
  if (t3) {
    pcRet(156.0f, 66.0f, 58.0f, 16.0f, 8.0f, PC_C(NV_C_GOLD), 1.0f);
    pcTexto(156.0f, 69.0f, 58.0f, "IMDb 8,5", 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f, 700, 1, NULL);
    pcRet(220.0f, 66.0f, 58.0f, 16.0f, 8.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
    pcTexto(220.0f, 69.0f, 58.0f, "TMDB 8,2", 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f, 700, 1, NULL);
  }
  pcRet(156.0f, 92.0f, 120.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_NT_EP), 14.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_TMDB_FICHA(void) {
  int t0 = !(pcV(AJ_TMDB_FICHA) != 0.0f);
  float t1 = pcV(AJ_TMDB_FICHA);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcArte(30.0f, 28.0f, 112.0f, 44.0f, 6.0f, 0, (t0 ? 1.0f : 0.4f), 0);
  pcRet(36.0f, 58.0f, 44.0f, 7.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcArte(178.0f, 28.0f, 112.0f, 44.0f, 6.0f, 0, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcRet(184.0f, 58.0f, 44.0f, 7.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(180.0f, 82.0f, 28.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.4f));
  pcRet(214.0f, 82.0f, 60.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(180.0f, 94.0f, 28.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.4f));
  pcRet(214.0f, 94.0f, 44.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(180.0f, 106.0f, 28.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.4f));
  pcRet(214.0f, 106.0f, 52.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_TMDB_DATAS(void) {
  int t0 = !(pcV(AJ_TMDB_DATAS) != 0.0f);
  float t1 = pcV(AJ_TMDB_DATAS);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcArte(30.0f, 28.0f, 112.0f, 44.0f, 6.0f, 0, (t0 ? 1.0f : 0.4f), 0);
  pcRet(36.0f, 58.0f, 44.0f, 7.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcArte(178.0f, 28.0f, 112.0f, 44.0f, 6.0f, 0, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcRet(184.0f, 58.0f, 44.0f, 7.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcIcone("aj_calendar-days", 182.0f, 84.0f, 20.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(208.0f, 88.0f, 84.0f, "29/02/2024", 11.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 700, 0, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_TMDB_PROD(void) {
  int t0 = !(pcV(AJ_TMDB_PROD) != 0.0f);
  float t1 = pcV(AJ_TMDB_PROD);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcArte(30.0f, 28.0f, 112.0f, 44.0f, 6.0f, 0, (t0 ? 1.0f : 0.4f), 0);
  pcRet(36.0f, 58.0f, 44.0f, 7.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcArte(178.0f, 28.0f, 112.0f, 44.0f, 6.0f, 0, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcRet(184.0f, 58.0f, 44.0f, 7.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(180.0f, 84.0f, 50.0f, 22.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.14f));
  pcTexto(180.0f, 90.0f, 50.0f, "Legendary", 8.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcRet(238.0f, 84.0f, 52.0f, 22.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.14f));
  pcTexto(238.0f, 90.0f, 52.0f, "Warner Bros.", 7.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 700, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_TMDB_REDES(void) {
  int t0 = !(pcV(AJ_TMDB_REDES) != 0.0f);
  float t1 = pcV(AJ_TMDB_REDES);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcArte(30.0f, 28.0f, 112.0f, 44.0f, 6.0f, 0, (t0 ? 1.0f : 0.4f), 0);
  pcRet(36.0f, 58.0f, 44.0f, 7.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcArte(178.0f, 28.0f, 112.0f, 44.0f, 6.0f, 0, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcRet(184.0f, 58.0f, 44.0f, 7.0f, 3.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcIcone("aj_tv", 182.0f, 84.0f, 20.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(208.0f, 88.0f, 84.0f, "HBO", 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 700, 0, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_DET_SO_CINEMETA(void) {
  int t0 = !(pcV(AJ_DET_SO_CINEMETA) != 0.0f);
  float t1 = pcV(AJ_DET_SO_CINEMETA);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcIcone("aj_puzzle", 44.0f, 50.0f, 34.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcIcone("aj_book-open", 94.0f, 50.0f, 34.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.4f));
  pcTexto(26.0f, 111.0f, 120.0f, i18n("Do add-on"), 9.5f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_puzzle", 192.0f, 50.0f, 34.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.25f));
  pcIcone("aj_book-open", 242.0f, 50.0f, 34.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(174.0f, 111.0f, 120.0f, i18n("Do Nuvio"), 9.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_MENU_CARTAZ(void) {
  int t0 = !(pcV(AJ_MENU_CARTAZ) != 0.0f);
  float t1 = pcV(AJ_MENU_CARTAZ);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcArte(32.0f, 32.0f, 50.0f, 74.0f, 6.0f, 4, (t0 ? 1.0f : 0.4f), 0);
  pcRet(90.0f, 42.0f, 52.0f, 13.0f, 4.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.2f));
  pcRet(90.0f, 60.0f, 52.0f, 13.0f, 4.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.2f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcArte(180.0f, 32.0f, 50.0f, 74.0f, 6.0f, 4, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcRet(238.0f, 34.0f, 52.0f, 13.0f, 4.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.2f));
  pcDisco(246.0f, 40.5f, 2.5f, PC_C(NV_C_ACCENT), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(238.0f, 52.0f, 52.0f, 13.0f, 4.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.2f));
  pcDisco(246.0f, 58.5f, 2.5f, PC_C(NV_C_AJ_MARCA_XTREAM), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(238.0f, 70.0f, 52.0f, 13.0f, 4.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.2f));
  pcDisco(246.0f, 76.5f, 2.5f, PC_C(NV_C_DOCK_ASSISTINDO), (t1 != 0.0f ? 1.0f : 0.4f));
  pcRet(238.0f, 88.0f, 52.0f, 13.0f, 4.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.2f));
  pcDisco(246.0f, 94.5f, 2.5f, PC_C(NV_C_GOLD), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_CARTAO_ACAB(void) {
  int t0 = pcV(AJ_CARTAO_ACAB) > -0.5f;
  float t1 = (t0 ? (float)(pcV(AJ_CARTAO_ACAB) < 0.5f) : 0.0f);
  int t2 = pcV(AJ_CARTAO_ACAB) > 0.5f;
  float t3 = (t2 ? (float)(pcV(AJ_CARTAO_ACAB) < 1.5f) : 0.0f);
  int t4 = pcV(AJ_CARTAO_ACAB) > 1.5f;
  float t5 = (t4 ? (float)(pcV(AJ_CARTAO_ACAB) < 2.5f) : 0.0f);
  pcRet(16.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(40.0f, 42.0f, 48.0f, 72.0f, 8.0f, PC_C(NV_C_AJ_FOCO_TINTA), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.6f));
  pcArte(38.0f, 34.0f, 48.0f, 72.0f, 6.0f, 4, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcTexto(16.0f, 144.0f, 92.0f, i18n("Padrão"), 10.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(114.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 0.2f : 0.035f));
  pcArte(136.0f, 34.0f, 48.0f, 72.0f, 6.0f, 4, (t3 != 0.0f ? 1.0f : 0.4f), 0);
  pcRet(136.0f, 82.0f, 48.0f, 24.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t3 != 0.0f ? 1.0f : 0.4f) * 0.26f));
  pcBorda(136.0f, 34.0f, 48.0f, 72.0f, 6.0f, PC_C(NV_C_GLASS_FG), 1.6f, (t3 != 0.0f ? 1.0f : 0.4f));
  pcTexto(114.0f, 144.0f, 92.0f, i18n("Cristal"), 10.5f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.5f), (int)(t3 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(212.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 0.2f : 0.035f));
  pcRet(228.0f, 104.0f, 60.0f, 20.0f, 10.0f, PC_C(NV_C_ACCENT), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.22f));
  pcRet(236.0f, 108.0f, 44.0f, 10.0f, 5.0f, PC_C(NV_C_ACCENT), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.4f));
  pcArte(234.0f, 34.0f, 48.0f, 72.0f, 6.0f, 4, (t5 != 0.0f ? 1.0f : 0.4f), 0);
  pcRet(234.0f, 82.0f, 48.0f, 24.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t5 != 0.0f ? 1.0f : 0.4f) * 0.26f));
  pcBorda(234.0f, 34.0f, 48.0f, 72.0f, 6.0f, PC_C(NV_C_GLASS_FG), 1.6f, (t5 != 0.0f ? 1.0f : 0.4f));
  pcTexto(212.0f, 144.0f, 92.0f, i18n("Projeção"), 10.5f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.5f), (int)(t5 != 0.0f ? 700.0f : 500.0f), 1, NULL);
}
static void pc_c_MURAL_TITULOS(void) {
  int t0 = !(pcV(AJ_MURAL_TITULOS) != 0.0f);
  float t1 = pcV(AJ_MURAL_TITULOS);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcArte(32.0f, 30.0f, 52.0f, 38.0f, 3.0f, 0, (t0 ? 1.0f : 0.4f), 0);
  pcArte(88.0f, 30.0f, 52.0f, 38.0f, 3.0f, 8, (t0 ? 1.0f : 0.4f), 0);
  pcArte(32.0f, 72.0f, 52.0f, 38.0f, 3.0f, 2, (t0 ? 1.0f : 0.4f), 0);
  pcArte(88.0f, 72.0f, 52.0f, 38.0f, 3.0f, 7, (t0 ? 1.0f : 0.4f), 0);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcArte(180.0f, 30.0f, 52.0f, 38.0f, 3.0f, 0, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcRet(184.0f, 59.0f, 30.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcArte(236.0f, 30.0f, 52.0f, 38.0f, 3.0f, 8, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcRet(240.0f, 59.0f, 30.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcArte(180.0f, 72.0f, 52.0f, 38.0f, 3.0f, 2, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcRet(184.0f, 101.0f, 30.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcArte(236.0f, 72.0f, 52.0f, 38.0f, 3.0f, 7, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcRet(240.0f, 101.0f, 30.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_ADDON_POSTER(void) {
  int t0 = !(pcV(AJ_ADDON_POSTER) != 0.0f);
  float t1 = pcV(AJ_ADDON_POSTER);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcArte(58.0f, 28.0f, 56.0f, 82.0f, 6.0f, 4, (t0 ? 1.0f : 0.4f), 0);
  pcTexto(26.0f, 111.0f, 120.0f, i18n("Do Nuvio"), 9.5f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcArte(206.0f, 28.0f, 56.0f, 82.0f, 6.0f, 3, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcTexto(174.0f, 111.0f, 120.0f, i18n("Do add-on"), 9.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_ADDON_FUNDO(void) {
  int t0 = !(pcV(AJ_ADDON_FUNDO) != 0.0f);
  float t1 = pcV(AJ_ADDON_FUNDO);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(34.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t0 ? 1.0f : 0.4f));
  pcArte(36.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, (t0 ? 1.0f : 0.4f), 0);
  pcTexto(26.0f, 111.0f, 120.0f, i18n("Do Nuvio"), 9.5f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(182.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), (t1 != 0.0f ? 1.0f : 0.4f));
  pcArte(184.0f, 40.0f, 100.0f, 60.0f, 5.0f, 8, (t1 != 0.0f ? 1.0f : 0.4f), 0);
  pcTexto(174.0f, 111.0f, 120.0f, i18n("Do add-on"), 9.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_ADDON_LOGO(void) {
  int t0 = !(pcV(AJ_ADDON_LOGO) != 0.0f);
  float t1 = pcV(AJ_ADDON_LOGO);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcRet(34.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), ((t0 ? 1.0f : 0.4f) * 0.35f));
  pcArte(36.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, ((t0 ? 1.0f : 0.4f) * 0.35f), 0);
  pcArte(50.0f, 56.0f, 72.0f, 30.0f, 0.0f, 12, (t0 ? 1.0f : 0.4f), 1);
  pcTexto(26.0f, 111.0f, 120.0f, i18n("Do Nuvio"), 9.5f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(182.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.35f));
  pcArte(184.0f, 40.0f, 100.0f, 60.0f, 5.0f, 0, ((t1 != 0.0f ? 1.0f : 0.4f) * 0.35f), 0);
  pcArte(198.0f, 56.0f, 72.0f, 30.0f, 0.0f, 11, (t1 != 0.0f ? 1.0f : 0.4f), 1);
  pcTexto(174.0f, 111.0f, 120.0f, i18n("Do add-on"), 9.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_TRAILER_QUAL(void) {
  float t0 = ((const float[]){ 4.0f, 3.0f, 2.0f, 1.0f })[pcI(pcV(AJ_TRAILER_QUAL), 4)];
  pcArte(60.0f, 22.0f, 200.0f, 112.0f, 8.0f, 2, ((const float[]){ 1.0f, 0.85f, 0.65f, 0.45f })[pcI(pcV(AJ_TRAILER_QUAL), 4)], 0);
  pcDisco(160.0f, 78.0f, 18.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.55f);
  pcArea("M154 68L170 78L154 88Z", PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(222.0f, 122.0f, 5.0f, 6.0f, 1.5f, PC_C(NV_C_GLASS_FG), (0.0f < t0 ? 1.0f : 0.25f));
  pcRet(230.0f, 117.0f, 5.0f, 11.0f, 1.5f, PC_C(NV_C_GLASS_FG), (1.0f < t0 ? 1.0f : 0.25f));
  pcRet(238.0f, 112.0f, 5.0f, 16.0f, 1.5f, PC_C(NV_C_GLASS_FG), (2.0f < t0 ? 1.0f : 0.25f));
  pcRet(246.0f, 107.0f, 5.0f, 21.0f, 1.5f, PC_C(NV_C_GLASS_FG), (3.0f < t0 ? 1.0f : 0.25f));
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_TRAILER_QUAL), 14.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_TRAILER_FONTE(void) {
  float t0 = pcOuN((float)(pcIgual(pcR(AJ_TRAILER_FONTE), "Automático")), (float)(pcIgual(pcR(AJ_TRAILER_FONTE), "Apple TV")));
  float t1 = pcOuN((float)(pcIgual(pcR(AJ_TRAILER_FONTE), "Automático")), (float)(pcIgual(pcR(AJ_TRAILER_FONTE), "IMDb")));
  float t2 = pcOuN((float)(pcIgual(pcR(AJ_TRAILER_FONTE), "Automático")), (float)(pcIgual(pcR(AJ_TRAILER_FONTE), "YouTube")));
  pcRet(40.0f, 28.0f, 240.0f, 33.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t0 != 0.0f ? 0.13f : 0.04f));
  pcIcone("aj_play", 54.0f, 35.0f, 18.0f, PC_C(NV_C_GLASS_FG), (t0 != 0.0f ? 1.0f : 0.3f));
  pcTexto(84.0f, 37.5f, 130.0f, i18n("Apple TV"), 12.5f, PC_C(NV_C_GLASS_FG), (t0 != 0.0f ? 1.0f : 0.35f), 600, 0, NULL);
  if (t0 != 0.0f) {
    pcDisco(262.0f, 44.5f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
    pcTraco("M259 44.5L261 47.1L265.4 41.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  }
  pcRet(40.0f, 68.0f, 240.0f, 33.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.13f : 0.04f));
  pcIcone("aj_play", 54.0f, 75.0f, 18.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.3f));
  pcTexto(84.0f, 77.5f, 130.0f, i18n("IMDb"), 12.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.35f), 600, 0, NULL);
  if (t1 != 0.0f) {
    pcDisco(262.0f, 84.5f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
    pcTraco("M259 84.5L261 87.1L265.4 81.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  }
  pcRet(40.0f, 108.0f, 240.0f, 33.0f, 8.0f, PC_C(NV_C_GLASS_FG), (t2 != 0.0f ? 0.13f : 0.04f));
  pcIcone("aj_play", 54.0f, 115.0f, 18.0f, PC_C(NV_C_GLASS_FG), (t2 != 0.0f ? 1.0f : 0.3f));
  pcTexto(84.0f, 117.5f, 130.0f, "YouTube", 12.5f, PC_C(NV_C_GLASS_FG), (t2 != 0.0f ? 1.0f : 0.35f), 600, 0, NULL);
  if (t2 != 0.0f) {
    pcDisco(262.0f, 124.5f, 7.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
    pcTraco("M259 124.5L261 127.1L265.4 121.9", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  }
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_TRAILER_FONTE), 14.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_CONQ_DICAS(void) {
  int t0 = !(pcV(AJ_CONQ_DICAS) != 0.0f);
  float t1 = pcV(AJ_CONQ_DICAS);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcIcone("aj_trophy", 66.0f, 42.0f, 40.0f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.3f));
  pcTexto(36.0f, 92.0f, 100.0f, "???", 13.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f), 700, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_trophy", 214.0f, 42.0f, 40.0f, PC_C(NV_C_GOLD), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.5f));
  pcTexto(178.0f, 92.0f, 112.0f, i18n("Assista de madrugada"), 8.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 600, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_CALIBRAR(void) {
  pcRet(34.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcArte(36.0f, 40.0f, 100.0f, 60.0f, 5.0f, 2, 1.0f, 0);
  pcRet(182.0f, 38.0f, 104.0f, 64.0f, 7.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcArte(184.0f, 40.0f, 100.0f, 60.0f, 5.0f, 2, 1.0f, 0);
  pcRet(36.0f, 40.0f, 100.0f, 60.0f, 5.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.55f);
  pcRet(184.0f, 40.0f, 100.0f, 60.0f, 5.0f, PC_C(NV_C_ACCENT), 0.2f);
  pcRet(44.0f, 54.0f, 44.0f, 7.0f, 3.5f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcRet(44.0f, 68.0f, 62.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.3f);
  pcRet(192.0f, 54.0f, 44.0f, 7.0f, 3.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(192.0f, 68.0f, 62.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.7f);
  pcTraco("M147 70H171", PC_C(NV_C_GLASS_FG), 1.6f, 1.0f);
  pcTraco("M167 66L171 70L167 74", PC_C(NV_C_GLASS_FG), 1.6f, 1.0f);
  pcIcone("aj_sun", 66.0f, 124.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcIcone("aj_type", 230.0f, 124.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void pc_c_LUZ_FUNDO(void) {
  float t0 = ((const float[]){ 0.1f, 0.3f, 0.55f, 1.0f })[pcI(pcV(AJ_LUZ_FUNDO), 4)];
  pcRet(37.0f, 15.0f, 246.0f, 142.0f, 10.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcRet(40.0f, 18.0f, 240.0f, 136.0f, 8.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f);
  pcDisco(218.0f, 70.0f, 34.0f, PC_C(NV_C_ACCENT), (0.34f * t0));
  pcDisco(212.0f, 76.0f, 54.0f, PC_C(NV_C_ACCENT), (0.26f * t0));
  pcRet(40.0f, 18.0f, 240.0f, 136.0f, 8.0f, PC_C(NV_C_ACCENT), (0.32f * t0));
  pcRet(56.0f, 40.0f, 90.0f, 11.0f, 4.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(56.0f, 58.0f, 60.0f, 6.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.6f);
  pcArte(56.0f, 98.0f, 46.0f, 40.0f, 4.0f, 0, 1.0f, 0);
  pcArte(108.0f, 98.0f, 46.0f, 40.0f, 4.0f, 8, 1.0f, 0);
  pcArte(160.0f, 98.0f, 46.0f, 40.0f, 4.0f, 2, 1.0f, 0);
  pcArte(212.0f, 98.0f, 46.0f, 40.0f, 4.0f, 7, 1.0f, 0);
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_LUZ_FUNDO), 14.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_TEXTO_BRILHO(void) {
  float t0 = ((const float[]){ 0.45f, 0.65f, 0.82f, 1.0f })[pcI(pcV(AJ_TEXTO_BRILHO), 4)];
  pcRet(37.0f, 15.0f, 246.0f, 142.0f, 10.0f, PC_C(NV_C_SOLID_ROW_FOCUS), 1.0f);
  pcRet(40.0f, 18.0f, 240.0f, 136.0f, 8.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f);
  pcTexto(56.0f, 40.0f, 210.0f, i18n("Em alta"), 24.0f, PC_C(NV_C_GLASS_FG), t0, 700, 0, NULL);
  pcTexto(56.0f, 72.0f, 210.0f, i18n("Filmes"), 14.0f, PC_C(NV_C_GLASS_FG), (t0 * 0.8f), 500, 0, NULL);
  pcArte(56.0f, 96.0f, 62.0f, 34.0f, 4.0f, 0, 1.0f, 0);
  pcRet(56.0f, 136.0f, 44.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), t0);
  pcArte(126.0f, 96.0f, 62.0f, 34.0f, 4.0f, 8, 1.0f, 0);
  pcRet(126.0f, 136.0f, 52.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), t0);
  pcArte(196.0f, 96.0f, 62.0f, 34.0f, 4.0f, 2, 1.0f, 0);
  pcRet(196.0f, 136.0f, 36.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), t0);
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_TEXTO_BRILHO), 14.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_RESOLUCAO(void) {
  float t0 = pcOuN((float)(pcV(AJ_RESOLUCAO) == 2.0f), (float)((pcV(AJ_RESOLUCAO) < 0.5f && 0)));
  float t1 = pcOuN((float)(pcV(AJ_RESOLUCAO) == 1.0f), (float)((pcV(AJ_RESOLUCAO) < 0.5f && 1)));
  float t2 = pcOuN((float)(pcV(AJ_RESOLUCAO) == 3.0f), (float)((pcV(AJ_RESOLUCAO) < 0.5f && 0)));
  pcBorda(60.0f, 20.0f, 200.0f, 115.0f, 8.0f, (t0 != 0.0f ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), pcOuN((t0 != 0.0f ? 3.0f : 1.2f), 1.2f), (t0 != 0.0f ? 1.0f : 0.3f));
  pcTexto(212.0f, 120.0f, 44.0f, "4K", 9.0f, (t0 != 0.0f ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (t0 != 0.0f ? 1.0f : 0.45f), 700, 2, NULL);
  pcBorda(86.0f, 20.0f, 148.0f, 85.1f, 8.0f, (t1 != 0.0f ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), pcOuN((t1 != 0.0f ? 3.0f : 1.2f), 1.2f), (t1 != 0.0f ? 1.0f : 0.3f));
  pcTexto(186.0f, 90.1f, 44.0f, "1080p", 9.0f, (t1 != 0.0f ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (t1 != 0.0f ? 1.0f : 0.45f), 700, 2, NULL);
  pcBorda(110.0f, 20.0f, 100.0f, 57.5f, 8.0f, (t2 != 0.0f ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), pcOuN((t2 != 0.0f ? 3.0f : 1.2f), 1.2f), (t2 != 0.0f ? 1.0f : 0.3f));
  pcTexto(162.0f, 62.5f, 44.0f, "720p", 9.0f, (t2 != 0.0f ? PC_C(NV_C_AJ_MARCA_XTREAM) : PC_C(NV_C_GLASS_FG)), (t2 != 0.0f ? 1.0f : 0.45f), 700, 2, NULL);
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_RESOLUCAO), 14.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_VAITOCAR(void) {
  int t0 = !(pcV(AJ_VAITOCAR) != 0.0f);
  float t1 = pcV(AJ_VAITOCAR);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcIcone("aj_tv", 66.0f, 50.0f, 40.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(26.0f, 111.0f, 120.0f, i18n("Fica nesta TV"), 9.5f, PC_C(NV_C_GLASS_FG), ((t0 ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_tv", 184.0f, 50.0f, 34.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTraco("M222 68H244", PC_C(NV_C_DOCK_ASSISTINDO), 2.4f, (t1 != 0.0f ? 1.0f : 0.4f));
  pcIcone("aj_users", 250.0f, 50.0f, 34.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(174.0f, 111.0f, 120.0f, i18n("Ajuda outras TVs"), 9.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.8f), 500, 1, NULL);
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_TRI_TRAVA(void) {
  int t0 = !(pcV(PC_TRI_TRAVA) != 0.0f);
  float t1 = pcV(PC_TRI_TRAVA);
  pcRet(20.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.2f : 0.035f));
  pcIcone("aj_lock-open", 64.0f, 48.0f, 44.0f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.4f));
  pcTexto(20.0f, 147.0f, 132.0f, i18n("Desligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t0 ? 1.0f : 0.5f), (int)(t0 ? 700.0f : 500.0f), 1, NULL);
  if (t0) {
    pcDisco(86.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
  pcRet(168.0f, 20.0f, 132.0f, 116.0f, 12.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_lock", 212.0f, 48.0f, 44.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcDisco(210.0f, 106.0f, 3.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcDisco(226.0f, 106.0f, 3.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcDisco(242.0f, 106.0f, 3.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcDisco(258.0f, 106.0f, 3.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(168.0f, 147.0f, 132.0f, i18n("Ligado"), 11.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  if (t1 != 0.0f) {
    pcDisco(234.0f, 172.0f, 2.6f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  }
}
static void pc_c_URL_LISTA(void) {
  int t0 = 0.0f < (pcV(AJ_URL_LISTA) - 0.5f);
  int t1 = 1.0f < (pcV(AJ_URL_LISTA) - 0.5f);
  int t2 = 2.0f < (pcV(AJ_URL_LISTA) - 0.5f);
  int t3 = 3.0f < (pcV(AJ_URL_LISTA) - 0.5f);
  int t4 = 4.0f < (pcV(AJ_URL_LISTA) - 0.5f);
  int t5 = 5.0f < (pcV(AJ_URL_LISTA) - 0.5f);
  int t6 = 6.0f < (pcV(AJ_URL_LISTA) - 0.5f);
  int t7 = 7.0f < (pcV(AJ_URL_LISTA) - 0.5f);
  pcIcone("aj_list-music", 142.0f, 30.0f, 36.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(40.0f, 86.0f, 24.0f, 28.0f, 6.0f, PC_C(NV_C_GLASS_FG), (t0 ? 0.8f : 0.08f));
  pcRet(71.0f, 86.0f, 24.0f, 28.0f, 6.0f, PC_C(NV_C_GLASS_FG), (t1 ? 0.8f : 0.08f));
  pcRet(102.0f, 86.0f, 24.0f, 28.0f, 6.0f, PC_C(NV_C_GLASS_FG), (t2 ? 0.8f : 0.08f));
  pcRet(133.0f, 86.0f, 24.0f, 28.0f, 6.0f, PC_C(NV_C_GLASS_FG), (t3 ? 0.8f : 0.08f));
  pcRet(164.0f, 86.0f, 24.0f, 28.0f, 6.0f, PC_C(NV_C_GLASS_FG), (t4 ? 0.8f : 0.08f));
  pcRet(195.0f, 86.0f, 24.0f, 28.0f, 6.0f, PC_C(NV_C_GLASS_FG), (t5 ? 0.8f : 0.08f));
  pcRet(226.0f, 86.0f, 24.0f, 28.0f, 6.0f, PC_C(NV_C_GLASS_FG), (t6 ? 0.8f : 0.08f));
  pcRet(257.0f, 86.0f, 24.0f, 28.0f, 6.0f, PC_C(NV_C_GLASS_FG), (t7 ? 0.8f : 0.08f));
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_URL_LISTA), 18.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_CAPITULOS(void) {
  float t0 = pcV(AJ_CAPITULOS);
  float t1 = pcOuN(pcOuN(pcOuN((float)(t0 == 1.0f), (float)(t0 == 3.0f)), (float)(t0 == 5.0f)), (float)(t0 == 7.0f));
  float t2 = pcOuN(pcOuN(pcOuN((float)(t0 == 2.0f), (float)(t0 == 3.0f)), (float)(t0 == 6.0f)), (float)(t0 == 7.0f));
  pcArte(26.0f, 34.0f, 84.0f, 56.0f, 7.0f, 0, (t1 != 0.0f ? 1.0f : 0.25f), 0);
  pcRet(26.0f, 96.0f, 84.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.2f);
  if (t1 != 0.0f) {
    pcRet(40.0f, 93.0f, 2.5f, 10.0f, 1.0f, PC_C(NV_C_ACCENT), 1.0f);
    pcRet(60.0f, 93.0f, 2.5f, 10.0f, 1.0f, PC_C(NV_C_ACCENT), 1.0f);
    pcRet(84.0f, 93.0f, 2.5f, 10.0f, 1.0f, PC_C(NV_C_ACCENT), 1.0f);
  }
  pcTexto(26.0f, 110.0f, 84.0f, i18n("Filmes"), 11.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 600, 1, NULL);
  pcArte(118.0f, 34.0f, 84.0f, 56.0f, 7.0f, 8, (t2 != 0.0f ? 1.0f : 0.25f), 0);
  pcRet(118.0f, 96.0f, 84.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.2f);
  if (t2 != 0.0f) {
    pcRet(132.0f, 93.0f, 2.5f, 10.0f, 1.0f, PC_C(NV_C_ACCENT), 1.0f);
    pcRet(152.0f, 93.0f, 2.5f, 10.0f, 1.0f, PC_C(NV_C_ACCENT), 1.0f);
    pcRet(176.0f, 93.0f, 2.5f, 10.0f, 1.0f, PC_C(NV_C_ACCENT), 1.0f);
  }
  pcTexto(118.0f, 110.0f, 84.0f, i18n("Séries"), 11.0f, PC_C(NV_C_GLASS_FG), (t2 != 0.0f ? 1.0f : 0.4f), 600, 1, NULL);
  pcArte(210.0f, 34.0f, 84.0f, 56.0f, 7.0f, 5, (t0 > 3.5f ? 1.0f : 0.25f), 0);
  pcRet(210.0f, 96.0f, 84.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.2f);
  if (t0 > 3.5f) {
    pcRet(224.0f, 93.0f, 2.5f, 10.0f, 1.0f, PC_C(NV_C_ACCENT), 1.0f);
    pcRet(244.0f, 93.0f, 2.5f, 10.0f, 1.0f, PC_C(NV_C_ACCENT), 1.0f);
    pcRet(268.0f, 93.0f, 2.5f, 10.0f, 1.0f, PC_C(NV_C_ACCENT), 1.0f);
  }
  pcTexto(210.0f, 110.0f, 84.0f, i18n("Anime"), 11.0f, PC_C(NV_C_GLASS_FG), (t0 > 3.5f ? 1.0f : 0.4f), 600, 1, NULL);
  pcTexto(24.0f, 168.0f, 272.0f, pcX(AJ_CAPITULOS), 14.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void pc_c_PLAYER_EXTERNO(void) {
  int t0 = pcV(AJ_PLAYER_EXTERNO) > -0.5f;
  float t1 = (t0 ? (float)(pcV(AJ_PLAYER_EXTERNO) < 0.5f) : 0.0f);
  int t2 = pcV(AJ_PLAYER_EXTERNO) > 0.5f;
  float t3 = (t2 ? (float)(pcV(AJ_PLAYER_EXTERNO) < 1.5f) : 0.0f);
  int t4 = pcV(AJ_PLAYER_EXTERNO) > 1.5f;
  float t5 = (t4 ? (float)(pcV(AJ_PLAYER_EXTERNO) < 2.5f) : 0.0f);
  pcRet(16.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_circle-play", 42.0f, 52.0f, 40.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(16.0f, 144.0f, 92.0f, i18n("Interno"), 10.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(114.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_arrow-up-right", 140.0f, 52.0f, 40.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.4f));
  pcTexto(114.0f, 144.0f, 92.0f, i18n("Externo"), 10.5f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.5f), (int)(t3 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(212.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_circle-help", 238.0f, 52.0f, 40.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.4f));
  pcTexto(212.0f, 144.0f, 92.0f, i18n("Perguntar sempre"), 10.5f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.5f), (int)(t5 != 0.0f ? 700.0f : 500.0f), 1, NULL);
}
static void pc_c_FONTE_OCULTAR_DV(void) {
  int t0 = pcV(AJ_FONTE_OCULTAR_DV) > -0.5f;
  float t1 = (t0 ? (float)(pcV(AJ_FONTE_OCULTAR_DV) < 0.5f) : 0.0f);
  int t2 = pcV(AJ_FONTE_OCULTAR_DV) > 0.5f;
  float t3 = (t2 ? (float)(pcV(AJ_FONTE_OCULTAR_DV) < 1.5f) : 0.0f);
  int t4 = pcV(AJ_FONTE_OCULTAR_DV) > 1.5f;
  float t5 = (t4 ? (float)(pcV(AJ_FONTE_OCULTAR_DV) < 2.5f) : 0.0f);
  pcRet(16.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(24.0f, 42.0f, 76.0f, 24.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.2f));
  pcTexto(29.0f, 48.5f, 68.0f, "1080p", 9.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(24.0f, 74.0f, 76.0f, 24.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.04f));
  pcTexto(29.0f, 80.5f, 68.0f, "4K Dolby Vision", 8.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.3f), 600, 0, NULL);
  pcTraco("M29 86H94", PC_C(NV_C_PRESSURE_CRIT), 1.6f, (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(16.0f, 144.0f, 92.0f, i18n("Ligado"), 10.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(114.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 0.2f : 0.035f));
  pcRet(122.0f, 42.0f, 76.0f, 24.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t3 != 0.0f ? 1.0f : 0.4f) * 0.2f));
  pcTexto(127.0f, 48.5f, 68.0f, "1080p", 9.5f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(122.0f, 74.0f, 76.0f, 24.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t3 != 0.0f ? 1.0f : 0.4f) * 0.2f));
  pcTexto(127.0f, 80.5f, 68.0f, "4K Dolby Vision", 8.5f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcTexto(114.0f, 144.0f, 92.0f, i18n("Desligado"), 10.5f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.5f), (int)(t3 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(212.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_tv", 242.0f, 40.0f, 32.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.4f));
  pcIcone("aj_wand-sparkles", 248.0f, 84.0f, 20.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.4f));
  pcTexto(212.0f, 144.0f, 92.0f, i18n("Automático"), 10.5f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.5f), (int)(t5 != 0.0f ? 700.0f : 500.0f), 1, NULL);
}
static void pc_c_FONTE_OCULTAR_AUDIO(void) {
  int t0 = pcV(AJ_FONTE_OCULTAR_AUDIO) > -0.5f;
  float t1 = (t0 ? (float)(pcV(AJ_FONTE_OCULTAR_AUDIO) < 0.5f) : 0.0f);
  int t2 = pcV(AJ_FONTE_OCULTAR_AUDIO) > 0.5f;
  float t3 = (t2 ? (float)(pcV(AJ_FONTE_OCULTAR_AUDIO) < 1.5f) : 0.0f);
  int t4 = pcV(AJ_FONTE_OCULTAR_AUDIO) > 1.5f;
  float t5 = (t4 ? (float)(pcV(AJ_FONTE_OCULTAR_AUDIO) < 2.5f) : 0.0f);
  pcRet(16.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(24.0f, 42.0f, 76.0f, 24.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.2f));
  pcTexto(29.0f, 48.5f, 68.0f, "1080p", 9.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(24.0f, 74.0f, 76.0f, 24.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.04f));
  pcTexto(29.0f, 80.5f, 68.0f, "4K TrueHD 7.1", 8.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.3f), 600, 0, NULL);
  pcTraco("M29 86H94", PC_C(NV_C_PRESSURE_CRIT), 1.6f, (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(16.0f, 144.0f, 92.0f, i18n("Ligado"), 10.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(114.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 0.2f : 0.035f));
  pcRet(122.0f, 42.0f, 76.0f, 24.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t3 != 0.0f ? 1.0f : 0.4f) * 0.2f));
  pcTexto(127.0f, 48.5f, 68.0f, "1080p", 9.5f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(122.0f, 74.0f, 76.0f, 24.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t3 != 0.0f ? 1.0f : 0.4f) * 0.2f));
  pcTexto(127.0f, 80.5f, 68.0f, "4K TrueHD 7.1", 8.5f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcTexto(114.0f, 144.0f, 92.0f, i18n("Desligado"), 10.5f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.5f), (int)(t3 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(212.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_tv", 242.0f, 40.0f, 32.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.4f));
  pcIcone("aj_wand-sparkles", 248.0f, 84.0f, 20.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.4f));
  pcTexto(212.0f, 144.0f, 92.0f, i18n("Automático"), 10.5f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.5f), (int)(t5 != 0.0f ? 700.0f : 500.0f), 1, NULL);
}
static void pc_c_FONTE_OCULTAR_VIDEO(void) {
  int t0 = pcV(AJ_FONTE_OCULTAR_VIDEO) > -0.5f;
  float t1 = (t0 ? (float)(pcV(AJ_FONTE_OCULTAR_VIDEO) < 0.5f) : 0.0f);
  int t2 = pcV(AJ_FONTE_OCULTAR_VIDEO) > 0.5f;
  float t3 = (t2 ? (float)(pcV(AJ_FONTE_OCULTAR_VIDEO) < 1.5f) : 0.0f);
  int t4 = pcV(AJ_FONTE_OCULTAR_VIDEO) > 1.5f;
  float t5 = (t4 ? (float)(pcV(AJ_FONTE_OCULTAR_VIDEO) < 2.5f) : 0.0f);
  pcRet(16.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 0.2f : 0.035f));
  pcRet(24.0f, 42.0f, 76.0f, 24.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.2f));
  pcTexto(29.0f, 48.5f, 68.0f, "1080p", 9.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(24.0f, 74.0f, 76.0f, 24.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.04f));
  pcTexto(29.0f, 80.5f, 68.0f, "8K AV1", 8.5f, PC_C(NV_C_GLASS_FG), ((t1 != 0.0f ? 1.0f : 0.4f) * 0.3f), 600, 0, NULL);
  pcTraco("M29 86H94", PC_C(NV_C_PRESSURE_CRIT), 1.6f, (t1 != 0.0f ? 1.0f : 0.4f));
  pcTexto(16.0f, 144.0f, 92.0f, i18n("Ligado"), 10.5f, PC_C(NV_C_GLASS_FG), (t1 != 0.0f ? 1.0f : 0.5f), (int)(t1 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(114.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 0.2f : 0.035f));
  pcRet(122.0f, 42.0f, 76.0f, 24.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t3 != 0.0f ? 1.0f : 0.4f) * 0.2f));
  pcTexto(127.0f, 48.5f, 68.0f, "1080p", 9.5f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcRet(122.0f, 74.0f, 76.0f, 24.0f, 6.0f, PC_C(NV_C_GLASS_FG), ((t3 != 0.0f ? 1.0f : 0.4f) * 0.2f));
  pcTexto(127.0f, 80.5f, 68.0f, "8K AV1", 8.5f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.4f), 600, 0, NULL);
  pcTexto(114.0f, 144.0f, 92.0f, i18n("Desligado"), 10.5f, PC_C(NV_C_GLASS_FG), (t3 != 0.0f ? 1.0f : 0.5f), (int)(t3 != 0.0f ? 700.0f : 500.0f), 1, NULL);
  pcRet(212.0f, 24.0f, 92.0f, 112.0f, 11.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 0.2f : 0.035f));
  pcIcone("aj_tv", 242.0f, 40.0f, 32.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.4f));
  pcIcone("aj_wand-sparkles", 248.0f, 84.0f, 20.0f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.4f));
  pcTexto(212.0f, 144.0f, 92.0f, i18n("Automático"), 10.5f, PC_C(NV_C_GLASS_FG), (t5 != 0.0f ? 1.0f : 0.5f), (int)(t5 != 0.0f ? 700.0f : 500.0f), 1, NULL);
}
static void pc_revela(void) {
  int t0 = pcV(AJ_PLR_BOTOES_LADO) > 0.5f;
  int t1 = pcV(AJ_PLR_INFO_POS) > 0.5f;
  float t2 = (t0 ? 20.0f : 172.0f);
  float t3 = (t0 ? 162.0f : 20.0f);
  float t4 = ((t2 + 9.0f) + ((t0 ? 5.0f : 0.0f) * 22.0f));
  float t5 = ((t2 + 9.0f) + ((t0 ? 4.0f : 1.0f) * 22.0f));
  float t6 = ((t2 + 9.0f) + ((t0 ? 3.0f : 2.0f) * 22.0f));
  float t7 = ((t2 + 9.0f) + ((t0 ? 2.0f : 3.0f) * 22.0f));
  float t8 = ((t2 + 9.0f) + ((t0 ? 1.0f : 4.0f) * 22.0f));
  float t9 = ((t2 + 9.0f) + ((t0 ? 0.0f : 5.0f) * 22.0f));
  pcArte(0.0f, 0.0f, 320.0f, 200.0f, 0.0f, 0, 1.0f, 0);
  pcRet(0.0f, 0.0f, 320.0f, 200.0f, 0.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.61f);
  pcRet(20.0f, 14.0f, 91.0f, 18.0f, 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.5f);
  pcTexto(20.0f, 17.0f, 91.0f, "4K · Dolby Vision", 9.0f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 1, NULL);
  pcRet(254.0f, 14.0f, 46.0f, 18.0f, 9.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.5f);
  pcTexto(254.0f, 17.0f, 46.0f, "21:20", 9.0f, PC_C(NV_C_GLASS_FG), 1.0f, 600, 1, NULL);
  pcArte(20.0f, 111.0f, 120.0f, 19.0f, 0.0f, 9, 1.0f, 1);
  pcTexto(16.0f, 139.0f, 32.0f, "18:42", 9.0f, PC_C(NV_C_GLASS_FG), 0.9f, 500, 0, NULL);
  pcRet(50.0f, 143.0f, 215.0f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(50.0f, 143.0f, 70.0f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcDisco(120.0f, 144.5f, 3.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(267.0f, 139.0f, 37.0f, "−38:28", 9.0f, PC_C(NV_C_GLASS_FG), 0.9f, 500, 2, NULL);
  pcDisco(t4, 172.0f, 9.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcIcone("aj_settings-2", (t4 - 5.5f), 166.5f, 11.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcDisco(t5, 172.0f, 9.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcIcone("aj_layers", (t5 - 5.5f), 166.5f, 11.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcDisco(t6, 172.0f, 9.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcIcone("aj_list-video", (t6 - 5.5f), 166.5f, 11.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcDisco(t7, 172.0f, 9.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcIcone("aj_captions", (t7 - 5.5f), 166.5f, 11.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f);
  if (pcFoco(1, AJ_PLR_BOTOES_LADO)) {
    pcZ((t7 - 9.0f), 163.0f, 18.0f, 18.0f, 9.0f);
  }
  pcDisco(t8, 172.0f, 9.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcIcone("aj_audio-lines", (t8 - 5.5f), 166.5f, 11.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcDisco(t9, 172.0f, 9.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcIcone("aj_skip-forward", (t9 - 5.5f), 166.5f, 11.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  if (t1) {
    pcTexto(154.0f, 116.0f, 66.0f, i18n("Legendas"), 9.0f, PC_C(NV_C_GLASS_FG), 0.8f, 500, 2, NULL);
    pcRet(226.0f, 115.0f, 1.0f, 13.0f, 0.5f, PC_C(NV_C_GLASS_FG), 0.4f);
    pcTexto(233.0f, 115.0f, 67.0f, i18n("Português"), 10.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
    if (pcFoco(1, AJ_PLR_INFO_POS)) {
      pcZ(154.0f, 115.0f, 146.0f, 14.0f, 6.0f);
    }
  } else {
    if (t0) {
      pcTexto(t3, 159.0f, 138.0f, i18n("Legendas"), 9.0f, PC_C(NV_C_GLASS_FG), 0.8f, 500, 0, NULL);
      pcTexto(t3, 170.0f, 138.0f, i18n("Português"), 11.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 0, NULL);
    } else {
      pcTexto(t3, 159.0f, 138.0f, i18n("Legendas"), 9.0f, PC_C(NV_C_GLASS_FG), 0.8f, 500, 2, NULL);
      pcTexto(t3, 170.0f, 138.0f, i18n("Português"), 11.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 2, NULL);
    }
    if (pcFoco(1, AJ_PLR_INFO_POS)) {
      pcZ(t3, 159.0f, 138.0f, 24.0f, 6.0f);
    }
  }
}
static const struct { const char *nome; void (*pintar)(void); int viva; } PECAS[] = {
  { "imagemsom", pc_imagemsom, 1 },
  { "regras", pc_regras, 0 },
  { "repetir", pc_repetir, 0 },
  { "buscarfonte", pc_buscarfonte, 0 },
  { "regex", pc_regex, 0 },
  { "rapido", pc_rapido, 0 },
  { "esconder", pc_esconder, 0 },
  { "cartaofonte", pc_cartaofonte, 0 },
  { "pausa", pc_pausa, 0 },
  { "pular", pc_pular, 0 },
  { "cenas", pc_cenas, 0 },
  { "abertura", pc_abertura, 0 },
  { "fim", pc_fim, 0 },
  { "teclasplayer", pc_teclasplayer, 0 },
  { "teclasguia", pc_teclasguia, 0 },
  { "miniaturas", pc_miniaturas, 0 },
  { "openseek", pc_openseek, 1 },
  { "acertar", pc_acertar, 0 },
  { "somtv", pc_somtv, 1 },
  { "outroaudio", pc_outroaudio, 0 },
  { "imagemtv", pc_imagemtv, 0 },
  { "memoria", pc_memoria, 0 },
  { "outroplayer", pc_outroplayer, 0 },
  { "p2p", pc_p2p, 1 },
  { "idiomas", pc_idiomas, 0 },
  { "legauto", pc_legauto, 0 },
  { "sincronia", pc_sincronia, 0 },
  { "leg1", pc_leg1, 0 },
  { "leg2", pc_leg2, 0 },
  { "addons", pc_addons, 0 },
  { "falha", pc_falha, 0 },
  { "debrid", pc_debrid, 0 },
  { "servidores", pc_servidores, 0 },
  { "tailnet", pc_tailnet, 1 },
  { "xtream", pc_xtream, 0 },
  { "stalker", pc_stalker, 0 },
  { "m3u", pc_m3u, 0 },
  { "contatv", pc_contatv, 0 },
  { "programacao", pc_programacao, 0 },
  { "guia", pc_guia, 0 },
  { "esportes", pc_esportes, 0 },
  { "gravacao", pc_gravacao, 1 },
  { "gravrede", pc_gravrede, 1 },
  { "canal", pc_canal, 0 },
  { "layout", pc_layout, 0 },
  { "destaque", pc_destaque, 0 },
  { "dadosdestaque", pc_dadosdestaque, 0 },
  { "fileiras", pc_fileiras, 0 },
  { "oqueentra", pc_oqueentra, 0 },
  { "nocartaz", pc_nocartaz, 0 },
  { "colecoes", pc_colecoes, 0 },
  { "continuar", pc_continuar, 0 },
  { "regrascw", pc_regrascw, 0 },
  { "barra", pc_barra, 0 },
  { "atalhos", pc_atalhos, 0 },
  { "perfis", pc_perfis, 0 },
  { "cores", pc_cores, 0 },
  { "texto", pc_texto, 0 },
  { "movimento", pc_movimento, 1 },
  { "estilopagina", pc_estilopagina, 0 },
  { "logo", pc_logo, 0 },
  { "descanso", pc_descanso, 0 },
  { "modo", pc_modo, 0 },
  { "pagtitulo", pc_pagtitulo, 0 },
  { "notas", pc_notas, 0 },
  { "ordemnotas", pc_ordemnotas, 0 },
  { "mdblist", pc_mdblist, 0 },
  { "dados", pc_dados, 0 },
  { "dadosextra", pc_dadosextra, 0 },
  { "cartazfoco", pc_cartazfoco, 0 },
  { "forma", pc_forma, 0 },
  { "camadas", pc_camadas, 0 },
  { "posteres", pc_posteres, 0 },
  { "trailers", pc_trailers, 0 },
  { "somtrailer", pc_somtrailer, 1 },
  { "perfil", pc_perfil, 0 },
  { "trakt", pc_trakt, 0 },
  { "conquistas", pc_conquistas, 0 },
  { "enquete", pc_enquete, 0 },
  { "celulares", pc_celulares, 0 },
  { "sessao", pc_sessao, 0 },
  { "servidor", pc_servidor, 0 },
  { "tela", pc_tela, 0 },
  { "diagnostico", pc_diagnostico, 0 },
  { "ajuda", pc_ajuda, 0 },
  { "farol", pc_farol, 0 },
  { "sense", pc_sense, 1 },
  { "app", pc_app, 0 },
  { "registro", pc_registro, 0 },
  { "pin", pc_pin, 0 },
  { "limites", pc_limites, 0 },
  { "armazenamento", pc_armazenamento, 0 },
  { "armusos", pc_armusos, 0 },
  { "armliberar", pc_armliberar, 0 },
  { "equipamentos", pc_equipamentos, 0 },
  { "c_FONTE_PRAZO", pc_c_FONTE_PRAZO, 0 },
  { "c_LINK_PRAZO", pc_c_LINK_PRAZO, 0 },
  { "c_MANTER_PRAZO", pc_c_MANTER_PRAZO, 0 },
  { "c_P2P_PRAZO_META", pc_c_P2P_PRAZO_META, 0 },
  { "c_LIVETV_ESPERA", pc_c_LIVETV_ESPERA, 0 },
  { "c_PROXIMO_CONTAGEM", pc_c_PROXIMO_CONTAGEM, 0 },
  { "c_HERO_TRAILER_ESPERA", pc_c_HERO_TRAILER_ESPERA, 0 },
  { "c_EXPANDIR_ATRASO", pc_c_EXPANDIR_ATRASO, 0 },
  { "c_ESMAECER", pc_c_ESMAECER, 0 },
  { "c_RELOGIO_12H", pc_c_RELOGIO_12H, 0 },
  { "c_AUDIO_OFFSET", pc_c_AUDIO_OFFSET, 0 },
  { "c_LEG1_ATRASO", pc_c_LEG1_ATRASO, 0 },
  { "c_LEG2_ATRASO", pc_c_LEG2_ATRASO, 0 },
  { "c_SEEKR_AJUSTE", pc_c_SEEKR_AJUSTE, 0 },
  { "c_LEG_ESTILO_LIGADO", pc_c_LEG_ESTILO_LIGADO, 0 },
  { "c_LEG1_OPACIDADE", pc_c_LEG1_OPACIDADE, 0 },
  { "c_LEG2_OPACIDADE", pc_c_LEG2_OPACIDADE, 0 },
  { "c_LEG1_FUNDO_OPAC", pc_c_LEG1_FUNDO_OPAC, 0 },
  { "c_LEG1_BORDA", pc_c_LEG1_BORDA, 0 },
  { "c_LEG2_BORDA", pc_c_LEG2_BORDA, 0 },
  { "c_LEG1_COR_BORDA", pc_c_LEG1_COR_BORDA, 0 },
  { "c_LEG2_COR_BORDA", pc_c_LEG2_COR_BORDA, 0 },
  { "c_LEG_CONTORNO_COR", pc_c_LEG_CONTORNO_COR, 0 },
  { "c_LEG1_ESPACO", pc_c_LEG1_ESPACO, 0 },
  { "c_LEG2_POS", pc_c_LEG2_POS, 0 },
  { "c_LEG2_POSICAO", pc_c_LEG2_POSICAO, 0 },
  { "c_LEG_ASS_PESO", pc_c_LEG_ASS_PESO, 0 },
  { "c_LEG_MOSTRAR", pc_c_LEG_MOSTRAR, 0 },
  { "c_LEG_SYNC_AUTO", pc_c_LEG_SYNC_AUTO, 0 },
  { "c_LEG_SYNC_AUDIO", pc_c_LEG_SYNC_AUDIO, 0 },
  { "c_LEG_SYNC_AUDIO_MOVEL", pc_c_LEG_SYNC_AUDIO_MOVEL, 0 },
  { "c_LEG_QUEIMAR", pc_c_LEG_QUEIMAR, 0 },
  { "c_AUD_LINGUA", pc_c_AUD_LINGUA, 0 },
  { "c_LEG_LINGUA", pc_c_LEG_LINGUA, 0 },
  { "c_LEG_LINGUA2", pc_c_LEG_LINGUA2, 0 },
  { "c_FONTE_IDIOMA_AUDIO", pc_c_FONTE_IDIOMA_AUDIO, 0 },
  { "c_FOLHA_CLASSICA", pc_c_FOLHA_CLASSICA, 0 },
  { "c_FONTE_CARGA_BRILHO", pc_c_FONTE_CARGA_BRILHO, 0 },
  { "c_DET_FONTE_ANTECIP", pc_c_DET_FONTE_ANTECIP, 0 },
  { "c_FONTE_OUTROS", pc_c_FONTE_OUTROS, 0 },
  { "c_SELOS_PACOTE", pc_c_SELOS_PACOTE, 0 },
  { "c_ESTAT_TAMANHO", pc_c_ESTAT_TAMANHO, 0 },
  { "c_SHOW_SKIP_RECAP", pc_c_SHOW_SKIP_RECAP, 0 },
  { "c_SHOW_SKIP_CREDITS", pc_c_SHOW_SKIP_CREDITS, 0 },
  { "c_PROPORCAO_PADRAO", pc_c_PROPORCAO_PADRAO, 0 },
  { "c_HDR_UI", pc_c_HDR_UI, 0 },
  { "c_DV_AUDIO", pc_c_DV_AUDIO, 0 },
  { "c_EXT_AUDIO_AVISO", pc_c_EXT_AUDIO_AVISO, 0 },
  { "c_EXT_AUDIO_GRANDE", pc_c_EXT_AUDIO_GRANDE, 0 },
  { "c_EXT_AUDIO_COPIAS", pc_c_EXT_AUDIO_COPIAS, 0 },
  { "c_EXT_AUDIO_ORDEM", pc_c_EXT_AUDIO_ORDEM, 0 },
  { "c_EXT_AUDIO_CACHE", pc_c_EXT_AUDIO_CACHE, 0 },
  { "c_HDR10P_STRIP", pc_c_HDR10P_STRIP, 0 },
  { "c_TUNNELING", pc_c_TUNNELING, 0 },
  { "c_DV_MKV", pc_c_DV_MKV, 0 },
  { "c_DV7", pc_c_DV7, 0 },
  { "c_DV7_MAPPING", pc_c_DV7_MAPPING, 0 },
  { "c_MP4_BD_TEST", pc_c_MP4_BD_TEST, 0 },
  { "c_RETOMADA_MORNA", pc_c_RETOMADA_MORNA, 0 },
  { "c_CACHE_SEEK", pc_c_CACHE_SEEK, 0 },
  { "c_P2P_LIMITE", pc_c_P2P_LIMITE, 0 },
  { "c_BUFFER", pc_c_BUFFER, 0 },
  { "c_TEX_MB", pc_c_TEX_MB, 0 },
  { "c_MINIATURA_RES", pc_c_MINIATURA_RES, 0 },
  { "c_BUFFER_NATIVE_CONNECTIONS", pc_c_BUFFER_NATIVE_CONNECTIONS, 0 },
  { "c_BUFFER_CONVERSION_CONNECTIONS", pc_c_BUFFER_CONVERSION_CONNECTIONS, 0 },
  { "c_BUFFER_DADOS", pc_c_BUFFER_DADOS, 0 },
  { "c_RAM_OVERLAY", pc_c_RAM_OVERLAY, 0 },
  { "c_RAM_VERDE", pc_c_RAM_VERDE, 0 },
  { "c_BUFFER_RAM_REDUZ", pc_c_BUFFER_RAM_REDUZ, 0 },
  { "c_PLAYER_ANIME", pc_c_PLAYER_ANIME, 0 },
  { "c_P2P_DESTINO", pc_c_P2P_DESTINO, 0 },
  { "c_DIRECT_CACHE_USB", pc_c_DIRECT_CACHE_USB, 0 },
  { "c_DVR_SMB_ATIVO", pc_c_DVR_SMB_ATIVO, 0 },
  { "c_GUIA_FONTE", pc_c_GUIA_FONTE, 0 },
  { "c_ABRIR_TOCANDO", pc_c_ABRIR_TOCANDO, 0 },
  { "c_GUIA_PREVIA_DESTACAR", pc_c_GUIA_PREVIA_DESTACAR, 0 },
  { "c_GUIA_ORDEM", pc_c_GUIA_ORDEM, 0 },
  { "c_GUIA_DIAS", pc_c_GUIA_DIAS, 0 },
  { "c_TELA_INICIAL", pc_c_TELA_INICIAL, 0 },
  { "c_LIVETV_MODO", pc_c_LIVETV_MODO, 0 },
  { "c_LIVETV_PROXY", pc_c_LIVETV_PROXY, 0 },
  { "c_XTREAM_CONEXOES", pc_c_XTREAM_CONEXOES, 0 },
  { "c_LIVETV_RES", pc_c_LIVETV_RES, 0 },
  { "c_LOG_REDE", pc_c_LOG_REDE, 0 },
  { "c_DIAGNOSTICS_QR", pc_c_DIAGNOSTICS_QR, 0 },
  { "c_ADDONS_PRINCIPAL", pc_c_ADDONS_PRINCIPAL, 0 },
  { "c_AJUSTES_DO_PRINCIPAL", pc_c_AJUSTES_DO_PRINCIPAL, 0 },
  { "c_BUSCA_NUVIO", pc_c_BUSCA_NUVIO, 0 },
  { "c_HOME_LAYOUT", pc_c_HOME_LAYOUT, 0 },
  { "c_FUNDO_DIN", pc_c_FUNDO_DIN, 0 },
  { "c_FUNDO_DIN_COR", pc_c_FUNDO_DIN_COR, 0 },
  { "c_HERO_SINOPSE_TAM", pc_c_HERO_SINOPSE_TAM, 0 },
  { "c_HERO_TRANSICAO", pc_c_HERO_TRANSICAO, 0 },
  { "c_HERO_LISTA", pc_c_HERO_LISTA, 0 },
  { "c_FIL_LIMITE", pc_c_FIL_LIMITE, 0 },
  { "c_ITENS_FILEIRA", pc_c_ITENS_FILEIRA, 0 },
  { "c_TITULO_FIL", pc_c_TITULO_FIL, 0 },
  { "c_PALCO_FUNDO", pc_c_PALCO_FUNDO, 0 },
  { "c_ABAS_ESTILO", pc_c_ABAS_ESTILO, 0 },
  { "c_AMIGOS_ESTILO", pc_c_AMIGOS_ESTILO, 0 },
  { "c_CW_ESTILO", pc_c_CW_ESTILO, 0 },
  { "c_CW_ORDEM", pc_c_CW_ORDEM, 0 },
  { "c_CW_OK", pc_c_CW_OK, 0 },
  { "c_CW_RETIDO_TAMBEM", pc_c_CW_RETIDO_TAMBEM, 0 },
  { "c_CW_FURTHEST", pc_c_CW_FURTHEST, 0 },
  { "c_CW_FONTE", pc_c_CW_FONTE, 0 },
  { "c_RAIL_BLUR", pc_c_RAIL_BLUR, 0 },
  { "c_MIC_BUSCA", pc_c_MIC_BUSCA, 0 },
  { "c_PS_FUNDO", pc_c_PS_FUNDO, 0 },
  { "c_SELO_VISTO", pc_c_SELO_VISTO, 0 },
  { "c_ARTE_TOM", pc_c_ARTE_TOM, 0 },
  { "c_COR_LOGO", pc_c_COR_LOGO, 0 },
  { "c_FUNDO", pc_c_FUNDO, 0 },
  { "c_FUNDO_ACENTO", pc_c_FUNDO_ACENTO, 0 },
  { "c_FOCO_ESTILO", pc_c_FOCO_ESTILO, 0 },
  { "c_VIDRO", pc_c_VIDRO, 0 },
  { "c_VIDRO_FOSCO", pc_c_VIDRO_FOSCO, 0 },
  { "c_VIDRO_QUALIDADE", pc_c_VIDRO_QUALIDADE, 0 },
  { "c_SUAVIZAR_DEGRADES", pc_c_SUAVIZAR_DEGRADES, 0 },
  { "c_TAMANHO_UI", pc_c_TAMANHO_UI, 0 },
  { "c_TAMANHO_AJUSTES", pc_c_TAMANHO_AJUSTES, 0 },
  { "c_LAYOUT_AJUSTES", pc_c_LAYOUT_AJUSTES, 0 },
  { "c_PAGINA_ESTILO", pc_c_PAGINA_ESTILO, 0 },
  { "c_DET_PROG_TRILHA", pc_c_DET_PROG_TRILHA, 0 },
  { "c_LOGO_APP", pc_c_LOGO_APP, 0 },
  { "c_TECLADO_ANDROID", pc_c_TECLADO_ANDROID, 0 },
  { "c_DET_META_EXT", pc_c_DET_META_EXT, 0 },
  { "c_HERO_ARTE_DIF", pc_c_HERO_ARTE_DIF, 0 },
  { "c_HERO_FUNDO", pc_c_HERO_FUNDO, 0 },
  { "c_TRAILER_ZOOM_TPK", pc_c_TRAILER_ZOOM_TPK, 0 },
  { "c_TRAILER_ASPECTO", pc_c_TRAILER_ASPECTO, 0 },
  { "c_FOCO_TRAILER", pc_c_FOCO_TRAILER, 0 },
  { "c_PERFIL_PESQ", pc_c_PERFIL_PESQ, 0 },
  { "c_LOGIN_CODIGO", pc_c_LOGIN_CODIGO, 0 },
  { "c_GPU_EFEITOS", pc_c_GPU_EFEITOS, 0 },
  { "c_AMPLIAR_UI", pc_c_AMPLIAR_UI, 0 },
  { "c_AMPLIACAO_ALGO", pc_c_AMPLIACAO_ALGO, 0 },
  { "c_AMPLIACAO_NITIDEZ", pc_c_AMPLIACAO_NITIDEZ, 0 },
  { "c_QUALIDADE_IMG", pc_c_QUALIDADE_IMG, 0 },
  { "c_NAV_RAPIDA", pc_c_NAV_RAPIDA, 0 },
  { "c_TV_HOME", pc_c_TV_HOME, 0 },
  { "c_FAROL_AVISOS", pc_c_FAROL_AVISOS, 0 },
  { "c_SENSE_SEGURAR_ILHA", pc_c_SENSE_SEGURAR_ILHA, 0 },
  { "c_MEDIDOR", pc_c_MEDIDOR, 0 },
  { "c_QUALIDADE", pc_c_QUALIDADE, 0 },
  { "c_FONTE_HDR", pc_c_FONTE_HDR, 0 },
  { "c_FONTE_PRIORIDADE", pc_c_FONTE_PRIORIDADE, 0 },
  { "c_FONTE_REPOR", pc_c_FONTE_REPOR, 0 },
  { "c_TAM_MAX", pc_c_TAM_MAX, 0 },
  { "c_TAM_MIN", pc_c_TAM_MIN, 0 },
  { "c_FONTE_ORDEM_USO", pc_c_FONTE_ORDEM_USO, 0 },
  { "c_FONTE_AUTO", pc_c_FONTE_AUTO, 0 },
  { "c_FONTE_ORDEM_ADDON", pc_c_FONTE_ORDEM_ADDON, 0 },
  { "c_FONTE_TOCAR_CONFERINDO", pc_c_FONTE_TOCAR_CONFERINDO, 0 },
  { "c_FONTE_REGEX_MODELO", pc_c_FONTE_REGEX_MODELO, 0 },
  { "c_FONTE_TEXTO", pc_c_FONTE_TEXTO, 0 },
  { "c_SELOS_CORES", pc_c_SELOS_CORES, 0 },
  { "c_SOURCE_BADGE_POSITION", pc_c_SOURCE_BADGE_POSITION, 0 },
  { "c_PLR_FORMATO", pc_c_PLR_FORMATO, 0 },
  { "c_PLR_FORMATO_POS", pc_c_PLR_FORMATO_POS, 0 },
  { "c_PLR_CODEC", pc_c_PLR_CODEC, 0 },
  { "c_ABERTURA_ADDON", pc_c_ABERTURA_ADDON, 0 },
  { "c_SAIDA_PLAYER", pc_c_SAIDA_PLAYER, 0 },
  { "c_BRILHO_PLAYER", pc_c_BRILHO_PLAYER, 0 },
  { "c_COR_PLAYER_VERMELHA", pc_c_COR_PLAYER_VERMELHA, 0 },
  { "c_COR_PLAYER_VERDE", pc_c_COR_PLAYER_VERDE, 0 },
  { "c_COR_PLAYER_AMARELA", pc_c_COR_PLAYER_AMARELA, 0 },
  { "c_COR_PLAYER_AZUL", pc_c_COR_PLAYER_AZUL, 0 },
  { "c_COR_GUIA_VERMELHA", pc_c_COR_GUIA_VERMELHA, 0 },
  { "c_COR_GUIA_VERDE", pc_c_COR_GUIA_VERDE, 0 },
  { "c_COR_GUIA_AMARELA", pc_c_COR_GUIA_AMARELA, 0 },
  { "c_COR_GUIA_AZUL", pc_c_COR_GUIA_AZUL, 0 },
  { "c_PREVIA_PROVEDOR", pc_c_PREVIA_PROVEDOR, 0 },
  { "c_DTS_AC3", pc_c_DTS_AC3, 0 },
  { "c_EXT_AUDIO_PASSO", pc_c_EXT_AUDIO_PASSO, 0 },
  { "c_EXT_AUDIO_MODO", pc_c_EXT_AUDIO_MODO, 0 },
  { "c_CASA_AJUDAR", pc_c_CASA_AJUDAR, 0 },
  { "c_IDIOMA", pc_c_IDIOMA, 0 },
  { "c_AUD_LINGUA2", pc_c_AUD_LINGUA2, 0 },
  { "c_TMDB_IDIOMA", pc_c_TMDB_IDIOMA, 0 },
  { "c_TRAILER_AUDIO", pc_c_TRAILER_AUDIO, 0 },
  { "c_LEG_FORCADA", pc_c_LEG_FORCADA, 0 },
  { "c_LEG_EVITAR_SDH", pc_c_LEG_EVITAR_SDH, 0 },
  { "c_LEG_TEMPORARIA", pc_c_LEG_TEMPORARIA, 0 },
  { "c_ASS_MOTOR", pc_c_ASS_MOTOR, 0 },
  { "c_LEG2_FUNDO", pc_c_LEG2_FUNDO, 0 },
  { "c_BUSCA_ORIGEM", pc_c_BUSCA_ORIGEM, 0 },
  { "c_FALHA_ADDON_LIMITE", pc_c_FALHA_ADDON_LIMITE, 0 },
  { "c_EPG_PAIS", pc_c_EPG_PAIS, 0 },
  { "c_EPG_MEMORIA", pc_c_EPG_MEMORIA, 0 },
  { "c_GUIA_NOMES_LIMPOS", pc_c_GUIA_NOMES_LIMPOS, 0 },
  { "c_LIVETV_SUGERIR", pc_c_LIVETV_SUGERIR, 0 },
  { "c_LIVETV_AGRUPAR", pc_c_LIVETV_AGRUPAR, 0 },
  { "c_ESPORTES_SEM_SPOILER", pc_c_ESPORTES_SEM_SPOILER, 0 },
  { "c_LIVETV_FORMATO", pc_c_LIVETV_FORMATO, 0 },
  { "c_HERO_GENERO", pc_c_HERO_GENERO, 0 },
  { "c_HERO_ANO", pc_c_HERO_ANO, 0 },
  { "c_HERO_DURACAO", pc_c_HERO_DURACAO, 0 },
  { "c_HERO_NOTAS", pc_c_HERO_NOTAS, 0 },
  { "c_ROTULOS", pc_c_ROTULOS, 0 },
  { "c_NOME_ADDON", pc_c_NOME_ADDON, 0 },
  { "c_SUFIXO_TIPO", pc_c_SUFIXO_TIPO, 0 },
  { "c_COLECAO_EXIBICAO", pc_c_COLECAO_EXIBICAO, 0 },
  { "c_CW_PROXIMO", pc_c_CW_PROXIMO, 0 },
  { "c_PS_CONTINUAR", pc_c_PS_CONTINUAR, 0 },
  { "c_FONTE_UI", pc_c_FONTE_UI, 0 },
  { "c_ESCALA_TEXTO", pc_c_ESCALA_TEXTO, 0 },
  { "c_ANIM", pc_c_ANIM, 0 },
  { "c_ABERTURA", pc_c_ABERTURA, 0 },
  { "c_DESCANSO_ESTILO", pc_c_DESCANSO_ESTILO, 0 },
  { "c_DESCANSO_FONTE", pc_c_DESCANSO_FONTE, 0 },
  { "c_INTERFACE_MODO", pc_c_INTERFACE_MODO, 0 },
  { "c_DET_DATA_CHEIA", pc_c_DET_DATA_CHEIA, 0 },
  { "c_DET_ELENCO_VISTO", pc_c_DET_ELENCO_VISTO, 0 },
  { "c_DET_TOPO", pc_c_DET_TOPO, 0 },
  { "c_NT_EP", pc_c_NT_EP, 0 },
  { "c_TMDB_FICHA", pc_c_TMDB_FICHA, 0 },
  { "c_TMDB_DATAS", pc_c_TMDB_DATAS, 0 },
  { "c_TMDB_PROD", pc_c_TMDB_PROD, 0 },
  { "c_TMDB_REDES", pc_c_TMDB_REDES, 0 },
  { "c_DET_SO_CINEMETA", pc_c_DET_SO_CINEMETA, 0 },
  { "c_MENU_CARTAZ", pc_c_MENU_CARTAZ, 0 },
  { "c_CARTAO_ACAB", pc_c_CARTAO_ACAB, 0 },
  { "c_MURAL_TITULOS", pc_c_MURAL_TITULOS, 0 },
  { "c_ADDON_POSTER", pc_c_ADDON_POSTER, 0 },
  { "c_ADDON_FUNDO", pc_c_ADDON_FUNDO, 0 },
  { "c_ADDON_LOGO", pc_c_ADDON_LOGO, 0 },
  { "c_TRAILER_QUAL", pc_c_TRAILER_QUAL, 0 },
  { "c_TRAILER_FONTE", pc_c_TRAILER_FONTE, 0 },
  { "c_CONQ_DICAS", pc_c_CONQ_DICAS, 0 },
  { "c_CALIBRAR", pc_c_CALIBRAR, 0 },
  { "c_LUZ_FUNDO", pc_c_LUZ_FUNDO, 0 },
  { "c_TEXTO_BRILHO", pc_c_TEXTO_BRILHO, 0 },
  { "c_RESOLUCAO", pc_c_RESOLUCAO, 0 },
  { "c_VAITOCAR", pc_c_VAITOCAR, 0 },
  { "c_TRI_TRAVA", pc_c_TRI_TRAVA, 0 },
  { "c_URL_LISTA", pc_c_URL_LISTA, 0 },
  { "c_CAPITULOS", pc_c_CAPITULOS, 0 },
  { "c_PLAYER_EXTERNO", pc_c_PLAYER_EXTERNO, 0 },
  { "c_FONTE_OCULTAR_DV", pc_c_FONTE_OCULTAR_DV, 0 },
  { "c_FONTE_OCULTAR_AUDIO", pc_c_FONTE_OCULTAR_AUDIO, 0 },
  { "c_FONTE_OCULTAR_VIDEO", pc_c_FONTE_OCULTAR_VIDEO, 0 },
  { "revela", pc_revela, 0 },
};

// A cena propria de uma opcao: vale no lugar da peca do menu quando ela esta em foco.
static const struct { short op, peca; } CENAS[] = {
  { AJ_FONTE_PRAZO, 96 },
  { AJ_LINK_PRAZO, 97 },
  { AJ_MANTER_PRAZO, 98 },
  { AJ_P2P_PRAZO_META, 99 },
  { AJ_LIVETV_ESPERA, 100 },
  { AJ_PROXIMO_CONTAGEM, 101 },
  { AJ_HERO_TRAILER_ESPERA, 102 },
  { AJ_EXPANDIR_ATRASO, 103 },
  { AJ_ESMAECER, 104 },
  { AJ_RELOGIO_12H, 105 },
  { AJ_AUDIO_OFFSET, 106 },
  { AJ_LEG1_ATRASO, 107 },
  { AJ_LEG2_ATRASO, 108 },
  { AJ_SEEKR_AJUSTE, 109 },
  { AJ_LEG_ESTILO_LIGADO, 110 },
  { AJ_LEG1_OPACIDADE, 111 },
  { AJ_LEG2_OPACIDADE, 112 },
  { AJ_LEG1_FUNDO_OPAC, 113 },
  { AJ_LEG1_BORDA, 114 },
  { AJ_LEG2_BORDA, 115 },
  { AJ_LEG1_COR_BORDA, 116 },
  { AJ_LEG2_COR_BORDA, 117 },
  { AJ_LEG_CONTORNO_COR, 118 },
  { AJ_LEG1_ESPACO, 119 },
  { AJ_LEG2_POS, 120 },
  { AJ_LEG2_POSICAO, 121 },
  { AJ_LEG_ASS_PESO, 122 },
  { AJ_LEG_MOSTRAR, 123 },
  { AJ_LEG_SYNC_AUTO, 124 },
  { AJ_LEG_SYNC_AUDIO, 125 },
  { AJ_LEG_SYNC_AUDIO_MOVEL, 126 },
  { AJ_LEG_QUEIMAR, 127 },
  { AJ_AUD_LINGUA, 128 },
  { AJ_LEG_LINGUA, 129 },
  { AJ_LEG_LINGUA2, 130 },
  { AJ_FONTE_IDIOMA_AUDIO, 131 },
  { AJ_FOLHA_CLASSICA, 132 },
  { AJ_FONTE_CARGA_BRILHO, 133 },
  { AJ_DET_FONTE_ANTECIP, 134 },
  { AJ_FONTE_OUTROS, 135 },
  { AJ_SELOS_PACOTE, 136 },
  { AJ_ESTAT_TAMANHO, 137 },
  { AJ_SHOW_SKIP_RECAP, 138 },
  { AJ_SHOW_SKIP_CREDITS, 139 },
  { AJ_PROPORCAO_PADRAO, 140 },
  { AJ_HDR_UI, 141 },
  { AJ_DV_AUDIO, 142 },
  { AJ_EXT_AUDIO_AVISO, 143 },
  { AJ_EXT_AUDIO_GRANDE, 144 },
  { AJ_EXT_AUDIO_COPIAS, 145 },
  { AJ_EXT_AUDIO_ORDEM, 146 },
  { AJ_EXT_AUDIO_CACHE, 147 },
  { AJ_HDR10P_STRIP, 148 },
  { AJ_TUNNELING, 149 },
  { AJ_DV_MKV, 150 },
  { AJ_DV7, 151 },
  { AJ_DV7_MAPPING, 152 },
  { AJ_MP4_BD_TEST, 153 },
  { AJ_RETOMADA_MORNA, 154 },
  { AJ_CACHE_SEEK, 155 },
  { AJ_P2P_LIMITE, 156 },
  { AJ_BUFFER, 157 },
  { AJ_TEX_MB, 158 },
  { AJ_MINIATURA_RES, 159 },
  { AJ_BUFFER_NATIVE_CONNECTIONS, 160 },
  { AJ_BUFFER_CONVERSION_CONNECTIONS, 161 },
  { AJ_BUFFER_DADOS, 162 },
  { AJ_RAM_OVERLAY, 163 },
  { AJ_RAM_VERDE, 164 },
  { AJ_BUFFER_RAM_REDUZ, 165 },
  { AJ_PLAYER_ANIME, 166 },
  { AJ_P2P_DESTINO, 167 },
  { AJ_DIRECT_CACHE_USB, 168 },
  { AJ_DVR_SMB_ATIVO, 169 },
  { AJ_GUIA_FONTE, 170 },
  { AJ_ABRIR_TOCANDO, 171 },
  { AJ_GUIA_PREVIA_DESTACAR, 172 },
  { AJ_GUIA_ORDEM, 173 },
  { AJ_GUIA_DIAS, 174 },
  { AJ_TELA_INICIAL, 175 },
  { AJ_LIVETV_MODO, 176 },
  { AJ_LIVETV_PROXY, 177 },
  { AJ_XTREAM_CONEXOES, 178 },
  { AJ_LIVETV_RES, 179 },
  { AJ_LOG_REDE, 180 },
  { AJ_DIAGNOSTICS_QR, 181 },
  { AJ_ADDONS_PRINCIPAL, 182 },
  { AJ_AJUSTES_DO_PRINCIPAL, 183 },
  { AJ_BUSCA_NUVIO, 184 },
  { AJ_HOME_LAYOUT, 185 },
  { AJ_FUNDO_DIN, 186 },
  { AJ_FUNDO_DIN_COR, 187 },
  { AJ_HERO_SINOPSE_TAM, 188 },
  { AJ_HERO_TRANSICAO, 189 },
  { AJ_HERO_LISTA, 190 },
  { AJ_FIL_LIMITE, 191 },
  { AJ_ITENS_FILEIRA, 192 },
  { AJ_TITULO_FIL, 193 },
  { AJ_PALCO_FUNDO, 194 },
  { AJ_ABAS_ESTILO, 195 },
  { AJ_AMIGOS_ESTILO, 196 },
  { AJ_CW_ESTILO, 197 },
  { AJ_CW_ORDEM, 198 },
  { AJ_CW_OK, 199 },
  { AJ_CW_RETIDO_TAMBEM, 200 },
  { AJ_CW_FURTHEST, 201 },
  { AJ_CW_FONTE, 202 },
  { AJ_RAIL_BLUR, 203 },
  { AJ_MIC_BUSCA, 204 },
  { AJ_PS_FUNDO, 205 },
  { AJ_SELO_VISTO, 206 },
  { AJ_ARTE_TOM, 207 },
  { AJ_COR_LOGO, 208 },
  { AJ_FUNDO, 209 },
  { AJ_FUNDO_ACENTO, 210 },
  { AJ_FOCO_ESTILO, 211 },
  { AJ_VIDRO, 212 },
  { AJ_VIDRO_FOSCO, 213 },
  { AJ_VIDRO_QUALIDADE, 214 },
  { AJ_SUAVIZAR_DEGRADES, 215 },
  { AJ_TAMANHO_UI, 216 },
  { AJ_TAMANHO_AJUSTES, 217 },
  { AJ_LAYOUT_AJUSTES, 218 },
  { AJ_PAGINA_ESTILO, 219 },
  { AJ_DET_PROG_TRILHA, 220 },
  { AJ_LOGO_APP, 221 },
  { AJ_TECLADO_ANDROID, 222 },
  { AJ_DET_META_EXT, 223 },
  { AJ_HERO_ARTE_DIF, 224 },
  { AJ_HERO_FUNDO, 225 },
  { AJ_TRAILER_ZOOM_TPK, 226 },
  { AJ_TRAILER_ASPECTO, 227 },
  { AJ_FOCO_TRAILER, 228 },
  { AJ_PERFIL_PESQ, 229 },
  { AJ_LOGIN_CODIGO, 230 },
  { AJ_GPU_EFEITOS, 231 },
  { AJ_AMPLIAR_UI, 232 },
  { AJ_AMPLIACAO_ALGO, 233 },
  { AJ_AMPLIACAO_NITIDEZ, 234 },
  { AJ_QUALIDADE_IMG, 235 },
  { AJ_NAV_RAPIDA, 236 },
  { AJ_TV_HOME, 237 },
  { AJ_FAROL_AVISOS, 238 },
  { AJ_SENSE_SEGURAR_ILHA, 239 },
  { AJ_MEDIDOR, 240 },
  { AJ_QUALIDADE, 241 },
  { AJ_FONTE_HDR, 242 },
  { AJ_FONTE_PRIORIDADE, 243 },
  { AJ_FONTE_REPOR, 244 },
  { AJ_TAM_MAX, 245 },
  { AJ_TAM_MIN, 246 },
  { AJ_FONTE_ORDEM_USO, 247 },
  { AJ_FONTE_AUTO, 248 },
  { AJ_FONTE_ORDEM_ADDON, 249 },
  { AJ_FONTE_TOCAR_CONFERINDO, 250 },
  { AJ_FONTE_REGEX_MODELO, 251 },
  { AJ_FONTE_TEXTO, 252 },
  { AJ_SELOS_CORES, 253 },
  { AJ_SOURCE_BADGE_POSITION, 254 },
  { AJ_PLR_FORMATO, 255 },
  { AJ_PLR_FORMATO_POS, 256 },
  { AJ_PLR_CODEC, 257 },
  { AJ_ABERTURA_ADDON, 258 },
  { AJ_SAIDA_PLAYER, 259 },
  { AJ_BRILHO_PLAYER, 260 },
  { AJ_COR_PLAYER_VERMELHA, 261 },
  { AJ_COR_PLAYER_VERDE, 262 },
  { AJ_COR_PLAYER_AMARELA, 263 },
  { AJ_COR_PLAYER_AZUL, 264 },
  { AJ_COR_GUIA_VERMELHA, 265 },
  { AJ_COR_GUIA_VERDE, 266 },
  { AJ_COR_GUIA_AMARELA, 267 },
  { AJ_COR_GUIA_AZUL, 268 },
  { AJ_PREVIA_PROVEDOR, 269 },
  { AJ_DTS_AC3, 270 },
  { AJ_EXT_AUDIO_PASSO, 271 },
  { AJ_EXT_AUDIO_MODO, 272 },
  { AJ_CASA_AJUDAR, 273 },
  { AJ_IDIOMA, 274 },
  { AJ_AUD_LINGUA2, 275 },
  { AJ_TMDB_IDIOMA, 276 },
  { AJ_TRAILER_AUDIO, 277 },
  { AJ_LEG_FORCADA, 278 },
  { AJ_LEG_EVITAR_SDH, 279 },
  { AJ_LEG_TEMPORARIA, 280 },
  { AJ_ASS_MOTOR, 281 },
  { AJ_LEG2_FUNDO, 282 },
  { AJ_BUSCA_ORIGEM, 283 },
  { AJ_FALHA_ADDON_LIMITE, 284 },
  { AJ_EPG_PAIS, 285 },
  { AJ_EPG_MEMORIA, 286 },
  { AJ_GUIA_NOMES_LIMPOS, 287 },
  { AJ_LIVETV_SUGERIR, 288 },
  { AJ_LIVETV_AGRUPAR, 289 },
  { AJ_ESPORTES_SEM_SPOILER, 290 },
  { AJ_LIVETV_FORMATO, 291 },
  { AJ_HERO_GENERO, 292 },
  { AJ_HERO_ANO, 293 },
  { AJ_HERO_DURACAO, 294 },
  { AJ_HERO_NOTAS, 295 },
  { AJ_ROTULOS, 296 },
  { AJ_NOME_ADDON, 297 },
  { AJ_SUFIXO_TIPO, 298 },
  { AJ_COLECAO_EXIBICAO, 299 },
  { AJ_CW_PROXIMO, 300 },
  { AJ_PS_CONTINUAR, 301 },
  { AJ_FONTE_UI, 302 },
  { AJ_ESCALA_TEXTO, 303 },
  { AJ_ANIM, 304 },
  { AJ_ABERTURA, 305 },
  { AJ_DESCANSO_ESTILO, 306 },
  { AJ_DESCANSO_FONTE, 307 },
  { AJ_INTERFACE_MODO, 308 },
  { AJ_DET_DATA_CHEIA, 309 },
  { AJ_DET_ELENCO_VISTO, 310 },
  { AJ_DET_TOPO, 311 },
  { AJ_NT_EP, 312 },
  { AJ_TMDB_FICHA, 313 },
  { AJ_TMDB_DATAS, 314 },
  { AJ_TMDB_PROD, 315 },
  { AJ_TMDB_REDES, 316 },
  { AJ_DET_SO_CINEMETA, 317 },
  { AJ_MENU_CARTAZ, 318 },
  { AJ_CARTAO_ACAB, 319 },
  { AJ_MURAL_TITULOS, 320 },
  { AJ_ADDON_POSTER, 321 },
  { AJ_ADDON_FUNDO, 322 },
  { AJ_ADDON_LOGO, 323 },
  { AJ_TRAILER_QUAL, 324 },
  { AJ_TRAILER_FONTE, 325 },
  { AJ_CONQ_DICAS, 326 },
  { AJ_CALIBRAR, 327 },
  { AJ_LUZ_FUNDO, 328 },
  { AJ_TEXTO_BRILHO, 329 },
  { AJ_RESOLUCAO, 330 },
  { AJ_VAITOCAR, 331 },
  { PC_TRI_TRAVA, 332 },
  { AJ_URL_LISTA, 333 },
  { AJ_CAPITULOS, 334 },
  { AJ_PLAYER_EXTERNO, 335 },
  { AJ_FONTE_OCULTAR_DV, 336 },
  { AJ_FONTE_OCULTAR_AUDIO, 337 },
  { AJ_FONTE_OCULTAR_VIDEO, 338 },
};
static void em_fcache(void) {
  pcBorda(9.0f, 7.0f, 46.0f, 26.0f, 4.0f, PC_C(NV_C_GLASS_FG), 2.0f, 0.4f);
  pcArea("M34 10L24 22H31L29 31L40 18H33Z", PC_C(NV_C_ACCENT), 1.0f);
}
static void em_fres(void) {
  pcBorda(8.0f, 5.0f, 48.0f, 30.0f, 4.0f, PC_C(NV_C_GLASS_FG), 2.0f, 0.3f);
  pcBorda(14.0f, 14.0f, 30.0f, 21.0f, 4.0f, PC_C(NV_C_GLASS_FG), 2.0f, 0.55f);
  pcRet(20.0f, 23.0f, 18.0f, 12.0f, 2.5f, PC_C(NV_C_ACCENT), 1.0f);
}
static void em_fquali(void) {
  pcAnel(24.0f, 20.0f, 13.0f, PC_C(NV_C_GLASS_FG), 2.4f, 1.0f);
  pcDisco(24.0f, 20.0f, 4.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcArea("M46 10L48.400 16.600L55 19L48.400 21.400L46 28L43.600 21.400L37 19L43.600 16.600Z", PC_C(NV_C_ACCENT), 1.0f);
}
static void em_ftam(void) {
  pcRet(10.0f, 24.0f, 8.0f, 9.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcRet(22.0f, 17.0f, 8.0f, 16.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.7f);
  pcRet(34.0f, 8.0f, 8.0f, 25.0f, 2.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcTraco("M46 20H56", PC_C(NV_C_GLASS_FG), 2.0f, 0.8f);
}
static void em_fvis(void) {
  pcDisco(24.0f, 17.0f, 9.0f, PC_C(NV_C_AJ_PECA_F7C600), 0.9f);
  pcDisco(40.0f, 17.0f, 9.0f, PC_C(NV_C_PROFILE_5), 0.9f);
  pcDisco(32.0f, 27.0f, 9.0f, PC_C(NV_C_ACCENT), 0.9f);
}
static void em_fsom(void) {
  pcRet(10.0f, 17.0f, 3.0f, 6.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.8f);
  pcRet(15.0f, 13.5f, 3.0f, 13.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.8f);
  pcRet(20.0f, 9.0f, 3.0f, 22.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.8f);
  pcRet(25.0f, 12.5f, 3.0f, 15.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.8f);
  pcRet(30.0f, 6.0f, 3.0f, 28.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(35.0f, 11.0f, 3.0f, 18.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.8f);
  pcRet(40.0f, 8.0f, 3.0f, 24.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.8f);
  pcRet(45.0f, 14.5f, 3.0f, 11.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.8f);
  pcRet(50.0f, 17.5f, 3.0f, 5.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.8f);
}
static void em_fcanais(void) {
  pcRet(25.0f, 16.0f, 14.0f, 9.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(9.0f, 6.0f, 7.0f, 10.0f, 2.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(48.0f, 6.0f, 7.0f, 10.0f, 2.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(9.0f, 25.0f, 7.0f, 10.0f, 2.0f, PC_C(NV_C_ACCENT), 0.55f);
  pcRet(48.0f, 25.0f, 7.0f, 10.0f, 2.0f, PC_C(NV_C_ACCENT), 0.55f);
  pcRet(28.0f, 32.0f, 8.0f, 4.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.5f);
}
static void em_fcodec(void) {
  pcTraco("M8 8H20M8 20H20M8 32H20", PC_C(NV_C_GLASS_FG), 2.0f, 0.55f);
  pcRet(26.0f, 6.0f, 12.0f, 28.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.95f);
  pcTraco("M44 20H56M52 16L56 20L52 24", PC_C(NV_C_ACCENT), 2.0f, 1.0f);
}
static void em_flingua(void) {
  pcRet(8.0f, 6.0f, 26.0f, 18.0f, 5.0f, PC_C(NV_C_GLASS_FG), 0.95f);
  pcArea("M14 23V30L21 23Z", PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(31.0f, 15.0f, 25.0f, 17.0f, 5.0f, PC_C(NV_C_GLASS_FG), 0.62f);
  pcArea("M50 31V37L43 31Z", PC_C(NV_C_ACCENT), 1.0f);
}
static void em_fgrupo(void) {
  pcDisco(20.0f, 14.0f, 5.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(11.0f, 22.0f, 18.0f, 11.0f, 5.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcDisco(44.0f, 14.0f, 5.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(35.0f, 22.0f, 18.0f, 11.0f, 5.0f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcTraco("M33 32L56 9", PC_C(NV_C_ACCENT), 2.4f, 1.0f);
}
static void em_imagemsom(void) {
  pcBorda(14.0f, 4.0f, 36.0f, 22.0f, 4.0f, PC_C(NV_C_GLASS_FG), 2.0f, 1.0f);
  pcRet(17.0f, 33.0f, 2.4f, 3.0f, 1.2f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(21.6f, 31.0f, 2.4f, 7.0f, 1.2f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(26.2f, 29.0f, 2.4f, 11.0f, 1.2f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(30.8f, 31.0f, 2.4f, 7.0f, 1.2f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(35.4f, 30.0f, 2.4f, 9.0f, 1.2f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(40.0f, 32.0f, 2.4f, 5.0f, 1.2f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(44.6f, 33.0f, 2.4f, 3.0f, 1.2f, PC_C(NV_C_ACCENT), 1.0f);
}
static void em_regras(void) {
  pcRet(12.0f, 6.0f, 40.0f, 6.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.3f);
  pcRet(12.0f, 17.0f, 40.0f, 6.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(12.0f, 28.0f, 40.0f, 6.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.3f);
  pcTraco("M43 20L45.500 22L49 18", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
}
static void em_repetir(void) {
  pcRet(8.0f, 20.0f, 18.0f, 12.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcRet(38.0f, 20.0f, 18.0f, 12.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTraco("M17 15C22 5 42 5 47 14", PC_C(NV_C_ACCENT), 2.0f, 1.0f);
  pcTraco("M42 11L47 15L50 9", PC_C(NV_C_ACCENT), 2.0f, 1.0f);
}
static void em_buscarfonte(void) {
  pcDisco(12.0f, 9.0f, 4.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcDisco(12.0f, 20.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.6f);
  pcDisco(12.0f, 31.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcTraco("M18 9C32 9 30 20 42 20M18 20H42M18 31C32 31 30 20 42 20", PC_C(NV_C_GLASS_FG), 2.0f, 0.5f);
  pcArea("M44 13L55 20L44 27Z", PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_regex(void) {
  pcRet(10.0f, 8.0f, 44.0f, 4.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.3f);
  pcRet(10.0f, 18.0f, 12.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.3f);
  pcRet(24.0f, 17.0f, 18.0f, 7.0f, 2.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(44.0f, 18.0f, 10.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.3f);
  pcRet(10.0f, 29.0f, 30.0f, 4.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.3f);
}
static void em_rapido(void) {
  pcRet(8.0f, 9.0f, 20.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(14.0f, 18.0f, 20.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.65f);
  pcRet(20.0f, 27.0f, 20.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcTraco("M46 6V34", PC_C(NV_C_ACCENT), 2.0f, 1.0f);
}
static void em_esconder(void) {
  pcRet(12.0f, 6.0f, 40.0f, 6.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(12.0f, 17.0f, 40.0f, 6.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcTraco("M10 20H54", PC_C(NV_C_GLASS_FG), 2.0f, 0.9f);
  pcRet(12.0f, 28.0f, 40.0f, 6.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcTraco("M10 31H54", PC_C(NV_C_GLASS_FG), 2.0f, 0.9f);
}
static void em_cartaofonte(void) {
  pcBorda(8.0f, 7.0f, 48.0f, 26.0f, 4.0f, PC_C(NV_C_GLASS_FG), 2.0f, 0.45f);
  pcRet(14.0f, 13.0f, 24.0f, 4.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(14.0f, 23.0f, 9.0f, 4.0f, 1.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(26.0f, 23.0f, 9.0f, 4.0f, 1.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(38.0f, 23.0f, 9.0f, 4.0f, 1.0f, PC_C(NV_C_ACCENT), 1.0f);
}
static void em_pausa(void) {
  pcBorda(12.0f, 4.0f, 40.0f, 25.0f, 4.0f, PC_C(NV_C_GLASS_FG), 2.0f, 0.45f);
  pcRet(27.0f, 11.0f, 3.5f, 11.0f, 1.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(33.5f, 11.0f, 3.5f, 11.0f, 1.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(12.0f, 34.0f, 40.0f, 2.5f, 1.0f, PC_C(NV_C_GLASS_FG), 0.3f);
  pcRet(12.0f, 34.0f, 18.0f, 2.5f, 1.0f, PC_C(NV_C_ACCENT), 1.0f);
}
static void em_pular(void) {
  pcRet(8.0f, 24.0f, 48.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(16.0f, 24.0f, 16.0f, 4.0f, 2.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcTraco("M16 18C20 9 28 9 32 17", PC_C(NV_C_GLASS_FG), 2.0f, 1.0f);
  pcTraco("M27.500 14L32 18L34.500 12", PC_C(NV_C_GLASS_FG), 2.0f, 1.0f);
}
static void em_cenas(void) {
  pcRet(8.0f, 26.0f, 48.0f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.3f);
  pcRet(8.0f, 26.0f, 30.0f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcArea("M33 6H43V20L38 16L33 20Z", PC_C(NV_C_ACCENT), 1.0f);
}
static void em_abertura(void) {
  pcBorda(12.0f, 5.0f, 40.0f, 26.0f, 4.0f, PC_C(NV_C_GLASS_FG), 2.0f, 0.45f);
  pcAnel(32.0f, 18.0f, 6.0f, PC_C(NV_C_GLASS_FG), 2.0f, 0.25f);
  pcTraco("M32 12A6 6 0 0 1 38 18", PC_C(NV_C_GLASS_FG), 2.0f, 1.0f);
}
static void em_fim(void) {
  pcRet(8.0f, 8.0f, 12.0f, 3.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(8.0f, 15.0f, 16.0f, 3.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(8.0f, 22.0f, 10.0f, 3.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(8.0f, 29.0f, 14.0f, 3.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcBorda(30.0f, 10.0f, 26.0f, 18.0f, 4.0f, PC_C(NV_C_GLASS_FG), 2.0f, 1.0f);
  pcArea("M40 14L47 19L40 24Z", PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_teclasplayer(void) {
  pcRet(9.0f, 15.0f, 10.0f, 10.0f, 5.0f, PC_C(NV_C_PRESSURE_CRIT), 1.0f);
  pcRet(21.0f, 15.0f, 10.0f, 10.0f, 5.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  pcRet(33.0f, 15.0f, 10.0f, 10.0f, 5.0f, PC_C(NV_C_GOLD), 1.0f);
  pcRet(45.0f, 15.0f, 10.0f, 10.0f, 5.0f, PC_C(NV_C_PROFILE_5), 1.0f);
}
static void em_miniaturas(void) {
  pcBorda(20.0f, 4.0f, 24.0f, 16.0f, 4.0f, PC_C(NV_C_GLASS_FG), 2.0f, 1.0f);
  pcRet(8.0f, 28.0f, 48.0f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.3f);
  pcRet(8.0f, 28.0f, 24.0f, 3.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  pcDisco(32.0f, 29.5f, 4.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_openseek(void) {
  pcBorda(6.0f, 12.0f, 22.0f, 15.0f, 4.0f, PC_C(NV_C_GLASS_FG), 2.0f, 1.0f);
  pcRet(42.0f, 7.0f, 16.0f, 7.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.9f);
  pcRet(42.0f, 17.0f, 16.0f, 7.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.6f);
  pcRet(42.0f, 27.0f, 16.0f, 7.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcTraco("M30 20H39", PC_C(NV_C_ACCENT), 2.0f, 1.0f);
}
static void em_acertar(void) {
  pcTraco("M10 12V28M21 16V24M43 16V24M54 12V28", PC_C(NV_C_GLASS_FG), 2.0f, 0.45f);
  pcTraco("M10 20H54", PC_C(NV_C_GLASS_FG), 2.0f, 0.45f);
  pcDisco(32.0f, 20.0f, 5.0f, PC_C(NV_C_ACCENT), 1.0f);
}
static void em_somtv(void) {
  pcRet(24.0f, 5.0f, 16.0f, 3.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcDisco(12.0f, 10.0f, 4.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcDisco(52.0f, 10.0f, 4.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcDisco(12.0f, 30.0f, 4.0f, PC_C(NV_C_ACCENT), 0.6f);
  pcDisco(52.0f, 30.0f, 4.0f, PC_C(NV_C_ACCENT), 0.6f);
  pcRet(24.0f, 20.0f, 16.0f, 9.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.9f);
}
static void em_outroaudio(void) {
  pcRet(9.0f, 6.0f, 10.0f, 9.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcRet(21.0f, 6.0f, 10.0f, 9.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcRet(33.0f, 6.0f, 10.0f, 9.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcRet(45.0f, 6.0f, 10.0f, 9.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcRet(10.0f, 25.0f, 2.6f, 4.0f, 1.3f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(14.7f, 22.5f, 2.6f, 9.0f, 1.3f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(19.4f, 20.0f, 2.6f, 14.0f, 1.3f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(24.1f, 23.5f, 2.6f, 7.0f, 1.3f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(28.8f, 21.0f, 2.6f, 12.0f, 1.3f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(33.5f, 19.0f, 2.6f, 16.0f, 1.3f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(38.2f, 23.0f, 2.6f, 8.0f, 1.3f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(42.9f, 20.5f, 2.6f, 13.0f, 1.3f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(47.6f, 24.0f, 2.6f, 6.0f, 1.3f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(52.3f, 25.5f, 2.6f, 3.0f, 1.3f, PC_C(NV_C_ACCENT), 1.0f);
}
static void em_imagemtv(void) {
  pcBorda(10.0f, 6.0f, 44.0f, 27.0f, 4.0f, PC_C(NV_C_GLASS_FG), 2.0f, 0.5f);
  pcRet(11.0f, 7.0f, 21.0f, 25.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.22f);
  pcRet(32.0f, 7.0f, 21.0f, 25.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.85f);
}
static void em_memoria(void) {
  pcRet(11.0f, 6.0f, 8.5f, 7.5f, 2.0f, PC_C(NV_C_GLASS_FG), 0.8f);
  pcRet(22.0f, 6.0f, 8.5f, 7.5f, 2.0f, PC_C(NV_C_GLASS_FG), 0.8f);
  pcRet(33.0f, 6.0f, 8.5f, 7.5f, 2.0f, PC_C(NV_C_GLASS_FG), 0.8f);
  pcRet(44.0f, 6.0f, 8.5f, 7.5f, 2.0f, PC_C(NV_C_GLASS_FG), 0.8f);
  pcRet(11.0f, 16.0f, 8.5f, 7.5f, 2.0f, PC_C(NV_C_GLASS_FG), 0.8f);
  pcRet(22.0f, 16.0f, 8.5f, 7.5f, 2.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(33.0f, 16.0f, 8.5f, 7.5f, 2.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(44.0f, 16.0f, 8.5f, 7.5f, 2.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(11.0f, 26.0f, 8.5f, 7.5f, 2.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(22.0f, 26.0f, 8.5f, 7.5f, 2.0f, PC_C(NV_C_GLASS_FG), 0.18f);
  pcRet(33.0f, 26.0f, 8.5f, 7.5f, 2.0f, PC_C(NV_C_GLASS_FG), 0.18f);
  pcRet(44.0f, 26.0f, 8.5f, 7.5f, 2.0f, PC_C(NV_C_GLASS_FG), 0.18f);
}
static void em_outroplayer(void) {
  pcBorda(7.0f, 11.0f, 20.0f, 16.0f, 4.0f, PC_C(NV_C_GLASS_FG), 2.0f, 0.5f);
  pcTraco("M31 19H39M36 15.500L39.500 19L36 22.500", PC_C(NV_C_GLASS_FG), 2.0f, 1.0f);
  pcArea("M45 11L57 19L45 27Z", PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_p2p(void) {
  pcTraco("M12 18L32 5L52 18V35H12Z", PC_C(NV_C_GLASS_FG), 2.0f, 0.6f);
  pcDisco(22.0f, 25.0f, 3.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcDisco(42.0f, 25.0f, 3.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTraco("M26 25H38", PC_C(NV_C_ACCENT), 2.0f, 1.0f);
}
static void em_idiomas(void) {
  pcRet(10.0f, 6.0f, 44.0f, 7.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(10.0f, 17.0f, 34.0f, 7.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcRet(10.0f, 28.0f, 24.0f, 7.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.28f);
}
static void em_legauto(void) {
  pcBorda(10.0f, 5.0f, 44.0f, 29.0f, 4.0f, PC_C(NV_C_GLASS_FG), 2.0f, 0.45f);
  pcRet(17.0f, 22.0f, 30.0f, 3.5f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(22.0f, 28.0f, 20.0f, 3.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.55f);
}
static void em_sincronia(void) {
  pcRet(10.0f, 11.5f, 2.8f, 3.0f, 1.4f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(15.0f, 8.5f, 2.8f, 9.0f, 1.4f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(20.0f, 6.0f, 2.8f, 14.0f, 1.4f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(25.0f, 8.0f, 2.8f, 10.0f, 1.4f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(30.0f, 11.0f, 2.8f, 4.0f, 1.4f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(35.0f, 11.5f, 2.8f, 3.0f, 1.4f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(40.0f, 7.5f, 2.8f, 11.0f, 1.4f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(45.0f, 5.5f, 2.8f, 15.0f, 1.4f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(50.0f, 9.0f, 2.8f, 8.0f, 1.4f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(14.0f, 27.0f, 17.0f, 6.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(38.0f, 27.0f, 16.0f, 6.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_leg1(void) {
  pcTexto(8.0f, 3.0f, 24.0f, "A", 30.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcTexto(34.0f, 14.0f, 18.0f, "a", 20.0f, PC_C(NV_C_GLASS_FG), 0.55f, 700, 1, NULL);
  pcRet(10.0f, 35.0f, 44.0f, 2.5f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
}
static void em_leg2(void) {
  pcBorda(10.0f, 4.0f, 44.0f, 31.0f, 4.0f, PC_C(NV_C_GLASS_FG), 2.0f, 0.45f);
  pcRet(18.0f, 9.0f, 28.0f, 3.5f, 2.5f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcRet(16.0f, 27.0f, 32.0f, 4.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_addons(void) {
  pcRet(12.0f, 5.0f, 16.0f, 13.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(32.0f, 5.0f, 16.0f, 13.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcRet(12.0f, 22.0f, 16.0f, 13.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcBorda(33.0f, 23.0f, 14.0f, 11.0f, 2.5f, PC_C(NV_C_GLASS_FG), 2.0f, 0.5f);
}
static void em_falha(void) {
  pcDisco(12.0f, 20.0f, 5.5f, PC_C(NV_C_PRESSURE_CRIT), 1.0f);
  pcTraco("M10 18L14 22M14 18L10 22", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
  pcTraco("M21 20H42", PC_C(NV_C_GLASS_FG), 2.0f, 0.45f);
  pcDisco(50.0f, 20.0f, 6.5f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  pcTraco("M47 20L49.500 22.500L53.500 17.500", PC_C(NV_C_AJ_FOCO_TINTA), 2.0f, 1.0f);
}
static void em_debrid(void) {
  pcAnel(20.0f, 20.0f, 8.0f, PC_C(NV_C_GLASS_FG), 3.2f, 1.0f);
  pcTraco("M28 20H52M46 20V26M52 20V25", PC_C(NV_C_GLASS_FG), 3.2f, 1.0f);
}
static void em_servidores(void) {
  pcDisco(14.0f, 11.0f, 5.0f, PC_C(NV_C_AJ_MARCA_JELLYFIN), 1.0f);
  pcDisco(32.0f, 11.0f, 5.0f, PC_C(NV_C_AJ_MARCA_EMBY), 1.0f);
  pcDisco(50.0f, 11.0f, 5.0f, PC_C(NV_C_AJ_PECA_F7C600), 1.0f);
  pcTraco("M14 18C14 26 32 22 32 28M32 18V28M50 18C50 26 32 22 32 28", PC_C(NV_C_GLASS_FG), 2.0f, 0.45f);
  pcRet(24.0f, 30.0f, 16.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_contatv(void) {
  pcRet(10.0f, 7.0f, 44.0f, 11.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcDisco(17.0f, 12.5f, 3.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(10.0f, 22.0f, 44.0f, 11.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.3f);
  pcDisco(17.0f, 27.5f, 3.0f, PC_C(NV_C_GLASS_FG), 0.6f);
}
static void em_xtream(void) {
  pcRet(10.0f, 6.0f, 28.0f, 6.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(10.0f, 17.0f, 44.0f, 6.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(10.0f, 28.0f, 44.0f, 6.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
}
static void em_stalker(void) {
  pcTraco("M20 32L32 14L44 32", PC_C(NV_C_GLASS_FG), 2.0f, 0.6f);
  pcDisco(32.0f, 12.0f, 4.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTraco("M22 5A14 14 0 0 0 22 19M42 5A14 14 0 0 1 42 19", PC_C(NV_C_GLASS_FG), 2.0f, 0.8f);
}
static void em_m3u(void) {
  pcDisco(14.0f, 9.0f, 2.6f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(21.0f, 7.0f, 32.0f, 4.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(14.0f, 20.0f, 2.6f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(21.0f, 18.0f, 24.0f, 4.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcDisco(14.0f, 31.0f, 2.6f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(21.0f, 29.0f, 28.0f, 4.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.55f);
}
static void em_programacao(void) {
  pcRet(8.0f, 6.0f, 8.0f, 7.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(18.0f, 6.0f, 22.0f, 7.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.3f);
  pcRet(42.0f, 6.0f, 14.0f, 7.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.3f);
  pcRet(8.0f, 16.0f, 8.0f, 7.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(18.0f, 16.0f, 14.0f, 7.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(34.0f, 16.0f, 22.0f, 7.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.3f);
  pcRet(8.0f, 26.0f, 8.0f, 7.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(18.0f, 26.0f, 26.0f, 7.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.3f);
  pcRet(46.0f, 26.0f, 10.0f, 7.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.3f);
}
static void em_guia(void) {
  pcRet(8.0f, 5.0f, 20.0f, 13.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(32.0f, 6.0f, 20.0f, 3.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.6f);
  pcRet(32.0f, 12.0f, 13.0f, 3.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(8.0f, 22.0f, 48.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcRet(8.0f, 30.0f, 48.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.22f);
}
static void em_esportes(void) {
  pcDisco(15.0f, 20.0f, 7.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcDisco(49.0f, 20.0f, 7.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcDisco(32.0f, 15.0f, 2.2f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcDisco(32.0f, 25.0f, 2.2f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_teclasguia(void) {
  pcRet(8.0f, 6.0f, 48.0f, 4.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(8.0f, 13.0f, 48.0f, 4.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.22f);
  pcRet(11.0f, 24.0f, 8.0f, 8.0f, 4.0f, PC_C(NV_C_PRESSURE_CRIT), 1.0f);
  pcRet(22.5f, 24.0f, 8.0f, 8.0f, 4.0f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  pcRet(34.0f, 24.0f, 8.0f, 8.0f, 4.0f, PC_C(NV_C_GOLD), 1.0f);
  pcRet(45.5f, 24.0f, 8.0f, 8.0f, 4.0f, PC_C(NV_C_PROFILE_5), 1.0f);
}
static void em_armusos(void) {
  pcRet(8.0f, 8.0f, 16.0f, 7.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(8.0f, 25.0f, 16.0f, 7.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcRet(40.0f, 16.0f, 16.0f, 8.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTraco("M25 11.500C33 11.500 31 20 39 20", PC_C(NV_C_ACCENT), 2.0f, 1.0f);
  pcTraco("M25 28.500C33 28.500 31 20 39 20", PC_C(NV_C_GLASS_FG), 2.0f, 0.45f);
}
static void em_armliberar(void) {
  pcRet(10.0f, 9.0f, 44.0f, 9.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(10.0f, 9.0f, 18.0f, 9.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(10.0f, 23.0f, 44.0f, 9.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcTraco("M44 24L52 31M52 24L44 31", PC_C(NV_C_ACCENT), 2.0f, 1.0f);
}
static void em_armazenamento(void) {
  pcRet(10.0f, 9.0f, 44.0f, 9.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(10.0f, 9.0f, 26.0f, 9.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(10.0f, 23.0f, 44.0f, 9.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(10.0f, 23.0f, 12.0f, 9.0f, 2.5f, PC_C(NV_C_ACCENT), 1.0f);
}
static void em_gravacao(void) {
  pcBorda(7.0f, 10.0f, 22.0f, 16.0f, 4.0f, PC_C(NV_C_GLASS_FG), 2.0f, 0.6f);
  pcDisco(18.0f, 18.0f, 3.5f, PC_C(NV_C_ACCENT), 1.0f);
  pcTraco("M33 18H41M38 14.500L41.500 18L38 21.500", PC_C(NV_C_GLASS_FG), 2.0f, 1.0f);
  pcRet(45.0f, 10.0f, 13.0f, 17.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.85f);
}
static void em_gravrede(void) {
  pcDisco(16.0f, 20.0f, 7.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTraco("M27 20H37", PC_C(NV_C_ACCENT), 2.0f, 1.0f);
  pcRet(42.0f, 8.0f, 14.0f, 10.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.9f);
  pcRet(42.0f, 22.0f, 14.0f, 10.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.5f);
}
static void em_tailnet(void) {
  pcBorda(6.0f, 12.0f, 18.0f, 13.0f, 4.0f, PC_C(NV_C_GLASS_FG), 2.0f, 1.0f);
  pcTraco("M27 19C32 9 38 9 42 17", PC_C(NV_C_ACCENT), 2.0f, 1.0f);
  pcDisco(27.0f, 19.0f, 2.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcTraco("M41 22L50 13L59 22M44 20V31H56V20", PC_C(NV_C_GLASS_FG), 2.4f, 1.0f);
}
static void em_equipamentos(void) {
  pcBorda(7.0f, 10.0f, 20.0f, 14.0f, 4.0f, PC_C(NV_C_GLASS_FG), 2.0f, 1.0f);
  pcTraco("M30 17H39", PC_C(NV_C_ACCENT), 2.0f, 1.0f);
  pcRet(42.0f, 9.0f, 15.0f, 22.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.9f);
  pcDisco(49.5f, 24.0f, 4.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.75f);
  pcDisco(49.5f, 14.0f, 2.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.75f);
}
static void em_canal(void) {
  pcTraco("M12 20H52", PC_C(NV_C_GLASS_FG), 2.0f, 0.35f);
  pcDisco(12.0f, 20.0f, 4.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcDisco(25.3f, 20.0f, 4.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcDisco(38.6f, 20.0f, 4.5f, PC_C(NV_C_ACCENT), 1.0f);
  pcAnel(52.0f, 20.0f, 4.0f, PC_C(NV_C_GLASS_FG), 1.8f, 0.5f);
}
static void em_layout(void) {
  pcRet(8.0f, 5.0f, 48.0f, 17.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(8.0f, 26.0f, 10.5f, 9.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcRet(20.5f, 26.0f, 10.5f, 9.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcRet(33.0f, 26.0f, 10.5f, 9.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcRet(45.5f, 26.0f, 10.5f, 9.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.4f);
}
static void em_destaque(void) {
  pcRet(8.0f, 5.0f, 48.0f, 24.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.28f);
  pcRet(13.0f, 13.0f, 20.0f, 4.5f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(13.0f, 21.0f, 14.0f, 3.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.6f);
  pcDisco(28.0f, 34.5f, 1.6f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcDisco(33.0f, 34.5f, 1.6f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcDisco(38.0f, 34.5f, 1.6f, PC_C(NV_C_GLASS_FG), 0.4f);
}
static void em_dadosdestaque(void) {
  pcRet(9.0f, 7.0f, 28.0f, 6.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(9.0f, 18.0f, 10.0f, 3.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.7f);
  pcRet(22.0f, 18.0f, 10.0f, 3.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.7f);
  pcRet(35.0f, 18.0f, 10.0f, 3.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.7f);
  pcRet(9.0f, 26.0f, 44.0f, 2.5f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(9.0f, 31.5f, 36.0f, 2.5f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
}
static void em_fileiras(void) {
  pcRet(9.0f, 5.0f, 7.5f, 8.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(18.5f, 5.0f, 7.5f, 8.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(28.0f, 5.0f, 7.5f, 8.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(37.5f, 5.0f, 7.5f, 8.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(47.0f, 5.0f, 7.5f, 8.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(9.0f, 16.0f, 7.5f, 8.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(18.5f, 16.0f, 7.5f, 8.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(28.0f, 16.0f, 7.5f, 8.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(37.5f, 16.0f, 7.5f, 8.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(47.0f, 16.0f, 7.5f, 8.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(9.0f, 27.0f, 7.5f, 8.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(18.5f, 27.0f, 7.5f, 8.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(28.0f, 27.0f, 7.5f, 8.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(37.5f, 27.0f, 7.5f, 8.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(47.0f, 27.0f, 7.5f, 8.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
}
static void em_oqueentra(void) {
  pcRet(9.0f, 8.0f, 13.0f, 20.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(26.0f, 8.0f, 13.0f, 20.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcBorda(44.0f, 9.0f, 12.0f, 18.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.8f, 0.4f);
  pcTraco("M43 28L57 8", PC_C(NV_C_GLASS_FG), 2.0f, 0.6f);
}
static void em_nocartaz(void) {
  pcRet(20.0f, 4.0f, 22.0f, 27.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(23.0f, 7.0f, 9.0f, 4.5f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(20.0f, 34.0f, 22.0f, 2.8f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_colecoes(void) {
  pcRet(20.0f, 5.0f, 24.0f, 4.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.3f);
  pcRet(16.0f, 11.0f, 32.0f, 4.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcRet(12.0f, 17.0f, 40.0f, 18.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_continuar(void) {
  pcRet(8.0f, 6.0f, 22.0f, 15.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(8.0f, 24.0f, 22.0f, 2.6f, 1.3f, PC_C(NV_C_GLASS_FG), 0.3f);
  pcRet(8.0f, 24.0f, 13.0f, 2.6f, 1.3f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(35.0f, 6.0f, 22.0f, 15.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcRet(35.0f, 24.0f, 22.0f, 2.6f, 1.3f, PC_C(NV_C_GLASS_FG), 0.3f);
}
static void em_regrascw(void) {
  pcRet(8.0f, 18.0f, 48.0f, 5.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(14.0f, 18.0f, 32.0f, 5.0f, 2.5f, PC_C(NV_C_ACCENT), 1.0f);
  pcTraco("M14 12V29M46 12V29", PC_C(NV_C_GLASS_FG), 2.0f, 1.0f);
}
static void em_barra(void) {
  pcBorda(9.0f, 4.0f, 46.0f, 31.0f, 4.0f, PC_C(NV_C_GLASS_FG), 2.0f, 0.4f);
  pcRet(10.0f, 5.0f, 11.0f, 29.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.9f);
  pcRet(26.0f, 10.0f, 22.0f, 3.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(26.0f, 17.0f, 16.0f, 3.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
}
static void em_atalhos(void) {
  pcRet(13.0f, 6.0f, 5.0f, 5.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(23.0f, 7.0f, 24.0f, 3.2f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(13.0f, 14.0f, 5.0f, 5.0f, 1.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(23.0f, 15.0f, 30.0f, 3.2f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(13.0f, 22.0f, 5.0f, 5.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(23.0f, 23.0f, 20.0f, 3.2f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(13.0f, 30.0f, 5.0f, 5.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(23.0f, 31.0f, 27.0f, 3.2f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
}
static void em_perfis(void) {
  pcDisco(14.0f, 20.0f, 8.0f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcDisco(32.0f, 20.0f, 8.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcDisco(50.0f, 20.0f, 8.0f, PC_C(NV_C_GLASS_FG), 0.45f);
}
static void em_cores(void) {
  pcDisco(10.0f, 20.0f, 4.6f, PC_C(NV_C_AJ_PECA_C8A24B), 1.0f);
  pcDisco(21.0f, 20.0f, 4.6f, PC_C(NV_C_ACCENT), 1.0f);
  pcDisco(32.0f, 20.0f, 4.6f, PC_C(NV_C_AJ_PECA_1276CE), 1.0f);
  pcDisco(43.0f, 20.0f, 4.6f, PC_C(NV_C_AJ_PECA_9B54C8), 1.0f);
  pcDisco(54.0f, 20.0f, 4.6f, PC_C(NV_C_AJ_PECA_218649), 1.0f);
}
static void em_texto(void) {
  pcTexto(6.0f, 2.0f, 34.0f, "A", 34.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcTexto(35.0f, 11.0f, 20.0f, "A", 20.0f, PC_C(NV_C_GLASS_FG), 0.5f, 700, 1, NULL);
}
static void em_movimento(void) {
  pcRet(8.0f, 14.0f, 12.0f, 12.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.12f);
  pcRet(18.0f, 14.0f, 12.0f, 12.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(28.0f, 14.0f, 12.0f, 12.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(40.0f, 14.0f, 14.0f, 12.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_estilopagina(void) {
  pcRet(8.0f, 5.0f, 48.0f, 14.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.9f);
  pcRet(8.0f, 23.0f, 14.0f, 9.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.6f);
  pcRet(25.0f, 23.0f, 14.0f, 9.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(42.0f, 23.0f, 14.0f, 9.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.25f);
}
static void em_logo(void) {
  pcRet(8.0f, 13.0f, 12.0f, 14.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(24.0f, 10.0f, 16.0f, 20.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcRet(44.0f, 6.0f, 12.0f, 28.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_descanso(void) {
  pcArea("M36 7A13 13 0 1 0 45 25A11 11 0 0 1 36 7Z", PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_modo(void) {
  pcBorda(7.0f, 8.0f, 32.0f, 21.0f, 4.0f, PC_C(NV_C_GLASS_FG), 2.0f, 1.0f);
  pcBorda(45.0f, 7.0f, 12.0f, 24.0f, 3.0f, PC_C(NV_C_GLASS_FG), 2.0f, 0.7f);
}
static void em_pagtitulo(void) {
  pcRet(8.0f, 5.0f, 48.0f, 12.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.9f);
  pcRet(8.0f, 21.0f, 26.0f, 3.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.6f);
  pcRet(8.0f, 27.0f, 18.0f, 3.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcDisco(48.0f, 28.0f, 6.0f, PC_C(NV_C_ACCENT), 1.0f);
}
static void em_notas(void) {
  pcArea("M20 6l3.800 8 8.700 1.200-6.300 6 1.600 8.700-7.800-4.200-7.800 4.200 1.600-8.700-6.300-6 8.700-1.200Z", PC_C(NV_C_ACCENT), 1.0f);
  pcRet(38.0f, 13.0f, 18.0f, 4.5f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(38.0f, 22.0f, 12.0f, 3.5f, 2.5f, PC_C(NV_C_GLASS_FG), 0.45f);
}
static void em_ordemnotas(void) {
  pcRet(10.0f, 23.0f, 12.0f, 11.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(26.0f, 6.0f, 12.0f, 28.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(42.0f, 15.0f, 12.0f, 19.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.6f);
}
static void em_mdblist(void) {
  pcTraco("M32 20L12 8M32 20L12 32M32 20L52 8M32 20L52 32", PC_C(NV_C_GLASS_FG), 2.0f, 0.4f);
  pcDisco(32.0f, 20.0f, 7.0f, PC_C(NV_C_AJ_PECA_4284CA), 1.0f);
  pcDisco(12.0f, 8.0f, 3.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcDisco(12.0f, 32.0f, 3.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcDisco(52.0f, 8.0f, 3.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcDisco(52.0f, 32.0f, 3.5f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_dados(void) {
  pcRet(8.0f, 6.0f, 20.0f, 28.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcRet(33.0f, 7.0f, 23.0f, 4.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(33.0f, 15.0f, 18.0f, 3.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcRet(33.0f, 21.0f, 23.0f, 3.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(33.0f, 27.0f, 14.0f, 3.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
}
static void em_dadosextra(void) {
  pcRet(8.0f, 6.0f, 14.0f, 9.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(25.0f, 6.0f, 14.0f, 9.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcRet(42.0f, 6.0f, 14.0f, 9.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcRet(8.0f, 20.0f, 10.5f, 15.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcRet(20.5f, 20.0f, 10.5f, 15.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcRet(33.0f, 20.0f, 10.5f, 15.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcRet(45.5f, 20.0f, 10.5f, 15.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.4f);
}
static void em_cartazfoco(void) {
  pcRet(6.0f, 11.0f, 11.0f, 18.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.3f);
  pcRet(21.0f, 5.0f, 22.0f, 30.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(47.0f, 11.0f, 11.0f, 18.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.3f);
}
static void em_forma(void) {
  pcBorda(20.0f, 4.0f, 24.0f, 26.0f, 7.0f, PC_C(NV_C_GLASS_FG), 2.2f, 1.0f);
  pcTraco("M20 35.500H44M20 33V38M44 33V38", PC_C(NV_C_ACCENT), 1.6f, 1.0f);
}
static void em_camadas(void) {
  pcArea("M32 4L52 13L32 22L12 13Z", PC_C(NV_C_GLASS_FG), 1.0f);
  pcTraco("M12 20L32 29L52 20", PC_C(NV_C_GLASS_FG), 2.0f, 0.7f);
  pcTraco("M12 27L32 36L52 27", PC_C(NV_C_GLASS_FG), 2.0f, 0.4f);
}
static void em_posteres(void) {
  pcRet(8.0f, 6.0f, 18.0f, 27.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcTraco("M30 20H36M33.500 17L36.500 20L33.500 23", PC_C(NV_C_GLASS_FG), 2.0f, 1.0f);
  pcRet(40.0f, 6.0f, 18.0f, 27.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(40.0f, 26.0f, 18.0f, 7.0f, 2.0f, PC_C(NV_C_ACCENT), 1.0f);
}
static void em_trailers(void) {
  pcBorda(10.0f, 5.0f, 44.0f, 27.0f, 4.0f, PC_C(NV_C_GLASS_FG), 2.0f, 1.0f);
  pcArea("M27 12L39 18.500L27 25Z", PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_somtrailer(void) {
  pcArea("M12 15H18L26 8V32L18 25H12Z", PC_C(NV_C_GLASS_FG), 1.0f);
  pcTraco("M33 14Q38 20 33 26M40 9Q48 20 40 31", PC_C(NV_C_ACCENT), 2.4f, 0.8f);
}
static void em_perfil(void) {
  pcDisco(32.0f, 13.0f, 7.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcArea("M17 35C17 26 24 23 32 23C40 23 47 26 47 35Z", PC_C(NV_C_GLASS_FG), 0.6f);
}
static void em_trakt(void) {
  pcDisco(14.0f, 20.0f, 7.0f, PC_C(NV_C_AJ_MARCA_TRAKT), 1.0f);
  pcDisco(50.0f, 20.0f, 7.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTraco("M25 16H39M36 13L39.500 16M39 24H25M28 27L24.500 24", PC_C(NV_C_GLASS_FG), 2.0f, 0.8f);
}
static void em_conquistas(void) {
  pcArea("M22 5H42V14C42 22 37 25 32 25C27 25 22 22 22 14Z", PC_C(NV_C_ACCENT), 1.0f);
  pcTraco("M22 9H15C15 16 18 18 23 18M42 9H49C49 16 46 18 41 18", PC_C(NV_C_ACCENT), 2.0f, 1.0f);
  pcTraco("M32 25V31M25 34H39", PC_C(NV_C_ACCENT), 2.6f, 1.0f);
}
static void em_enquete(void) {
  pcRet(10.0f, 7.0f, 44.0f, 6.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.3f);
  pcRet(10.0f, 7.0f, 32.0f, 6.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(10.0f, 17.0f, 44.0f, 6.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.3f);
  pcRet(10.0f, 17.0f, 18.0f, 6.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.6f);
  pcRet(10.0f, 27.0f, 44.0f, 6.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.3f);
  pcRet(10.0f, 27.0f, 10.0f, 6.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.6f);
}
static void em_celulares(void) {
  pcBorda(8.0f, 6.0f, 32.0f, 20.0f, 4.0f, PC_C(NV_C_GLASS_FG), 2.0f, 1.0f);
  pcRet(18.0f, 30.0f, 12.0f, 2.5f, 2.5f, PC_C(NV_C_GLASS_FG), 0.6f);
  pcBorda(44.0f, 9.0f, 13.0f, 24.0f, 3.5f, PC_C(NV_C_GLASS_FG), 2.0f, 1.0f);
  pcRet(47.0f, 20.0f, 7.0f, 8.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
}
static void em_sessao(void) {
  pcBorda(16.0f, 4.0f, 32.0f, 18.0f, 4.0f, PC_C(NV_C_GLASS_FG), 2.0f, 1.0f);
  pcRet(12.0f, 27.0f, 7.0f, 10.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.8f);
  pcRet(28.5f, 27.0f, 7.0f, 10.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.8f);
  pcRet(45.0f, 27.0f, 7.0f, 10.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.8f);
}
static void em_servidor(void) {
  pcRet(16.0f, 6.0f, 32.0f, 11.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(16.0f, 22.0f, 32.0f, 11.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcDisco(41.0f, 11.5f, 1.8f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
  pcDisco(41.0f, 27.5f, 1.8f, PC_C(NV_C_DOCK_ASSISTINDO), 1.0f);
}
static void em_tela(void) {
  pcBorda(8.0f, 4.0f, 48.0f, 32.0f, 4.0f, PC_C(NV_C_GLASS_FG), 2.0f, 0.35f);
  pcBorda(8.0f, 13.0f, 34.0f, 23.0f, 4.0f, PC_C(NV_C_GLASS_FG), 2.0f, 0.65f);
  pcRet(8.0f, 22.0f, 21.0f, 14.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_diagnostico(void) {
  pcTraco("M14 30A19 19 0 0 1 50 30", PC_C(NV_C_GLASS_FG), 4.0f, 0.3f);
  pcTraco("M14 30A19 19 0 0 1 40 13", PC_C(NV_C_ACCENT), 4.0f, 1.0f);
  pcTraco("M32 29L39 18", PC_C(NV_C_GLASS_FG), 2.4f, 1.0f);
}
static void em_ajuda(void) {
  pcTraco("M32 10C26 5 16 5 10 7V32C16 30 26 30 32 34C38 30 48 30 54 32V7C48 5 38 5 32 10ZM32 10V34", PC_C(NV_C_GLASS_FG), 2.0f, 1.0f);
}
static void em_farol(void) {
  pcDisco(15.0f, 14.0f, 7.0f, PC_C(NV_C_GLASS_FG), 0.8f);
  pcDisco(31.0f, 11.0f, 5.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcDisco(45.0f, 15.0f, 6.0f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(10.0f, 27.0f, 9.5f, 8.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(21.5f, 27.0f, 9.5f, 8.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcRet(33.0f, 27.0f, 9.5f, 8.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcRet(44.5f, 27.0f, 9.5f, 8.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.45f);
}
static void em_sense(void) {
  pcDisco(32.0f, 20.0f, 7.0f, PC_C(NV_C_SENSE_VIOLET), 1.0f);
  pcAnel(32.0f, 20.0f, 12.0f, PC_C(NV_C_SENSE_BLUE), 2.0f, 0.8f);
  pcAnel(32.0f, 20.0f, 17.0f, PC_C(NV_C_SENSE_CYAN), 1.6f, 0.4f);
}
static void em_app(void) {
  pcTraco("M10 20H54", PC_C(NV_C_GLASS_FG), 2.0f, 0.35f);
  pcDisco(14.0f, 20.0f, 3.5f, PC_C(NV_C_GLASS_FG), 0.6f);
  pcDisco(32.0f, 20.0f, 6.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcAnel(50.0f, 20.0f, 3.5f, PC_C(NV_C_GLASS_FG), 1.8f, 0.6f);
}
static void em_registro(void) {
  pcBorda(16.0f, 3.0f, 32.0f, 34.0f, 4.0f, PC_C(NV_C_GLASS_FG), 2.0f, 0.6f);
  pcRet(22.0f, 11.0f, 20.0f, 2.6f, 2.5f, PC_C(NV_C_GLASS_FG), 0.9f);
  pcRet(22.0f, 17.5f, 14.0f, 2.6f, 2.5f, PC_C(NV_C_GLASS_FG), 0.6f);
  pcRet(22.0f, 24.0f, 18.0f, 2.6f, 2.5f, PC_C(NV_C_GLASS_FG), 0.6f);
}
static void em_pin(void) {
  pcDisco(11.0f, 20.0f, 4.8f, PC_C(NV_C_ACCENT), 1.0f);
  pcDisco(25.0f, 20.0f, 4.8f, PC_C(NV_C_ACCENT), 1.0f);
  pcDisco(39.0f, 20.0f, 4.8f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcDisco(53.0f, 20.0f, 4.8f, PC_C(NV_C_GLASS_FG), 0.35f);
}
static void em_limites(void) {
  pcAnel(32.0f, 20.0f, 14.0f, PC_C(NV_C_GLASS_FG), 3.0f, 0.28f);
  pcTraco("M32 6A14 14 0 0 1 42 30", PC_C(NV_C_ACCENT), 3.0f, 1.0f);
  pcTraco("M32 12V20L37 23", PC_C(NV_C_GLASS_FG), 2.0f, 1.0f);
}
static void em_cartoes(void) {
  pcRet(9.0f, 5.0f, 19.0f, 30.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(12.0f, 29.0f, 9.0f, 2.6f, 1.3f, PC_C(NV_C_ACCENT), 1.0f);
  pcBorda(33.0f, 5.0f, 23.0f, 14.0f, 4.0f, PC_C(NV_C_GLASS_FG), 2.0f, 0.5f);
  pcRet(33.0f, 24.0f, 23.0f, 11.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.35f);
}
static void em_v0(void) {
  pcIcone("aj_wand-sparkles", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v1(void) {
  pcIcone("aj_ban", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 0.5f);
}
static void em_v2(void) {
  pcIcone("aj_eye-off", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v3(void) {
  pcIcone("aj_eye", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v4(void) {
  pcIcone("aj_check", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v5(void) {
  pcIcone("aj_equal", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v6(void) {
  pcIcone("aj_circle-user", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v7(void) {
  pcIcone("aj_globe", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v8(void) {
  pcIcone("aj_tv", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v9(void) {
  pcIcone("aj_film", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v10(void) {
  pcIcone("aj_puzzle", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v11(void) {
  pcIcone("aj_x", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v12(void) {
  pcIcone("aj_trash-2", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v13(void) {
  pcIcone("aj_pencil-line", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v14(void) {
  pcTexto(2.0f, 4.5f, 60.0f, "4K", 16.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcRet(15.0f, 28.0f, 7.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(24.0f, 28.0f, 7.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(33.0f, 28.0f, 7.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(42.0f, 28.0f, 7.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v15(void) {
  pcTexto(2.0f, 4.5f, 60.0f, "1080", 16.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcRet(15.0f, 28.0f, 7.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(24.0f, 28.0f, 7.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(33.0f, 28.0f, 7.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(42.0f, 28.0f, 7.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.32f);
}
static void em_v16(void) {
  pcTexto(2.0f, 4.5f, 60.0f, "720", 16.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcRet(15.0f, 28.0f, 7.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(24.0f, 28.0f, 7.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(33.0f, 28.0f, 7.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.32f);
  pcRet(42.0f, 28.0f, 7.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.32f);
}
static void em_v17(void) {
  pcTexto(2.0f, 4.5f, 60.0f, "480", 16.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcRet(15.0f, 28.0f, 7.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(24.0f, 28.0f, 7.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.32f);
  pcRet(33.0f, 28.0f, 7.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.32f);
  pcRet(42.0f, 28.0f, 7.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.32f);
}
static void em_v18(void) {
  pcTexto(2.0f, 4.5f, 60.0f, "SD", 16.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcRet(15.0f, 28.0f, 7.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(24.0f, 28.0f, 7.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.32f);
  pcRet(33.0f, 28.0f, 7.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.32f);
  pcRet(42.0f, 28.0f, 7.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.32f);
}
static void em_v19(void) {
  pcTexto(2.0f, 6.085f, 60.0f, "Ã", 23.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v20(void) {
  pcTexto(2.0f, 6.085f, 60.0f, "Ç", 23.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v21(void) {
  pcTexto(2.0f, 6.085f, 60.0f, "En", 23.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v22(void) {
  pcTexto(2.0f, 6.085f, 60.0f, "Ñ", 23.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v23(void) {
  pcTexto(2.0f, 6.085f, 60.0f, "¿", 23.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v24(void) {
  pcTexto(2.0f, 6.085f, 60.0f, "ß", 23.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v25(void) {
  pcTexto(2.0f, 6.085f, 60.0f, "ع", 23.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v26(void) {
  pcTexto(2.0f, 6.085f, 60.0f, "文", 23.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v27(void) {
  pcTexto(2.0f, 6.085f, 60.0f, "简", 23.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v28(void) {
  pcTexto(2.0f, 6.085f, 60.0f, "繁", 23.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v29(void) {
  pcTexto(2.0f, 6.085f, 60.0f, "Ø", 23.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v30(void) {
  pcTraco("M20 10H32C32 20 28 27 20 31", PC_C(NV_C_GLASS_FG), 3.0f, 1.0f);
  pcTraco("M41 8V33M41 20H47", PC_C(NV_C_GLASS_FG), 3.0f, 1.0f);
}
static void em_v31(void) {
  pcTexto(2.0f, 6.085f, 60.0f, "É", 23.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v32(void) {
  pcTexto(2.0f, 6.085f, 60.0f, "Ω", 23.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v33(void) {
  pcTexto(2.0f, 6.085f, 60.0f, "א", 23.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v34(void) {
  pcTexto(2.0f, 6.085f, 60.0f, "ij", 23.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v35(void) {
  pcTraco("M20 8.500H46M41 8.500V33M22 13.500C31 11 32 19.500 26 20C35 20 33 32.500 21 28.500M31 20H41", PC_C(NV_C_GLASS_FG), 2.8f, 1.0f);
}
static void em_v36(void) {
  pcTexto(2.0f, 6.085f, 60.0f, "Ő", 23.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v37(void) {
  pcTexto(2.0f, 6.085f, 60.0f, "Id", 23.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v38(void) {
  pcTexto(2.0f, 6.085f, 60.0f, "È", 23.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v39(void) {
  pcTexto(2.0f, 6.085f, 60.0f, "あ", 23.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v40(void) {
  pcTexto(2.0f, 6.085f, 60.0f, "Å", 23.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v41(void) {
  pcTexto(2.0f, 6.085f, 60.0f, "Ł", 23.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v42(void) {
  pcTexto(2.0f, 6.085f, 60.0f, "Ț", 23.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v43(void) {
  pcTexto(2.0f, 6.085f, 60.0f, "Я", 23.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v44(void) {
  pcTexto(2.0f, 6.085f, 60.0f, "Ö", 23.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v45(void) {
  pcTexto(2.0f, 6.085f, 60.0f, "ก", 23.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v46(void) {
  pcTexto(2.0f, 6.085f, 60.0f, "Ř", 23.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v47(void) {
  pcTexto(2.0f, 6.085f, 60.0f, "Ğ", 23.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v48(void) {
  pcTexto(2.0f, 6.085f, 60.0f, "Ї", 23.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v49(void) {
  pcTexto(2.0f, 6.085f, 60.0f, "Ư", 23.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v50(void) {
  pcTexto(2.0f, 6.085f, 60.0f, "Ä", 23.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v51(void) {
  pcTexto(2.0f, 6.085f, 60.0f, "Đ", 23.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v52(void) {
  pcTexto(2.0f, 6.085f, 60.0f, "Ђ", 23.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v53(void) {
  pcTexto(2.0f, 6.085f, 60.0f, "Ć", 23.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v54(void) {
  pcTexto(2.0f, 6.085f, 60.0f, "Ľ", 23.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v55(void) {
  pcTexto(2.0f, 6.085f, 60.0f, "Č", 23.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v56(void) {
  pcTexto(2.0f, 6.085f, 60.0f, "Ė", 23.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v57(void) {
  pcTexto(2.0f, 6.085f, 60.0f, "Ъ", 23.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v58(void) {
  pcTexto(2.0f, 6.085f, 60.0f, "L·L", 23.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v59(void) {
  pcIcone("aj_thumbs-up", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v60(void) {
  pcIcone("aj_thumbs-down", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v61(void) {
  pcIcone("aj_scale", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v62(void) {
  pcIcone("aj_gem", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v63(void) {
  pcIcone("aj_zap", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v64(void) {
  pcRet(19.0f, 9.0f, 7.0f, 22.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(28.5f, 9.0f, 7.0f, 22.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.32f);
  pcRet(38.0f, 9.0f, 7.0f, 22.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.32f);
}
static void em_v65(void) {
  pcRet(19.0f, 9.0f, 7.0f, 22.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(28.5f, 9.0f, 7.0f, 22.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(38.0f, 9.0f, 7.0f, 22.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.32f);
}
static void em_v66(void) {
  pcRet(19.0f, 9.0f, 7.0f, 22.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(28.5f, 9.0f, 7.0f, 22.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(38.0f, 9.0f, 7.0f, 22.0f, 2.5f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v67(void) {
  pcRet(9.0f, 4.0f, 46.0f, 32.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcRet(30.0f, 7.0f, 22.0f, 26.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.558f);
  pcRet(33.0f, 11.0f, 14.0f, 2.4f, 1.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.6f);
  pcRet(33.0f, 16.0f, 16.0f, 2.4f, 1.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.4f);
  pcRet(33.0f, 21.0f, 12.0f, 2.4f, 1.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.4f);
}
static void em_v68(void) {
  pcRet(9.0f, 4.0f, 46.0f, 32.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcRet(12.0f, 8.0f, 40.0f, 5.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.9f);
  pcRet(12.0f, 16.0f, 40.0f, 5.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(12.0f, 24.0f, 40.0f, 5.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.3f);
}
static void em_v69(void) {
  pcIcone("aj_sun-dim", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v70(void) {
  pcIcone("aj_sun", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v71(void) {
  pcIcone("aj_layers", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v72(void) {
  pcIcone("aj_plug", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v73(void) {
  pcIcone("aj_list-ordered", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v74(void) {
  pcIcone("aj_trophy", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v75(void) {
  pcRet(12.0f, 6.0f, 40.0f, 8.0f, 3.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(12.0f, 16.0f, 40.0f, 8.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(12.0f, 26.0f, 40.0f, 8.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.25f);
}
static void em_v76(void) {
  pcIcone("aj_lock", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v77(void) {
  pcIcone("aj_languages", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v78(void) {
  pcIcone("aj_audio-lines", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v79(void) {
  pcIcone("aj_sparkles", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v80(void) {
  pcIcone("aj_clapperboard", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v81(void) {
  pcIcone("aj_layout-list", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v82(void) {
  pcIcone("aj_arrow-down-wide-narrow", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v83(void) {
  pcRet(9.0f, 4.0f, 46.0f, 32.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcRet(14.0f, 9.0f, 10.0f, 5.0f, 2.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(26.0f, 9.0f, 10.0f, 5.0f, 2.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(14.0f, 19.0f, 34.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.9f);
  pcRet(14.0f, 27.0f, 24.0f, 3.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.4f);
}
static void em_v84(void) {
  pcRet(9.0f, 4.0f, 46.0f, 32.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcRet(14.0f, 9.0f, 34.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.9f);
  pcRet(14.0f, 16.0f, 24.0f, 3.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcRet(14.0f, 25.0f, 10.0f, 5.0f, 2.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(26.0f, 25.0f, 10.0f, 5.0f, 2.0f, PC_C(NV_C_ACCENT), 1.0f);
}
static void em_v85(void) {
  pcIcone("aj_badge-check", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v86(void) {
  pcTexto(2.0f, 8.505f, 60.0f, "1", 19.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v87(void) {
  pcTexto(2.0f, 8.505f, 60.0f, "2", 19.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v88(void) {
  pcTexto(2.0f, 8.505f, 60.0f, "3", 19.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v89(void) {
  pcIcone("aj_rotate-ccw-clock", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v90(void) {
  pcRet(9.0f, 4.0f, 46.0f, 32.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcRet(30.0f, 7.0f, 22.0f, 26.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.558f);
}
static void em_v91(void) {
  pcRet(9.0f, 4.0f, 46.0f, 32.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcRet(32.0f, 7.0f, 20.0f, 15.0f, 2.0f, PC_C(NV_C_ACCENT), 0.9f);
}
static void em_v92(void) {
  pcRet(9.0f, 4.0f, 46.0f, 32.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcRet(38.0f, 7.0f, 14.0f, 6.0f, 2.0f, PC_C(NV_C_ACCENT), 0.9f);
}
static void em_v93(void) {
  pcRet(9.0f, 4.0f, 46.0f, 32.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcRet(34.0f, 7.0f, 18.0f, 26.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.558f);
}
static void em_v94(void) {
  pcRet(9.0f, 4.0f, 46.0f, 32.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcRet(12.0f, 7.0f, 18.0f, 26.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.558f);
}
static void em_v95(void) {
  pcTexto(2.0f, 13.0f, 60.0f, "4K HDR", 12.0f, PC_C(NV_C_GLASS_FG), 0.8f, 500, 1, NULL);
}
static void em_v96(void) {
  pcRet(7.0f, 11.0f, 50.0f, 18.0f, 9.0f, PC_C(NV_C_GLASS_FG), 0.2f);
  pcTexto(7.0f, 14.0f, 50.0f, "4K HDR", 10.5f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v97(void) {
  pcTexto(2.0f, 8.505f, 60.0f, "4K", 19.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v98(void) {
  pcRet(8.0f, 10.0f, 22.0f, 20.0f, 5.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(34.0f, 10.0f, 22.0f, 20.0f, 5.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTexto(8.0f, 14.0f, 22.0f, "4K", 10.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f, 700, 1, NULL);
  pcTexto(34.0f, 14.0f, 22.0f, "5.1", 10.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f, 700, 1, NULL);
}
static void em_v99(void) {
  pcRet(9.0f, 4.0f, 46.0f, 32.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcRet(13.0f, 19.0f, 24.0f, 5.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.9f);
  pcRet(13.0f, 27.0f, 9.0f, 4.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(24.0f, 27.0f, 9.0f, 4.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
}
static void em_v100(void) {
  pcRet(9.0f, 4.0f, 46.0f, 32.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcRet(13.0f, 27.0f, 24.0f, 5.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.9f);
  pcRet(35.0f, 8.0f, 8.0f, 4.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(45.0f, 8.0f, 7.0f, 4.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
}
static void em_v101(void) {
  pcIcone("aj_popcorn", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v102(void) {
  pcIcone("aj_list", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v103(void) {
  pcIcone("aj_image", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v104(void) {
  pcRet(0.0f, 0.0f, 64.0f, 40.0f, 0.0f, PC_C(NV_C_AJ_PECA_101116), 1.0f);
  pcLuz(12.0f, 10.0f, 34.0f, PC_C(NV_C_ACCENT), 0.95f);
  pcLuz(52.0f, 14.0f, 34.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.95f);
  pcLuz(32.0f, 42.0f, 30.0f, PC_C(NV_C_GOLD), 0.75f);
}
static void em_v105(void) {
  pcRet(9.0f, 4.0f, 46.0f, 32.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcRet(23.0f, 16.0f, 18.0f, 8.0f, 2.0f, PC_C(NV_C_ACCENT), 0.9f);
}
static void em_v106(void) {
  pcRet(9.0f, 4.0f, 46.0f, 32.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcRet(13.0f, 25.0f, 18.0f, 8.0f, 2.0f, PC_C(NV_C_ACCENT), 0.9f);
}
static void em_v107(void) {
  pcIcone("aj_house", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v108(void) {
  pcRet(12.0f, 11.5f, 40.0f, 17.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.465f);
  pcBorda(12.0f, 6.0f, 40.0f, 28.0f, 3.0f, PC_C(NV_C_GLASS_FG), 2.0f, 0.9f);
}
static void em_v109(void) {
  pcIcone("aj_crop", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v110(void) {
  pcIcone("aj_maximize-2", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v111(void) {
  pcRet(11.0f, 8.0f, 42.0f, 24.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.465f);
  pcBorda(12.0f, 6.0f, 40.0f, 28.0f, 3.0f, PC_C(NV_C_GLASS_FG), 2.0f, 0.9f);
}
static void em_v112(void) {
  pcRet(8.0f, 5.0f, 48.0f, 30.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.465f);
  pcBorda(12.0f, 6.0f, 40.0f, 28.0f, 3.0f, PC_C(NV_C_GLASS_FG), 2.0f, 0.9f);
}
static void em_v113(void) {
  pcRet(4.0f, 2.0f, 56.0f, 36.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.465f);
  pcBorda(12.0f, 6.0f, 40.0f, 28.0f, 3.0f, PC_C(NV_C_GLASS_FG), 2.0f, 0.9f);
}
static void em_v114(void) {
  pcIcone("aj_unfold-vertical", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v115(void) {
  pcIcone("aj_unfold-horizontal", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v116(void) {
  pcIcone("aj_chart-column", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v117(void) {
  pcIcone("aj_proportions", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v118(void) {
  pcIcone("aj_captions", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v119(void) {
  pcIcone("aj_sliders-horizontal", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v120(void) {
  pcIcone("aj_star", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v121(void) {
  pcIcone("aj_volleyball", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v122(void) {
  pcIcone("aj_grid-2x2", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v123(void) {
  pcIcone("aj_refresh-cw", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v124(void) {
  pcIcone("aj_stethoscope", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v125(void) {
  pcIcone("aj_cloud", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v126(void) {
  pcIcone("aj_server", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v127(void) {
  pcIcone("aj_audio-waveform", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v128(void) {
  pcRet(26.0f, 16.0f, 12.0f, 8.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(9.0f, 6.0f, 6.0f, 9.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(49.0f, 6.0f, 6.0f, 9.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(9.0f, 25.0f, 6.0f, 9.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.6f);
  pcRet(49.0f, 25.0f, 6.0f, 9.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.6f);
  pcRet(28.0f, 6.0f, 8.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(27.0f, 30.0f, 10.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.6f);
}
static void em_v129(void) {
  pcRet(26.0f, 16.0f, 12.0f, 8.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(10.0f, 9.0f, 8.0f, 22.0f, 3.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(46.0f, 9.0f, 8.0f, 22.0f, 3.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v130(void) {
  pcIcone("aj_moon", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v131(void) {
  pcIcone("aj_file-video", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v132(void) {
  pcIcone("aj_file-audio", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v133(void) {
  pcIcone("aj_tv-minimal-play", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v134(void) {
  pcIcone("aj_external-link", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v135(void) {
  pcIcone("aj_circle-help", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v136(void) {
  pcIcone("aj_user-round-check", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v137(void) {
  pcTexto(7.0f, 5.0f, 18.0f, "A", 16.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcTexto(23.0f, 14.0f, 18.0f, "B", 16.0f, PC_C(NV_C_GLASS_FG), 0.75f, 700, 1, NULL);
  pcTexto(39.0f, 5.0f, 18.0f, "C", 16.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v138(void) {
  pcTexto(2.0f, 10.32f, 60.0f, "ABC", 16.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v139(void) {
  pcRet(0.0f, 0.0f, 64.0f, 40.0f, 0.0f, PC_C(NV_C_AJ_PECA_GRAFITE), 0.55f);
  pcTexto(8.0f, 13.7f, 48.0f, "Aa", 11.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v140(void) {
  pcRet(0.0f, 0.0f, 64.0f, 40.0f, 0.0f, PC_C(NV_C_AJ_PECA_GRAFITE), 0.55f);
  pcRet(8.0f, 13.0f, 48.0f, 15.0f, 4.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f);
  pcTexto(8.0f, 13.7f, 48.0f, "Aa", 11.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v141(void) {
  pcRet(0.0f, 0.0f, 64.0f, 40.0f, 0.0f, PC_C(NV_C_AJ_PECA_GRAFITE), 0.55f);
  pcRet(8.0f, 13.0f, 48.0f, 15.0f, 4.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.25f);
  pcTexto(8.0f, 13.7f, 48.0f, "Aa", 11.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v142(void) {
  pcRet(0.0f, 0.0f, 64.0f, 40.0f, 0.0f, PC_C(NV_C_AJ_PECA_GRAFITE), 0.55f);
  pcRet(8.0f, 13.0f, 48.0f, 15.0f, 4.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.5f);
  pcTexto(8.0f, 13.7f, 48.0f, "Aa", 11.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v143(void) {
  pcRet(0.0f, 0.0f, 64.0f, 40.0f, 0.0f, PC_C(NV_C_AJ_PECA_GRAFITE), 0.55f);
  pcRet(8.0f, 13.0f, 48.0f, 15.0f, 4.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.75f);
  pcTexto(8.0f, 13.7f, 48.0f, "Aa", 11.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v144(void) {
  pcRet(0.0f, 0.0f, 64.0f, 40.0f, 0.0f, PC_C(NV_C_AJ_PECA_GRAFITE), 0.55f);
  pcTexto(2.0f, 8.505f, 60.0f, "Aa", 19.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v145(void) {
  pcRet(0.0f, 0.0f, 64.0f, 40.0f, 0.0f, PC_C(NV_C_AJ_PECA_GRAFITE), 0.55f);
  pcTexto(0.4f, 8.5f, 60.0f, "Aa", 19.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f, 700, 1, NULL);
  pcTexto(3.6f, 8.5f, 60.0f, "Aa", 19.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f, 700, 1, NULL);
  pcTexto(2.0f, 6.9f, 60.0f, "Aa", 19.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f, 700, 1, NULL);
  pcTexto(2.0f, 10.1f, 60.0f, "Aa", 19.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f, 700, 1, NULL);
  pcTexto(2.0f, 8.505f, 60.0f, "Aa", 19.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v146(void) {
  pcRet(0.0f, 0.0f, 64.0f, 40.0f, 0.0f, PC_C(NV_C_AJ_PECA_GRAFITE), 0.55f);
  pcTexto(4.5f, 11.0f, 60.0f, "Aa", 19.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.75f, 700, 1, NULL);
  pcTexto(2.0f, 8.505f, 60.0f, "Aa", 19.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v147(void) {
  pcIcone("aj_bold", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v148(void) {
  pcIcone("aj_type", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v149(void) {
  pcRet(9.0f, 4.0f, 46.0f, 32.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcRet(18.0f, 8.0f, 28.0f, 4.5f, 2.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(16.0f, 28.0f, 32.0f, 4.5f, 2.0f, PC_C(NV_C_GLASS_FG), 0.9f);
}
static void em_v150(void) {
  pcRet(9.0f, 4.0f, 46.0f, 32.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcRet(18.0f, 20.0f, 28.0f, 4.5f, 2.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(16.0f, 28.0f, 32.0f, 4.5f, 2.0f, PC_C(NV_C_GLASS_FG), 0.9f);
}
static void em_v151(void) {
  pcRet(12.0f, 6.0f, 40.0f, 8.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(12.0f, 16.0f, 40.0f, 8.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(12.0f, 26.0f, 40.0f, 8.0f, 3.0f, PC_C(NV_C_ACCENT), 1.0f);
}
static void em_v152(void) {
  pcIcone("aj_users", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v153(void) {
  pcIcone("aj_user-round", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v154(void) {
  pcIcone("aj_radio-tower", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v155(void) {
  pcIcone("aj_list-music", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v156(void) {
  pcIcone("aj_satellite-dish", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v157(void) {
  pcRet(8.0f, 5.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.42f);
  pcRet(18.0f, 5.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(28.0f, 5.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.42f);
  pcRet(38.0f, 5.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.42f);
  pcRet(48.0f, 5.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.42f);
  pcRet(8.0f, 13.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcRet(18.0f, 13.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcRet(28.0f, 13.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcRet(38.0f, 13.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcRet(48.0f, 13.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcRet(8.0f, 21.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcRet(18.0f, 21.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcRet(28.0f, 21.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcRet(38.0f, 21.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcRet(48.0f, 21.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcRet(8.0f, 29.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcRet(18.0f, 29.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcRet(28.0f, 29.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcRet(38.0f, 29.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.1f);
  pcRet(48.0f, 29.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.1f);
}
static void em_v158(void) {
  pcRet(8.0f, 5.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.42f);
  pcRet(18.0f, 5.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(28.0f, 5.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.42f);
  pcRet(38.0f, 5.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.42f);
  pcRet(48.0f, 5.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.42f);
  pcRet(8.0f, 13.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(18.0f, 13.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.42f);
  pcRet(28.0f, 13.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.42f);
  pcRet(38.0f, 13.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.42f);
  pcRet(48.0f, 13.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(8.0f, 21.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.42f);
  pcRet(18.0f, 21.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.42f);
  pcRet(28.0f, 21.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.42f);
  pcRet(38.0f, 21.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(48.0f, 21.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.42f);
  pcRet(8.0f, 29.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.42f);
  pcRet(18.0f, 29.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.42f);
  pcRet(28.0f, 29.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(38.0f, 29.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.42f);
  pcRet(48.0f, 29.0f, 8.0f, 6.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.42f);
}
static void em_v159(void) {
  pcRet(0.0f, 0.0f, 21.6333f, 40.0f, 0.0f, PC_C(NV_C_AJ_PECA_1276CE), 0.95f);
  pcRet(21.3333f, 0.0f, 21.6333f, 40.0f, 0.0f, PC_C(NV_C_AJ_PECA_F5C518), 0.95f);
  pcRet(42.6667f, 0.0f, 21.6333f, 40.0f, 0.0f, PC_C(NV_C_AJ_MARCA_TRAKT), 0.95f);
}
static void em_v160(void) {
  pcRet(0.0f, 0.0f, 64.0f, 40.0f, 0.0f, PC_C(NV_C_AJ_PECA_218649), 1.0f);
  pcArea("M32 4L58 20L32 36L6 20Z", PC_C(NV_C_AJ_PECA_F5C518), 1.0f);
  pcDisco(32.0f, 20.0f, 8.0f, PC_C(NV_C_AJ_PECA_1276CE), 1.0f);
}
static void em_v161(void) {
  pcRet(0.0f, 0.0f, 26.0f, 40.0f, 0.0f, PC_C(NV_C_AJ_PECA_218649), 1.0f);
  pcRet(26.0f, 0.0f, 38.0f, 40.0f, 0.0f, PC_C(NV_C_AJ_MARCA_TRAKT), 1.0f);
  pcDisco(26.0f, 20.0f, 7.0f, PC_C(NV_C_AJ_PECA_F5C518), 1.0f);
}
static void em_v162(void) {
  pcRet(0.0f, 0.0f, 64.0f, 40.0f, 0.0f, PC_C(NV_C_AJ_MARCA_TRAKT), 1.0f);
  pcRet(0.0f, 10.0f, 64.0f, 20.0f, 0.0f, PC_C(NV_C_AJ_PECA_F5C518), 1.0f);
}
static void em_v163(void) {
  pcRet(0.0f, 0.0f, 21.5f, 40.0f, 0.0f, PC_C(NV_C_AJ_PECA_218649), 1.0f);
  pcRet(21.5f, 0.0f, 21.0f, 40.0f, 0.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(42.5f, 0.0f, 21.5f, 40.0f, 0.0f, PC_C(NV_C_AJ_MARCA_TRAKT), 1.0f);
  pcDisco(32.0f, 20.0f, 4.5f, PC_C(NV_C_AJ_PECA_B85A09), 1.0f);
}
static void em_v164(void) {
  pcRet(0.0f, 0.0f, 64.0f, 13.6333f, 0.0f, PC_C(NV_C_AJ_PECA_8FB8FF), 0.95f);
  pcRet(0.0f, 13.3333f, 64.0f, 13.6333f, 0.0f, PC_C(NV_C_GLASS_FG), 0.95f);
  pcRet(0.0f, 26.6667f, 64.0f, 13.6333f, 0.0f, PC_C(NV_C_AJ_PECA_8FB8FF), 0.95f);
  pcDisco(32.0f, 20.0f, 4.5f, PC_C(NV_C_AJ_PECA_F5C518), 1.0f);
}
static void em_v165(void) {
  pcRet(0.0f, 0.0f, 21.6333f, 40.0f, 0.0f, PC_C(NV_C_AJ_PECA_218649), 0.95f);
  pcRet(21.3333f, 0.0f, 21.6333f, 40.0f, 0.0f, PC_C(NV_C_GLASS_FG), 0.95f);
  pcRet(42.6667f, 0.0f, 21.6333f, 40.0f, 0.0f, PC_C(NV_C_AJ_MARCA_TRAKT), 0.95f);
}
static void em_v166(void) {
  pcRet(0.0f, 0.0f, 21.6333f, 40.0f, 0.0f, PC_C(NV_C_AJ_PECA_1276CE), 0.95f);
  pcRet(21.3333f, 0.0f, 21.6333f, 40.0f, 0.0f, PC_C(NV_C_GLASS_FG), 0.95f);
  pcRet(42.6667f, 0.0f, 21.6333f, 40.0f, 0.0f, PC_C(NV_C_AJ_MARCA_TRAKT), 0.95f);
}
static void em_v167(void) {
  pcRet(0.0f, 0.0f, 64.0f, 13.6333f, 0.0f, PC_C(NV_C_AJ_PECA_101116), 0.95f);
  pcRet(0.0f, 13.3333f, 64.0f, 13.6333f, 0.0f, PC_C(NV_C_AJ_MARCA_TRAKT), 0.95f);
  pcRet(0.0f, 26.6667f, 64.0f, 13.6333f, 0.0f, PC_C(NV_C_AJ_PECA_F5C518), 0.95f);
}
static void em_v168(void) {
  pcRet(0.0f, 0.0f, 64.0f, 40.0f, 0.0f, PC_C(NV_C_AJ_PECA_1276CE), 1.0f);
  pcTraco("M0 0L64 40M64 0L0 40", PC_C(NV_C_GLASS_FG), 6.0f, 1.0f);
  pcTraco("M0 0L64 40M64 0L0 40", PC_C(NV_C_AJ_MARCA_TRAKT), 2.4f, 1.0f);
  pcTraco("M32 0V40M0 20H64", PC_C(NV_C_GLASS_FG), 11.0f, 1.0f);
  pcTraco("M32 0V40M0 20H64", PC_C(NV_C_AJ_MARCA_TRAKT), 6.0f, 1.0f);
}
static void em_v169(void) {
  pcRet(0.0f, 0.0f, 64.0f, 40.0f, 0.0f, PC_C(NV_C_AJ_MARCA_TRAKT), 1.0f);
  pcDisco(27.0f, 20.0f, 10.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcDisco(30.5f, 20.0f, 8.0f, PC_C(NV_C_AJ_MARCA_TRAKT), 1.0f);
  pcArea("M41.5 15.4L42.535 18.5786L45.8746 18.5786L43.1698 20.5428L44.2048 23.7214L41.5 21.7572L38.7952 23.7214L39.8302 20.5428L37.1254 18.5786L40.465 18.5786Z", PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v170(void) {
  pcRet(0.0f, 0.0f, 64.0f, 4.6f, 0.0f, PC_C(NV_C_AJ_PECA_1276CE), 1.0f);
  pcRet(0.0f, 4.5f, 64.0f, 4.6f, 0.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(0.0f, 9.0f, 64.0f, 4.6f, 0.0f, PC_C(NV_C_AJ_PECA_1276CE), 1.0f);
  pcRet(0.0f, 13.5f, 64.0f, 4.6f, 0.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(0.0f, 18.0f, 64.0f, 4.6f, 0.0f, PC_C(NV_C_AJ_PECA_1276CE), 1.0f);
  pcRet(0.0f, 22.5f, 64.0f, 4.6f, 0.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(0.0f, 27.0f, 64.0f, 4.6f, 0.0f, PC_C(NV_C_AJ_PECA_1276CE), 1.0f);
  pcRet(0.0f, 31.5f, 64.0f, 4.6f, 0.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(0.0f, 36.0f, 64.0f, 4.6f, 0.0f, PC_C(NV_C_AJ_PECA_1276CE), 1.0f);
  pcRet(0.0f, 0.0f, 24.0f, 22.5f, 0.0f, PC_C(NV_C_AJ_PECA_1276CE), 1.0f);
  pcRet(9.8f, 0.0f, 4.5f, 22.5f, 0.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(0.0f, 9.0f, 24.0f, 4.5f, 0.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v171(void) {
  pcRet(0.0f, 0.0f, 64.0f, 13.6333f, 0.0f, PC_C(NV_C_AJ_MARCA_TRAKT), 0.95f);
  pcRet(0.0f, 13.3333f, 64.0f, 13.6333f, 0.0f, PC_C(NV_C_GLASS_FG), 0.95f);
  pcRet(0.0f, 26.6667f, 64.0f, 13.6333f, 0.0f, PC_C(NV_C_AJ_PECA_218649), 0.95f);
}
static void em_v172(void) {
  pcRet(0.0f, 0.0f, 64.0f, 13.6333f, 0.0f, PC_C(NV_C_GLASS_FG), 0.95f);
  pcRet(0.0f, 13.3333f, 64.0f, 13.6333f, 0.0f, PC_C(NV_C_AJ_PECA_218649), 0.95f);
  pcRet(0.0f, 26.6667f, 64.0f, 13.6333f, 0.0f, PC_C(NV_C_AJ_MARCA_TRAKT), 0.95f);
}
static void em_v173(void) {
  pcRet(0.0f, 0.0f, 64.0f, 13.6333f, 0.0f, PC_C(NV_C_AJ_MARCA_TRAKT), 0.95f);
  pcRet(0.0f, 13.3333f, 64.0f, 13.6333f, 0.0f, PC_C(NV_C_AJ_PECA_1276CE), 0.95f);
  pcRet(0.0f, 26.6667f, 64.0f, 13.6333f, 0.0f, PC_C(NV_C_GLASS_FG), 0.95f);
  pcDisco(22.0f, 19.0f, 5.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcDisco(22.0f, 19.0f, 4.0f, PC_C(NV_C_AJ_MARCA_TRAKT), 1.0f);
}
static void em_v174(void) {
  pcRet(0.0f, 0.0f, 64.0f, 13.6333f, 0.0f, PC_C(NV_C_AJ_MARCA_TRAKT), 0.95f);
  pcRet(0.0f, 13.3333f, 64.0f, 13.6333f, 0.0f, PC_C(NV_C_GLASS_FG), 0.95f);
  pcRet(0.0f, 26.6667f, 64.0f, 13.6333f, 0.0f, PC_C(NV_C_AJ_PECA_1276CE), 0.95f);
  pcRet(25.0f, 11.0f, 14.0f, 14.0f, 1.5f, PC_C(NV_C_AJ_MARCA_TRAKT), 1.0f);
  pcArea("M25 18H39V22C39 26.500 35.500 28.500 32 29.500C28.500 28.500 25 26.500 25 22Z", PC_C(NV_C_AJ_MARCA_TRAKT), 1.0f);
  pcRet(30.0f, 12.0f, 4.0f, 4.3f, 0.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(26.0f, 16.3f, 4.0f, 4.3f, 0.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(34.0f, 16.3f, 4.0f, 4.3f, 0.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(30.0f, 20.6f, 4.0f, 4.3f, 0.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v175(void) {
  pcRet(0.0f, 0.0f, 64.0f, 13.6333f, 0.0f, PC_C(NV_C_AJ_MARCA_TRAKT), 0.95f);
  pcRet(0.0f, 13.3333f, 64.0f, 13.6333f, 0.0f, PC_C(NV_C_GLASS_FG), 0.95f);
  pcRet(0.0f, 26.6667f, 64.0f, 13.6333f, 0.0f, PC_C(NV_C_AJ_PECA_1276CE), 0.95f);
}
static void em_v176(void) {
  pcRet(0.0f, 0.0f, 64.0f, 40.0f, 0.0f, PC_C(NV_C_AJ_MARCA_TRAKT), 1.0f);
  pcArea("M32 13L33 9.500L36 7.500L39.500 9.500L36.700 11.200L36.500 14.500L45.500 10L47 14.500L44 15.500L46 19.500L42.700 20L43.500 24L38.500 22.800L36.300 26L39 29.500L35.200 29L35 33L32 31L29 33L28.800 29L25 29.500L27.700 26L25.500 22.800L20.500 24L21.300 20L18 19.500L20 15.500L17 14.500L18.500 10L27.500 14.500L27.300 11.200L24.500 9.500L28 7.500L31 9.500Z", PC_C(NV_C_AJ_PECA_101116), 1.0f);
}
static void em_v177(void) {
  pcRet(0.0f, 0.0f, 64.0f, 20.3f, 0.0f, PC_C(NV_C_GLASS_FG), 0.95f);
  pcRet(0.0f, 20.0f, 64.0f, 20.3f, 0.0f, PC_C(NV_C_AJ_MARCA_TRAKT), 0.95f);
  pcArea("M0 0L30 20L0 40Z", PC_C(NV_C_AJ_PECA_1276CE), 1.0f);
}
static void em_v178(void) {
  pcRet(0.0f, 0.0f, 64.0f, 40.0f, 0.0f, PC_C(NV_C_AJ_PECA_1276CE), 1.0f);
  pcRet(18.0f, 0.0f, 8.0f, 40.0f, 0.0f, PC_C(NV_C_AJ_PECA_F5C518), 1.0f);
  pcRet(0.0f, 16.0f, 64.0f, 8.0f, 0.0f, PC_C(NV_C_AJ_PECA_F5C518), 1.0f);
}
static void em_v179(void) {
  pcRet(0.0f, 0.0f, 64.0f, 20.3f, 0.0f, PC_C(NV_C_GLASS_FG), 0.95f);
  pcRet(0.0f, 20.0f, 64.0f, 20.3f, 0.0f, PC_C(NV_C_AJ_MARCA_TRAKT), 0.95f);
  pcRet(0.0f, 0.0f, 22.0f, 20.0f, 0.0f, PC_C(NV_C_AJ_PECA_1276CE), 1.0f);
  pcArea("M11 5L12.2375 8.8005L16.2305 8.8005L12.9965 11.149000000000001L14.234 14.9495L11 12.600999999999999L7.766 14.9495L9.0035 11.149000000000001L5.7695 8.8005L9.7625 8.8005Z", PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v180(void) {
  pcRet(0.0f, 0.0f, 64.0f, 20.0f, 0.0f, PC_C(NV_C_AJ_PECA_F5C518), 1.0f);
  pcRet(0.0f, 20.0f, 64.0f, 10.0f, 0.0f, PC_C(NV_C_AJ_PECA_1276CE), 1.0f);
  pcRet(0.0f, 30.0f, 64.0f, 10.0f, 0.0f, PC_C(NV_C_AJ_MARCA_TRAKT), 1.0f);
}
static void em_v181(void) {
  pcRet(0.0f, 0.0f, 21.6333f, 40.0f, 0.0f, PC_C(NV_C_AJ_MARCA_TRAKT), 0.95f);
  pcRet(21.3333f, 0.0f, 21.6333f, 40.0f, 0.0f, PC_C(NV_C_GLASS_FG), 0.95f);
  pcRet(42.6667f, 0.0f, 21.6333f, 40.0f, 0.0f, PC_C(NV_C_AJ_MARCA_TRAKT), 0.95f);
}
static void em_v182(void) {
  pcIcone("aj_mouse-pointer", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v183(void) {
  pcIcone("aj_mouse-pointer-click", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v184(void) {
  pcIcone("aj_folders", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v185(void) {
  pcRet(8.0f, 5.0f, 48.0f, 30.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.14f);
  pcRet(8.0f, 5.0f, 48.0f, 6.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcRet(11.0f, 17.0f, 4.8f, 10.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(17.2f, 17.0f, 4.8f, 10.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(23.4f, 17.0f, 4.8f, 10.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(29.6f, 17.0f, 4.8f, 10.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(35.8f, 17.0f, 4.8f, 10.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(42.0f, 17.0f, 4.8f, 10.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(48.2f, 17.0f, 4.8f, 10.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.25f);
}
static void em_v186(void) {
  pcRet(8.0f, 5.0f, 48.0f, 30.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.14f);
  pcRet(8.0f, 5.0f, 48.0f, 6.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcRet(11.0f, 17.0f, 4.8f, 10.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(17.2f, 17.0f, 4.8f, 10.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(23.4f, 17.0f, 4.8f, 10.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(29.6f, 17.0f, 4.8f, 10.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(35.8f, 17.0f, 4.8f, 10.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(42.0f, 17.0f, 4.8f, 10.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(48.2f, 17.0f, 4.8f, 10.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.25f);
}
static void em_v187(void) {
  pcRet(8.0f, 5.0f, 48.0f, 30.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.14f);
  pcRet(8.0f, 5.0f, 48.0f, 6.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcRet(11.0f, 17.0f, 4.8f, 10.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(17.2f, 17.0f, 4.8f, 10.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(23.4f, 17.0f, 4.8f, 10.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(29.6f, 17.0f, 4.8f, 10.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(35.8f, 17.0f, 4.8f, 10.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(42.0f, 17.0f, 4.8f, 10.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(48.2f, 17.0f, 4.8f, 10.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
}
static void em_v188(void) {
  pcIcone("aj_list-video", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v189(void) {
  pcTexto(2.0f, 8.505f, 60.0f, "HLS", 19.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v190(void) {
  pcTexto(2.0f, 8.505f, 60.0f, "TS", 19.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v191(void) {
  pcTexto(2.0f, 8.505f, 60.0f, "A", 19.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v192(void) {
  pcTexto(2.0f, 8.505f, 60.0f, "B", 19.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v193(void) {
  pcTexto(2.0f, 8.505f, 60.0f, "C", 19.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v194(void) {
  pcRet(9.0f, 4.0f, 46.0f, 32.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcRet(9.0f, 4.0f, 46.0f, 18.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.465f);
  pcRet(12.0f, 25.0f, 8.5f, 8.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(22.5f, 25.0f, 8.5f, 8.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(33.0f, 25.0f, 8.5f, 8.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(43.5f, 25.0f, 8.5f, 8.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.5f);
}
static void em_v195(void) {
  pcRet(9.0f, 4.0f, 46.0f, 32.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcRet(12.5f, 7.0f, 8.5f, 7.5f, 1.5f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(22.5f, 7.0f, 8.5f, 7.5f, 1.5f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(32.5f, 7.0f, 8.5f, 7.5f, 1.5f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(42.5f, 7.0f, 8.5f, 7.5f, 1.5f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(12.5f, 16.3f, 8.5f, 7.5f, 1.5f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(22.5f, 16.3f, 8.5f, 7.5f, 1.5f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(32.5f, 16.3f, 8.5f, 7.5f, 1.5f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(42.5f, 16.3f, 8.5f, 7.5f, 1.5f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(12.5f, 25.6f, 8.5f, 7.5f, 1.5f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(22.5f, 25.6f, 8.5f, 7.5f, 1.5f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(32.5f, 25.6f, 8.5f, 7.5f, 1.5f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(42.5f, 25.6f, 8.5f, 7.5f, 1.5f, PC_C(NV_C_GLASS_FG), 0.5f);
}
static void em_v196(void) {
  pcRet(9.0f, 4.0f, 46.0f, 32.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcRet(9.0f, 4.0f, 46.0f, 32.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.465f);
  pcRet(14.0f, 22.0f, 20.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(14.0f, 29.0f, 10.0f, 3.5f, 1.7f, PC_C(NV_C_GLASS_FG), 0.6f);
}
static void em_v197(void) {
  pcRet(0.0f, 0.0f, 64.0f, 40.0f, 0.0f, PC_C(NV_C_AJ_PECA_101116), 1.0f);
  pcRet(8.0f, 5.0f, 48.0f, 30.0f, 4.0f, PC_C(NV_C_AJ_PECA_5C6270), 1.0f);
  pcRet(13.0f, 21.0f, 20.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(13.0f, 28.0f, 12.0f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.5f);
}
static void em_v198(void) {
  pcRet(0.0f, 0.0f, 64.0f, 40.0f, 0.0f, PC_C(NV_C_AJ_PECA_GRAFITE), 0.45f);
  pcRet(8.0f, 5.0f, 48.0f, 30.0f, 4.0f, PC_C(NV_C_AJ_PECA_1276CE), 1.0f);
  pcRet(13.0f, 21.0f, 20.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(13.0f, 28.0f, 12.0f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.5f);
}
static void em_v199(void) {
  pcRet(0.0f, 0.0f, 64.0f, 40.0f, 0.0f, PC_C(NV_C_AJ_PECA_101116), 1.0f);
  pcLuz(12.0f, 10.0f, 34.0f, PC_C(NV_C_ACCENT), 0.95f);
  pcLuz(52.0f, 14.0f, 34.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.95f);
  pcLuz(32.0f, 42.0f, 30.0f, PC_C(NV_C_GOLD), 0.75f);
  pcRet(13.0f, 21.0f, 20.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(13.0f, 28.0f, 12.0f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.5f);
}
static void em_v200(void) {
  pcRet(0.0f, 0.0f, 64.0f, 40.0f, 0.0f, PC_C(NV_C_AJ_PECA_GRAFITE), 0.45f);
  pcRet(8.0f, 5.0f, 48.0f, 30.0f, 4.0f, PC_C(NV_C_AJ_PECA_26272E), 1.0f);
  pcRet(13.0f, 21.0f, 20.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(13.0f, 28.0f, 12.0f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.5f);
}
static void em_v201(void) {
  pcRet(0.0f, 0.0f, 64.0f, 40.0f, 0.0f, PC_C(NV_C_AJ_PECA_101116), 1.0f);
  pcLuz(42.0f, 34.0f, 32.0f, PC_C(NV_C_ACCENT), 0.8f);
  pcRet(13.0f, 21.0f, 20.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(13.0f, 28.0f, 12.0f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.5f);
}
static void em_v202(void) {
  pcRet(9.0f, 4.0f, 46.0f, 13.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.527f);
  pcRet(9.0f, 19.0f, 10.0f, 17.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(21.0f, 19.0f, 10.0f, 17.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(33.0f, 19.0f, 10.0f, 17.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(45.0f, 19.0f, 10.0f, 17.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.35f);
}
static void em_v203(void) {
  pcRet(9.0f, 4.0f, 46.0f, 20.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.527f);
  pcRet(9.0f, 26.0f, 10.0f, 10.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(21.0f, 26.0f, 10.0f, 10.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(33.0f, 26.0f, 10.0f, 10.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(45.0f, 26.0f, 10.0f, 10.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.35f);
}
static void em_v204(void) {
  pcRet(9.0f, 4.0f, 46.0f, 28.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.527f);
  pcRet(9.0f, 34.0f, 10.0f, 3.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(21.0f, 34.0f, 10.0f, 3.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(33.0f, 34.0f, 10.0f, 3.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(45.0f, 34.0f, 10.0f, 3.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.35f);
}
static void em_v205(void) {
  pcTexto(2.0f, 11.53f, 60.0f, "Aa", 14.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v206(void) {
  pcTexto(2.0f, 5.48f, 60.0f, "Aa", 24.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v207(void) {
  pcRet(4.0f, 8.0f, 18.0f, 24.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.3f);
  pcRet(42.0f, 8.0f, 18.0f, 24.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.95f);
  pcTraco("M26 20H38M34 16L38 20L34 24", PC_C(NV_C_GLASS_FG), 2.2f, 1.0f);
}
static void em_v208(void) {
  pcRet(12.0f, 8.0f, 26.0f, 24.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcRet(26.0f, 8.0f, 26.0f, 24.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.6f);
}
static void em_v209(void) {
  pcRet(9.0f, 8.0f, 22.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(9.0f, 18.0f, 10.0f, 16.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.42f);
  pcRet(21.0f, 18.0f, 10.0f, 16.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.42f);
  pcRet(33.0f, 18.0f, 10.0f, 16.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.42f);
  pcRet(45.0f, 18.0f, 10.0f, 16.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.42f);
}
static void em_v210(void) {
  pcRet(9.0f, 5.0f, 26.0f, 9.0f, 4.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(14.0f, 8.3f, 14.0f, 2.4f, 1.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f);
  pcRet(9.0f, 18.0f, 10.0f, 16.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.42f);
  pcRet(21.0f, 18.0f, 10.0f, 16.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.42f);
  pcRet(33.0f, 18.0f, 10.0f, 16.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.42f);
  pcRet(45.0f, 18.0f, 10.0f, 16.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.42f);
}
static void em_v211(void) {
  pcRet(9.0f, 5.0f, 40.0f, 8.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(9.0f, 18.0f, 10.0f, 16.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.42f);
  pcRet(21.0f, 18.0f, 10.0f, 16.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.42f);
  pcRet(33.0f, 18.0f, 10.0f, 16.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.42f);
  pcRet(45.0f, 18.0f, 10.0f, 16.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.42f);
}
static void em_v212(void) {
  pcRet(9.0f, 5.5f, 3.0f, 9.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(15.0f, 8.0f, 22.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(9.0f, 18.0f, 10.0f, 16.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.42f);
  pcRet(21.0f, 18.0f, 10.0f, 16.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.42f);
  pcRet(33.0f, 18.0f, 10.0f, 16.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.42f);
  pcRet(45.0f, 18.0f, 10.0f, 16.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.42f);
}
static void em_v213(void) {
  pcIcone("aj_drama", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v214(void) {
  pcRet(0.0f, 0.0f, 64.0f, 40.0f, 0.0f, PC_C(NV_C_AJ_PECA_GRAFITE), 0.45f);
  pcRet(8.0f, 5.0f, 48.0f, 30.0f, 4.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f);
  pcRet(13.0f, 21.0f, 20.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(13.0f, 28.0f, 12.0f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.5f);
}
static void em_v215(void) {
  pcRet(0.0f, 0.0f, 64.0f, 40.0f, 0.0f, PC_C(NV_C_AJ_PECA_101116), 1.0f);
  pcLuz(32.0f, 20.0f, 30.0f, PC_C(NV_C_AJ_MARCA_STALKER), 1.0f);
  pcDisco(32.0f, 20.0f, 5.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v216(void) {
  pcRet(6.0f, 6.0f, 15.0f, 28.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.558f);
  pcRet(24.5f, 6.0f, 15.0f, 28.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.55f);
  pcRet(43.0f, 6.0f, 15.0f, 28.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.28f);
}
static void em_v217(void) {
  pcArea("M32 7L44 14.500H20Z", PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(23.0f, 17.0f, 4.0f, 11.0f, 1.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(30.0f, 17.0f, 4.0f, 11.0f, 1.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(37.0f, 17.0f, 4.0f, 11.0f, 1.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(20.0f, 30.0f, 24.0f, 3.5f, 1.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v218(void) {
  pcRet(6.0f, 15.0f, 18.0f, 10.0f, 5.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(27.0f, 15.0f, 13.0f, 10.0f, 5.0f, PC_C(NV_C_GLASS_FG), 0.3f);
  pcRet(43.0f, 15.0f, 15.0f, 10.0f, 5.0f, PC_C(NV_C_GLASS_FG), 0.3f);
}
static void em_v219(void) {
  pcRet(12.0f, 6.0f, 40.0f, 9.0f, 3.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(12.0f, 18.0f, 40.0f, 16.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcTraco("M44 9.500L46.500 12L49 9.500", PC_C(NV_C_AJ_FOCO_TINTA), 1.5f, 1.0f);
}
static void em_v220(void) {
  pcRet(12.0f, 14.0f, 40.0f, 12.0f, 6.0f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(15.0f, 16.5f, 14.0f, 7.0f, 3.5f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v221(void) {
  pcRet(14.0f, 6.0f, 36.0f, 20.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.35f);
  pcDisco(25.0f, 32.0f, 2.2f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcDisco(32.0f, 32.0f, 2.8f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcDisco(39.0f, 32.0f, 2.2f, PC_C(NV_C_GLASS_FG), 0.4f);
}
static void em_v222(void) {
  pcRet(9.0f, 4.0f, 46.0f, 32.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcRet(13.0f, 7.0f, 12.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(28.0f, 7.0f, 9.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcRet(40.0f, 7.0f, 11.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcRet(13.0f, 15.0f, 38.0f, 17.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.2f);
}
static void em_v223(void) {
  pcIcone("aj_flame", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v224(void) {
  pcIcone("aj_calendar-days", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v225(void) {
  pcIcone("aj_users-round", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v226(void) {
  pcIcone("aj_star-off", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v227(void) {
  pcRet(20.0f, 4.0f, 24.0f, 32.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcDisco(41.0f, 9.0f, 7.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcTraco("M38 9.200L40.400 11.500L44.200 7", PC_C(NV_C_AJ_FOCO_TINTA), 1.8f, 1.0f);
}
static void em_v228(void) {
  pcRet(14.0f, 4.0f, 36.0f, 32.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(14.0f, 26.0f, 36.0f, 10.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.62f);
  pcRet(21.0f, 29.5f, 22.0f, 3.0f, 1.5f, PC_C(NV_C_AJ_FOCO_TINTA), 0.7f);
}
static void em_v229(void) {
  pcTraco("M6 20H58", PC_C(NV_C_GLASS_FG), 2.0f, 0.4f);
  pcDisco(14.0f, 20.0f, 4.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcDisco(32.0f, 20.0f, 5.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcDisco(50.0f, 20.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.6f);
}
static void em_v230(void) {
  pcRet(9.0f, 18.0f, 14.0f, 16.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.6f);
  pcRet(25.0f, 8.0f, 14.0f, 26.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.62f);
  pcRet(41.0f, 23.0f, 14.0f, 11.0f, 2.5f, PC_C(NV_C_GLASS_FG), 0.4f);
}
static void em_v231(void) {
  pcRet(8.0f, 8.0f, 11.0f, 18.0f, 2.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(21.0f, 10.0f, 11.0f, 18.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.8f);
  pcRet(34.0f, 12.0f, 11.0f, 18.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.6f);
  pcRet(47.0f, 14.0f, 11.0f, 18.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcTraco("M9 36H54", PC_C(NV_C_GLASS_FG), 2.0f, 0.5f);
}
static void em_v232(void) {
  pcIcone("aj_calendar-range", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v233(void) {
  pcRet(7.0f, 5.0f, 22.0f, 30.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.558f);
  pcRet(32.0f, 5.0f, 25.0f, 13.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.8f);
  pcRet(32.0f, 21.0f, 11.0f, 14.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(46.0f, 21.0f, 11.0f, 14.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.3f);
}
static void em_v234(void) {
  pcRet(6.0f, 11.0f, 11.0f, 18.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.3f);
  pcRet(20.0f, 5.0f, 24.0f, 30.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.558f);
  pcRet(47.0f, 11.0f, 11.0f, 18.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.3f);
}
static void em_v235(void) {
  pcRet(5.0f, 10.0f, 9.0f, 20.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(12.0f, 8.0f, 10.0f, 24.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcRet(20.0f, 4.0f, 24.0f, 32.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.558f);
  pcRet(42.0f, 8.0f, 10.0f, 24.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcRet(50.0f, 10.0f, 9.0f, 20.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.25f);
}
static void em_v236(void) {
  pcIcone("aj_play", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v237(void) {
  pcRet(8.0f, 7.0f, 28.0f, 18.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.558f);
  pcRet(8.0f, 29.0f, 28.0f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.3f);
  pcRet(8.0f, 29.0f, 16.0f, 3.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(41.0f, 7.0f, 17.0f, 18.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.25f);
}
static void em_v238(void) {
  pcRet(6.0f, 10.0f, 52.0f, 20.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.2f);
  pcRet(6.0f, 10.0f, 22.0f, 20.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.558f);
  pcRet(32.0f, 15.0f, 20.0f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(32.0f, 22.0f, 14.0f, 3.0f, 1.5f, PC_C(NV_C_ACCENT), 1.0f);
}
static void em_v239(void) {
  pcRet(10.0f, 4.0f, 20.0f, 28.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.558f);
  pcRet(10.0f, 34.0f, 20.0f, 2.6f, 1.3f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(34.0f, 4.0f, 20.0f, 28.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.25f);
}
static void em_v240(void) {
  pcIcone("aj_calendar-clock", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v241(void) {
  pcRet(0.0f, 0.0f, 64.0f, 40.0f, 0.0f, PC_C(NV_C_AJ_MARCA_TRAKT), 0.85f);
  pcDisco(32.0f, 20.0f, 11.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcTraco("M26.500 20.500L30.500 24.500L38 16", PC_C(NV_C_AJ_MARCA_TRAKT), 2.8f, 1.0f);
}
static void em_v242(void) {
  pcRet(0.0f, 0.0f, 64.0f, 40.0f, 0.0f, PC_C(NV_C_AJ_PECA_101116), 1.0f);
  pcTexto(2.0f, 5.48f, 60.0f, "S", 24.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v243(void) {
  pcRet(9.0f, 4.0f, 46.0f, 32.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcRet(11.0f, 6.0f, 7.0f, 28.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.9f);
  pcRet(21.0f, 8.0f, 31.0f, 24.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.2f);
}
static void em_v244(void) {
  pcRet(9.0f, 4.0f, 46.0f, 32.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcRet(15.0f, 7.0f, 34.0f, 5.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.9f);
  pcRet(12.0f, 15.0f, 40.0f, 18.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.2f);
}
static void em_v245(void) {
  pcRet(9.0f, 4.0f, 46.0f, 32.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcRet(11.0f, 6.0f, 6.0f, 28.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.9f);
  pcRet(20.0f, 8.0f, 32.0f, 24.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.2f);
}
static void em_v246(void) {
  pcRet(9.0f, 4.0f, 46.0f, 32.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcRet(11.0f, 6.0f, 17.0f, 28.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.9f);
  pcRet(31.0f, 8.0f, 21.0f, 24.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.2f);
}
static void em_v247(void) {
  pcIcone("aj_mic", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v248(void) {
  pcIcone("aj_mic-off", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v249(void) {
  pcRet(0.0f, 0.0f, 6.0f, 40.0f, 0.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcRet(11.0f, 0.0f, 6.0f, 40.0f, 0.0f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcRet(22.0f, 0.0f, 6.0f, 40.0f, 0.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcRet(33.0f, 0.0f, 6.0f, 40.0f, 0.0f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcRet(44.0f, 0.0f, 6.0f, 40.0f, 0.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcRet(55.0f, 0.0f, 6.0f, 40.0f, 0.0f, PC_C(NV_C_GLASS_FG), 0.4f);
}
static void em_v250(void) {
  pcIcone("aj_lightbulb", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v251(void) {
  pcIcone("aj_spotlight", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v252(void) {
  pcDisco(22.325f, 20.0f, 4.5f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcDisco(32.0f, 20.0f, 4.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcDisco(41.675f, 20.0f, 4.5f, PC_C(NV_C_GLASS_FG), 0.45f);
}
static void em_v253(void) {
  pcDisco(18.025f, 20.0f, 6.5f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcDisco(32.0f, 20.0f, 6.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcDisco(45.975f, 20.0f, 6.5f, PC_C(NV_C_GLASS_FG), 0.45f);
}
static void em_v254(void) {
  pcDisco(12.65f, 20.0f, 9.0f, PC_C(NV_C_GLASS_FG), 0.45f);
  pcDisco(32.0f, 20.0f, 9.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcDisco(51.35f, 20.0f, 9.0f, PC_C(NV_C_GLASS_FG), 0.45f);
}
static void em_v255(void) {
  pcRet(22.0f, 14.0f, 20.0f, 12.0f, 2.0f, PC_C(NV_C_ACCENT), 0.9f);
}
static void em_v256(void) {
  pcRet(16.0f, 10.0f, 32.0f, 20.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.558f);
}
static void em_v257(void) {
  pcRet(9.0f, 5.0f, 46.0f, 30.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.558f);
}
static void em_v258(void) {
  pcDisco(13.5f, 20.0f, 8.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcDisco(32.0f, 20.0f, 8.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcDisco(50.5f, 20.0f, 8.0f, PC_C(NV_C_GOLD), 1.0f);
}
static void em_v259(void) {
  pcDisco(13.5f, 20.0f, 8.0f, PC_C(NV_C_AJ_PECA_PASTEL), 1.0f);
  pcDisco(32.0f, 20.0f, 8.0f, PC_C(NV_C_AJ_PECA_8FB8FF), 1.0f);
  pcDisco(50.5f, 20.0f, 8.0f, PC_C(NV_C_AJ_PECA_B8D995), 1.0f);
}
static void em_v260(void) {
  pcRet(0.0f, 0.0f, 64.0f, 40.0f, 0.0f, PC_C(NV_C_AJ_PECA_101116), 1.0f);
  pcLuz(10.0f, 6.0f, 46.0f, PC_C(NV_C_AJ_PECA_8FB8FF), 0.9f);
  pcRet(13.0f, 8.0f, 38.0f, 24.0f, 6.0f, PC_C(NV_C_GLASS_FG), 0.24f);
}
static void em_v261(void) {
  pcRet(0.0f, 0.0f, 64.0f, 40.0f, 0.0f, PC_C(NV_C_AJ_PECA_101116), 1.0f);
  pcLuz(14.0f, 10.0f, 34.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcLuz(50.0f, 30.0f, 34.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
  pcRet(12.0f, 9.0f, 40.0f, 22.0f, 6.0f, PC_C(NV_C_GLASS_FG), 0.3f);
}
static void em_v262(void) {
  pcRet(12.0f, 9.0f, 40.0f, 22.0f, 6.0f, PC_C(NV_C_AJ_PECA_5C6270), 1.0f);
}
static void em_v263(void) {
  pcRet(9.0f, 11.0f, 46.0f, 18.0f, 6.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(16.0f, 18.0f, 24.0f, 4.0f, 2.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f);
}
static void em_v264(void) {
  pcRet(18.0f, 6.0f, 28.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.32f);
  pcRet(11.0f, 16.5f, 42.0f, 7.0f, 3.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(18.0f, 30.0f, 28.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.32f);
}
static void em_v265(void) {
  pcLuz(64.0f, 20.0f, 74.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 1.0f);
}
static void em_v266(void) {
  pcRet(0.0f, 0.0f, 16.2f, 40.0f, 0.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.1f);
  pcRet(16.0f, 0.0f, 16.2f, 40.0f, 0.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.35f);
  pcRet(32.0f, 0.0f, 16.2f, 40.0f, 0.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.6f);
  pcRet(48.0f, 0.0f, 16.2f, 40.0f, 0.0f, PC_C(NV_C_AJ_MARCA_XTREAM), 0.85f);
}
static void em_v267(void) {
  pcIcone("aj_gauge", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v268(void) {
  pcRet(12.0f, 12.0f, 40.0f, 3.6f, 1.8f, PC_C(NV_C_GLASS_FG), 0.6f);
  pcRet(12.0f, 18.0f, 40.0f, 3.6f, 1.8f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(12.0f, 24.0f, 40.0f, 3.6f, 1.8f, PC_C(NV_C_GLASS_FG), 0.6f);
}
static void em_v269(void) {
  pcRet(12.0f, 9.0f, 40.0f, 3.6f, 1.8f, PC_C(NV_C_GLASS_FG), 0.6f);
  pcRet(12.0f, 18.0f, 40.0f, 3.6f, 1.8f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(12.0f, 27.0f, 40.0f, 3.6f, 1.8f, PC_C(NV_C_GLASS_FG), 0.6f);
}
static void em_v270(void) {
  pcRet(12.0f, 6.0f, 40.0f, 3.6f, 1.8f, PC_C(NV_C_GLASS_FG), 0.6f);
  pcRet(12.0f, 18.0f, 40.0f, 3.6f, 1.8f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(12.0f, 30.0f, 40.0f, 3.6f, 1.8f, PC_C(NV_C_GLASS_FG), 0.6f);
}
static void em_v271(void) {
  pcRet(6.0f, 6.0f, 9.0f, 28.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcRet(18.0f, 6.0f, 17.0f, 28.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.9f);
  pcRet(38.0f, 6.0f, 20.0f, 28.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.558f);
}
static void em_v272(void) {
  pcRet(12.0f, 6.0f, 40.0f, 8.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(12.0f, 16.0f, 40.0f, 8.0f, 3.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(12.0f, 26.0f, 40.0f, 8.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.25f);
}
static void em_v273(void) {
  pcTexto(2.0f, 10.32f, 60.0f, "21:20", 16.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v274(void) {
  pcTexto(2.0f, 5.0f, 60.0f, "9:20", 16.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcTexto(2.0f, 25.0f, 60.0f, "PM", 9.0f, PC_C(NV_C_ACCENT), 1.0f, 700, 1, NULL);
}
static void em_v275(void) {
  pcTexto(2.0f, 10.32f, 60.0f, "21:20", 16.0f, PC_C(NV_C_GLASS_FG), 1.0f, 500, 1, NULL);
}
static void em_v276(void) {
  pcDisco(16.0f, 20.0f, 8.0f, PC_C(NV_C_GLASS_FG), 0.18f);
  pcDisco(26.0f, 20.0f, 8.0f, PC_C(NV_C_GLASS_FG), 0.38f);
  pcDisco(42.0f, 20.0f, 8.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v277(void) {
  pcDisco(32.0f, 20.0f, 9.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v278(void) {
  pcRet(9.0f, 5.0f, 18.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.9f);
  pcRet(9.0f, 12.0f, 46.0f, 2.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.65f);
  pcRet(9.0f, 17.0f, 36.0f, 2.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.65f);
  pcDisco(14.0f, 29.0f, 5.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcDisco(26.0f, 29.0f, 5.0f, PC_C(NV_C_GLASS_FG), 0.65f);
  pcDisco(38.0f, 29.0f, 5.0f, PC_C(NV_C_GLASS_FG), 0.65f);
  pcDisco(50.0f, 29.0f, 5.0f, PC_C(NV_C_GLASS_FG), 0.65f);
}
static void em_v279(void) {
  pcRet(8.0f, 8.0f, 14.0f, 6.0f, 3.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(25.0f, 8.0f, 14.0f, 6.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.3f);
  pcRet(42.0f, 8.0f, 14.0f, 6.0f, 3.0f, PC_C(NV_C_GLASS_FG), 0.3f);
  pcRet(8.0f, 18.0f, 48.0f, 16.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.25f);
}
static void em_v280(void) {
  pcRet(8.0f, 5.0f, 48.0f, 22.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.496f);
  pcRet(18.0f, 31.0f, 28.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.9f);
}
static void em_v281(void) {
  pcRet(10.0f, 9.0f, 44.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(10.0f, 9.0f, 44.0f, 4.0f, 2.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(10.0f, 18.0f, 44.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(10.0f, 18.0f, 30.0f, 4.0f, 2.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(10.0f, 27.0f, 44.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(10.0f, 27.0f, 12.0f, 4.0f, 2.0f, PC_C(NV_C_ACCENT), 1.0f);
}
static void em_v282(void) {
  pcTraco("M8 20H56", PC_C(NV_C_GLASS_FG), 2.0f, 0.35f);
  pcDisco(10.0f, 20.0f, 3.8f, PC_C(NV_C_ACCENT), 1.0f);
  pcDisco(21.0f, 20.0f, 3.8f, PC_C(NV_C_ACCENT), 1.0f);
  pcDisco(32.0f, 20.0f, 3.8f, PC_C(NV_C_ACCENT), 1.0f);
  pcDisco(43.0f, 20.0f, 3.8f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcDisco(54.0f, 20.0f, 3.8f, PC_C(NV_C_GLASS_FG), 0.4f);
}
static void em_v283(void) {
  pcIcone("aj_blend", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v284(void) {
  pcIcone("aj_images", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v285(void) {
  pcIcone("aj_clock", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v286(void) {
  pcIcone("aj_library", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v287(void) {
  pcIcone("aj_bookmark", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v288(void) {
  pcIcone("aj_smartphone", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v289(void) {
  pcIcone("aj_keyboard", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v290(void) {
  pcIcone("aj_bot", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v291(void) {
  pcRet(0.0f, 0.0f, 64.0f, 40.0f, 0.0f, PC_C(NV_C_AJ_PECA_F5C518), 1.0f);
  pcTexto(2.0f, 10.925f, 60.0f, "IMDb", 15.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f, 700, 1, NULL);
}
static void em_v292(void) {
  pcRet(0.0f, 0.0f, 64.0f, 40.0f, 0.0f, PC_C(NV_C_AJ_PECA_01B4E4), 0.9f);
  pcTexto(2.0f, 11.53f, 60.0f, "TMDB", 14.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v293(void) {
  pcRet(0.0f, 0.0f, 64.0f, 20.0f, 0.0f, PC_C(NV_C_AJ_PECA_F5C518), 1.0f);
  pcRet(0.0f, 20.0f, 64.0f, 20.0f, 0.0f, PC_C(NV_C_AJ_PECA_01B4E4), 1.0f);
  pcTexto(2.0f, 3.5f, 60.0f, "IMDb", 11.0f, PC_C(NV_C_AJ_FOCO_TINTA), 1.0f, 700, 1, NULL);
  pcTexto(2.0f, 23.5f, 60.0f, "TMDB", 11.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v294(void) {
  pcIcone("aj_palette", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v295(void) {
  pcIcone("aj_cherry", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v296(void) {
  pcIcone("aj_plus", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v297(void) {
  pcIcone("aj_link", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v298(void) {
  pcIcone("aj_maximize", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v299(void) {
  pcRet(6.0f, 11.0f, 11.0f, 18.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(20.0f, 6.0f, 30.0f, 28.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.558f);
  pcArea("M31 14L41 20L31 26Z", PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(53.0f, 11.0f, 8.0f, 18.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.25f);
}
static void em_v300(void) {
  pcTexto(2.0f, 4.5f, 60.0f, "4K+", 16.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
  pcRet(15.0f, 28.0f, 7.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(24.0f, 28.0f, 7.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(33.0f, 28.0f, 7.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(42.0f, 28.0f, 7.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v301(void) {
  pcRet(21.0f, 5.0f, 22.0f, 30.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.6f);
}
static void em_v302(void) {
  pcRet(21.0f, 5.0f, 22.0f, 30.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.3f);
  pcBorda(21.0f, 5.0f, 22.0f, 30.0f, 3.0f, PC_C(NV_C_GLASS_FG), 2.0f, 1.0f);
}
static void em_v303(void) {
  pcRet(12.0f, 31.0f, 40.0f, 6.0f, 2.0f, PC_C(NV_C_ACCENT), 0.9f);
  pcRet(21.0f, 3.0f, 22.0f, 27.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.3f);
  pcBorda(21.0f, 3.0f, 22.0f, 27.0f, 3.0f, PC_C(NV_C_GLASS_FG), 2.0f, 1.0f);
}
static void em_v304(void) {
  pcRet(0.0f, 0.0f, 64.0f, 40.0f, 0.0f, PC_C(NV_C_AJ_PECA_101116), 1.0f);
  pcLuz(44.0f, 10.0f, 40.0f, PC_C(NV_C_ACCENT), 0.18f);
  pcRet(10.0f, 22.0f, 20.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(10.0f, 29.0f, 12.0f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.5f);
}
static void em_v305(void) {
  pcRet(0.0f, 0.0f, 64.0f, 40.0f, 0.0f, PC_C(NV_C_AJ_PECA_101116), 1.0f);
  pcLuz(44.0f, 10.0f, 40.0f, PC_C(NV_C_ACCENT), 0.42f);
  pcRet(10.0f, 22.0f, 20.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(10.0f, 29.0f, 12.0f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.5f);
}
static void em_v306(void) {
  pcRet(0.0f, 0.0f, 64.0f, 40.0f, 0.0f, PC_C(NV_C_AJ_PECA_101116), 1.0f);
  pcLuz(44.0f, 10.0f, 40.0f, PC_C(NV_C_ACCENT), 0.7f);
  pcRet(10.0f, 22.0f, 20.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(10.0f, 29.0f, 12.0f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.5f);
}
static void em_v307(void) {
  pcRet(0.0f, 0.0f, 64.0f, 40.0f, 0.0f, PC_C(NV_C_AJ_PECA_101116), 1.0f);
  pcLuz(44.0f, 10.0f, 40.0f, PC_C(NV_C_ACCENT), 1.0f);
  pcRet(10.0f, 22.0f, 20.0f, 4.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(10.0f, 29.0f, 12.0f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.5f);
}
static void em_v308(void) {
  pcTexto(2.0f, 8.5f, 60.0f, "Aa", 19.0f, PC_C(NV_C_GLASS_FG), 0.4f, 700, 1, NULL);
}
static void em_v309(void) {
  pcTexto(2.0f, 8.5f, 60.0f, "Aa", 19.0f, PC_C(NV_C_GLASS_FG), 0.62f, 700, 1, NULL);
}
static void em_v310(void) {
  pcTexto(2.0f, 8.5f, 60.0f, "Aa", 19.0f, PC_C(NV_C_GLASS_FG), 0.82f, 700, 1, NULL);
}
static void em_v311(void) {
  pcTexto(2.0f, 8.5f, 60.0f, "Aa", 19.0f, PC_C(NV_C_GLASS_FG), 1.0f, 700, 1, NULL);
}
static void em_v312(void) {
  pcIcone("aj_feather", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v313(void) {
  pcIcone("aj_scaling", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v314(void) {
  pcIcone("aj_zoom-in", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v315(void) {
  pcIcone("aj_sparkle", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v316(void) {
  pcIcone("aj_cpu", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v317(void) {
  pcIcone("aj_waves", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v318(void) {
  pcRet(8.0f, 4.0f, 14.5f, 14.5f, 1.0f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(24.0f, 4.0f, 14.5f, 14.5f, 1.0f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcRet(40.0f, 4.0f, 14.5f, 14.5f, 1.0f, PC_C(NV_C_GLASS_FG), 0.85f);
  pcRet(8.0f, 20.0f, 14.5f, 14.5f, 1.0f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(24.0f, 20.0f, 14.5f, 14.5f, 1.0f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(40.0f, 20.0f, 14.5f, 14.5f, 1.0f, PC_C(NV_C_GLASS_FG), 0.4f);
}
static void em_v319(void) {
  pcRet(8.0f, 4.0f, 8.1f, 9.1667f, 1.0f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(17.6f, 4.0f, 8.1f, 9.1667f, 1.0f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcRet(27.2f, 4.0f, 8.1f, 9.1667f, 1.0f, PC_C(NV_C_GLASS_FG), 0.85f);
  pcRet(36.8f, 4.0f, 8.1f, 9.1667f, 1.0f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(46.4f, 4.0f, 8.1f, 9.1667f, 1.0f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(8.0f, 14.6667f, 8.1f, 9.1667f, 1.0f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(17.6f, 14.6667f, 8.1f, 9.1667f, 1.0f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(27.2f, 14.6667f, 8.1f, 9.1667f, 1.0f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcRet(36.8f, 14.6667f, 8.1f, 9.1667f, 1.0f, PC_C(NV_C_GLASS_FG), 0.85f);
  pcRet(46.4f, 14.6667f, 8.1f, 9.1667f, 1.0f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(8.0f, 25.3333f, 8.1f, 9.1667f, 1.0f, PC_C(NV_C_GLASS_FG), 0.85f);
  pcRet(17.6f, 25.3333f, 8.1f, 9.1667f, 1.0f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(27.2f, 25.3333f, 8.1f, 9.1667f, 1.0f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(36.8f, 25.3333f, 8.1f, 9.1667f, 1.0f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcRet(46.4f, 25.3333f, 8.1f, 9.1667f, 1.0f, PC_C(NV_C_GLASS_FG), 0.85f);
}
static void em_v320(void) {
  pcRet(8.0f, 4.0f, 5.3571f, 6.5f, 1.0f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(14.8571f, 4.0f, 5.3571f, 6.5f, 1.0f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcRet(21.7143f, 4.0f, 5.3571f, 6.5f, 1.0f, PC_C(NV_C_GLASS_FG), 0.85f);
  pcRet(28.5714f, 4.0f, 5.3571f, 6.5f, 1.0f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(35.4286f, 4.0f, 5.3571f, 6.5f, 1.0f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(42.2857f, 4.0f, 5.3571f, 6.5f, 1.0f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcRet(49.1429f, 4.0f, 5.3571f, 6.5f, 1.0f, PC_C(NV_C_GLASS_FG), 0.85f);
  pcRet(8.0f, 12.0f, 5.3571f, 6.5f, 1.0f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(14.8571f, 12.0f, 5.3571f, 6.5f, 1.0f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(21.7143f, 12.0f, 5.3571f, 6.5f, 1.0f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcRet(28.5714f, 12.0f, 5.3571f, 6.5f, 1.0f, PC_C(NV_C_GLASS_FG), 0.85f);
  pcRet(35.4286f, 12.0f, 5.3571f, 6.5f, 1.0f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(42.2857f, 12.0f, 5.3571f, 6.5f, 1.0f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(49.1429f, 12.0f, 5.3571f, 6.5f, 1.0f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcRet(8.0f, 20.0f, 5.3571f, 6.5f, 1.0f, PC_C(NV_C_GLASS_FG), 0.85f);
  pcRet(14.8571f, 20.0f, 5.3571f, 6.5f, 1.0f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(21.7143f, 20.0f, 5.3571f, 6.5f, 1.0f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(28.5714f, 20.0f, 5.3571f, 6.5f, 1.0f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcRet(35.4286f, 20.0f, 5.3571f, 6.5f, 1.0f, PC_C(NV_C_GLASS_FG), 0.85f);
  pcRet(42.2857f, 20.0f, 5.3571f, 6.5f, 1.0f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(49.1429f, 20.0f, 5.3571f, 6.5f, 1.0f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(8.0f, 28.0f, 5.3571f, 6.5f, 1.0f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcRet(14.8571f, 28.0f, 5.3571f, 6.5f, 1.0f, PC_C(NV_C_GLASS_FG), 0.85f);
  pcRet(21.7143f, 28.0f, 5.3571f, 6.5f, 1.0f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(28.5714f, 28.0f, 5.3571f, 6.5f, 1.0f, PC_C(NV_C_GLASS_FG), 0.25f);
  pcRet(35.4286f, 28.0f, 5.3571f, 6.5f, 1.0f, PC_C(NV_C_GLASS_FG), 0.4f);
  pcRet(42.2857f, 28.0f, 5.3571f, 6.5f, 1.0f, PC_C(NV_C_GLASS_FG), 0.85f);
  pcRet(49.1429f, 28.0f, 5.3571f, 6.5f, 1.0f, PC_C(NV_C_GLASS_FG), 0.5f);
}
static void em_v321(void) {
  pcIcone("aj_usb", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v322(void) {
  pcIcone("aj_ban", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v323(void) {
  pcIcone("aj_hard-drive", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v324(void) {
  pcRet(9.0f, 4.0f, 46.0f, 32.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcRet(40.0f, 7.0f, 12.0f, 5.0f, 2.0f, PC_C(NV_C_ACCENT), 0.9f);
}
static void em_v325(void) {
  pcRet(9.0f, 4.0f, 46.0f, 32.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcRet(33.0f, 7.0f, 19.0f, 10.0f, 2.0f, PC_C(NV_C_ACCENT), 0.9f);
}
static void em_v326(void) {
  pcRet(9.0f, 4.0f, 46.0f, 32.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcRet(26.0f, 7.0f, 26.0f, 18.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.558f);
}
static void em_v327(void) {
  pcIcone("aj_bell-off", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v328(void) {
  pcIcone("aj_bell-ring", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v329(void) {
  pcIcone("aj_hexagon", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v330(void) {
  pcIcone("aj_sun-medium", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v331(void) {
  pcRet(9.0f, 4.0f, 46.0f, 32.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcRet(13.0f, 18.0f, 38.0f, 2.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.9f);
  pcDisco(37.0f, 26.0f, 2.4f, PC_C(NV_C_ACCENT), 1.0f);
  pcDisco(43.0f, 26.0f, 2.4f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcDisco(49.0f, 26.0f, 2.4f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v332(void) {
  pcRet(9.0f, 4.0f, 46.0f, 32.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcRet(13.0f, 18.0f, 38.0f, 2.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.9f);
  pcDisco(15.0f, 26.0f, 2.4f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcDisco(21.0f, 26.0f, 2.4f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcDisco(27.0f, 26.0f, 2.4f, PC_C(NV_C_ACCENT), 1.0f);
}
static void em_v333(void) {
  pcRet(9.0f, 4.0f, 46.0f, 32.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcRet(13.0f, 18.0f, 38.0f, 2.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.9f);
  pcRet(15.0f, 24.0f, 15.0f, 4.0f, 2.0f, PC_C(NV_C_ACCENT), 0.9f);
  pcDisco(37.0f, 26.0f, 2.4f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcDisco(43.0f, 26.0f, 2.4f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcDisco(49.0f, 26.0f, 2.4f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v334(void) {
  pcRet(9.0f, 4.0f, 46.0f, 32.0f, 4.0f, PC_C(NV_C_GLASS_FG), 0.16f);
  pcRet(13.0f, 18.0f, 38.0f, 2.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.9f);
  pcRet(35.0f, 11.0f, 15.0f, 4.0f, 2.0f, PC_C(NV_C_ACCENT), 0.9f);
  pcDisco(37.0f, 26.0f, 2.4f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcDisco(43.0f, 26.0f, 2.4f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcDisco(49.0f, 26.0f, 2.4f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v335(void) {
  pcIcone("aj_hand", 20.0f, 8.0f, 24.0f, PC_C(NV_C_GLASS_FG), 1.0f);
}
static void em_v336(void) {
  pcRet(5.0f, 8.0f, 16.0f, 24.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(24.0f, 8.0f, 16.0f, 24.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(43.0f, 8.0f, 16.0f, 24.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.5f);
}
static void em_v337(void) {
  pcRet(12.0f, 8.0f, 18.0f, 14.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(12.0f, 24.0f, 11.0f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(12.0f, 30.0f, 16.0f, 2.0f, 1.0f, PC_C(NV_C_GLASS_FG), 0.75f);
  pcRet(34.0f, 8.0f, 18.0f, 14.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(34.0f, 24.0f, 11.0f, 3.0f, 1.5f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(34.0f, 30.0f, 16.0f, 2.0f, 1.0f, PC_C(NV_C_GLASS_FG), 0.5f);
}
static void em_v338(void) {
  pcRet(20.0f, 4.0f, 24.0f, 32.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(23.0f, 18.0f, 12.0f, 4.0f, 2.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.9f);
  pcRet(23.0f, 25.0f, 18.0f, 2.0f, 1.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.8f);
  pcRet(23.0f, 29.0f, 14.0f, 2.0f, 1.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.8f);
}
static void em_v339(void) {
  pcRet(6.0f, 13.25f, 24.0f, 13.5f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(34.0f, 13.25f, 24.0f, 13.5f, 2.0f, PC_C(NV_C_GLASS_FG), 0.5f);
}
static void em_v340(void) {
  pcRet(8.0f, 6.5f, 48.0f, 27.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.9f);
  pcRet(12.0f, 25.0f, 28.0f, 4.0f, 2.0f, PC_C(NV_C_AJ_FOCO_TINTA), 0.9f);
}
static void em_v341(void) {
  pcRet(14.0f, 6.5f, 36.0f, 27.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.9f);
  pcDisco(41.0f, 13.0f, 2.5f, PC_C(NV_C_AJ_FOCO_TINTA), 0.8f);
  pcArea("M18 30L28 17L35 25L39 21L46 30Z", PC_C(NV_C_AJ_FOCO_TINTA), 0.8f);
}
static void em_v342(void) {
  pcRet(5.0f, 14.0f, 8.0f, 12.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.5f);
  pcRet(16.0f, 11.0f, 32.0f, 18.0f, 2.0f, PC_C(NV_C_GLASS_FG), 1.0f);
  pcRet(51.0f, 14.0f, 8.0f, 12.0f, 2.0f, PC_C(NV_C_GLASS_FG), 0.5f);
}
static const struct { const char *nome; void (*pintar)(void); } EMBLEMAS[] = {
  { "fcache", em_fcache },
  { "fres", em_fres },
  { "fquali", em_fquali },
  { "ftam", em_ftam },
  { "fvis", em_fvis },
  { "fsom", em_fsom },
  { "fcanais", em_fcanais },
  { "fcodec", em_fcodec },
  { "flingua", em_flingua },
  { "fgrupo", em_fgrupo },
  { "imagemsom", em_imagemsom },
  { "regras", em_regras },
  { "repetir", em_repetir },
  { "buscarfonte", em_buscarfonte },
  { "regex", em_regex },
  { "rapido", em_rapido },
  { "esconder", em_esconder },
  { "cartaofonte", em_cartaofonte },
  { "pausa", em_pausa },
  { "pular", em_pular },
  { "cenas", em_cenas },
  { "abertura", em_abertura },
  { "fim", em_fim },
  { "teclasplayer", em_teclasplayer },
  { "miniaturas", em_miniaturas },
  { "openseek", em_openseek },
  { "acertar", em_acertar },
  { "somtv", em_somtv },
  { "outroaudio", em_outroaudio },
  { "imagemtv", em_imagemtv },
  { "memoria", em_memoria },
  { "outroplayer", em_outroplayer },
  { "p2p", em_p2p },
  { "idiomas", em_idiomas },
  { "legauto", em_legauto },
  { "sincronia", em_sincronia },
  { "leg1", em_leg1 },
  { "leg2", em_leg2 },
  { "addons", em_addons },
  { "falha", em_falha },
  { "debrid", em_debrid },
  { "servidores", em_servidores },
  { "contatv", em_contatv },
  { "xtream", em_xtream },
  { "stalker", em_stalker },
  { "m3u", em_m3u },
  { "programacao", em_programacao },
  { "guia", em_guia },
  { "esportes", em_esportes },
  { "teclasguia", em_teclasguia },
  { "armusos", em_armusos },
  { "armliberar", em_armliberar },
  { "armazenamento", em_armazenamento },
  { "gravacao", em_gravacao },
  { "gravrede", em_gravrede },
  { "tailnet", em_tailnet },
  { "equipamentos", em_equipamentos },
  { "canal", em_canal },
  { "layout", em_layout },
  { "destaque", em_destaque },
  { "dadosdestaque", em_dadosdestaque },
  { "fileiras", em_fileiras },
  { "oqueentra", em_oqueentra },
  { "nocartaz", em_nocartaz },
  { "colecoes", em_colecoes },
  { "continuar", em_continuar },
  { "regrascw", em_regrascw },
  { "barra", em_barra },
  { "atalhos", em_atalhos },
  { "perfis", em_perfis },
  { "cores", em_cores },
  { "texto", em_texto },
  { "movimento", em_movimento },
  { "estilopagina", em_estilopagina },
  { "logo", em_logo },
  { "descanso", em_descanso },
  { "modo", em_modo },
  { "pagtitulo", em_pagtitulo },
  { "notas", em_notas },
  { "ordemnotas", em_ordemnotas },
  { "mdblist", em_mdblist },
  { "dados", em_dados },
  { "dadosextra", em_dadosextra },
  { "cartazfoco", em_cartazfoco },
  { "forma", em_forma },
  { "camadas", em_camadas },
  { "posteres", em_posteres },
  { "trailers", em_trailers },
  { "somtrailer", em_somtrailer },
  { "perfil", em_perfil },
  { "trakt", em_trakt },
  { "conquistas", em_conquistas },
  { "enquete", em_enquete },
  { "celulares", em_celulares },
  { "sessao", em_sessao },
  { "servidor", em_servidor },
  { "tela", em_tela },
  { "diagnostico", em_diagnostico },
  { "ajuda", em_ajuda },
  { "farol", em_farol },
  { "sense", em_sense },
  { "app", em_app },
  { "registro", em_registro },
  { "pin", em_pin },
  { "limites", em_limites },
  { "cartoes", em_cartoes },
  { "leg1b", em_leg1 },
  { "v0", em_v0 },
  { "v1", em_v1 },
  { "v2", em_v2 },
  { "v3", em_v3 },
  { "v4", em_v4 },
  { "v5", em_v5 },
  { "v6", em_v6 },
  { "v7", em_v7 },
  { "v8", em_v8 },
  { "v9", em_v9 },
  { "v10", em_v10 },
  { "v11", em_v11 },
  { "v12", em_v12 },
  { "v13", em_v13 },
  { "v14", em_v14 },
  { "v15", em_v15 },
  { "v16", em_v16 },
  { "v17", em_v17 },
  { "v18", em_v18 },
  { "v19", em_v19 },
  { "v20", em_v20 },
  { "v21", em_v21 },
  { "v22", em_v22 },
  { "v23", em_v23 },
  { "v24", em_v24 },
  { "v25", em_v25 },
  { "v26", em_v26 },
  { "v27", em_v27 },
  { "v28", em_v28 },
  { "v29", em_v29 },
  { "v30", em_v30 },
  { "v31", em_v31 },
  { "v32", em_v32 },
  { "v33", em_v33 },
  { "v34", em_v34 },
  { "v35", em_v35 },
  { "v36", em_v36 },
  { "v37", em_v37 },
  { "v38", em_v38 },
  { "v39", em_v39 },
  { "v40", em_v40 },
  { "v41", em_v41 },
  { "v42", em_v42 },
  { "v43", em_v43 },
  { "v44", em_v44 },
  { "v45", em_v45 },
  { "v46", em_v46 },
  { "v47", em_v47 },
  { "v48", em_v48 },
  { "v49", em_v49 },
  { "v50", em_v50 },
  { "v51", em_v51 },
  { "v52", em_v52 },
  { "v53", em_v53 },
  { "v54", em_v54 },
  { "v55", em_v55 },
  { "v56", em_v56 },
  { "v57", em_v57 },
  { "v58", em_v58 },
  { "v59", em_v59 },
  { "v60", em_v60 },
  { "v61", em_v61 },
  { "v62", em_v62 },
  { "v63", em_v63 },
  { "v64", em_v64 },
  { "v65", em_v65 },
  { "v66", em_v66 },
  { "v67", em_v67 },
  { "v68", em_v68 },
  { "v69", em_v69 },
  { "v70", em_v70 },
  { "v71", em_v71 },
  { "v72", em_v72 },
  { "v73", em_v73 },
  { "v74", em_v74 },
  { "v75", em_v75 },
  { "v76", em_v76 },
  { "v77", em_v77 },
  { "v78", em_v78 },
  { "v79", em_v79 },
  { "v80", em_v80 },
  { "v81", em_v81 },
  { "v82", em_v82 },
  { "v83", em_v83 },
  { "v84", em_v84 },
  { "v85", em_v85 },
  { "v86", em_v86 },
  { "v87", em_v87 },
  { "v88", em_v88 },
  { "v89", em_v89 },
  { "v90", em_v90 },
  { "v91", em_v91 },
  { "v92", em_v92 },
  { "v93", em_v93 },
  { "v94", em_v94 },
  { "v95", em_v95 },
  { "v96", em_v96 },
  { "v97", em_v97 },
  { "v98", em_v98 },
  { "v99", em_v99 },
  { "v100", em_v100 },
  { "v101", em_v101 },
  { "v102", em_v102 },
  { "v103", em_v103 },
  { "v104", em_v104 },
  { "v105", em_v105 },
  { "v106", em_v106 },
  { "v107", em_v107 },
  { "v108", em_v108 },
  { "v109", em_v109 },
  { "v110", em_v110 },
  { "v111", em_v111 },
  { "v112", em_v112 },
  { "v113", em_v113 },
  { "v114", em_v114 },
  { "v115", em_v115 },
  { "v116", em_v116 },
  { "v117", em_v117 },
  { "v118", em_v118 },
  { "v119", em_v119 },
  { "v120", em_v120 },
  { "v121", em_v121 },
  { "v122", em_v122 },
  { "v123", em_v123 },
  { "v124", em_v124 },
  { "v125", em_v125 },
  { "v126", em_v126 },
  { "v127", em_v127 },
  { "v128", em_v128 },
  { "v129", em_v129 },
  { "v130", em_v130 },
  { "v131", em_v131 },
  { "v132", em_v132 },
  { "v133", em_v133 },
  { "v134", em_v134 },
  { "v135", em_v135 },
  { "v136", em_v136 },
  { "v137", em_v137 },
  { "v138", em_v138 },
  { "v139", em_v139 },
  { "v140", em_v140 },
  { "v141", em_v141 },
  { "v142", em_v142 },
  { "v143", em_v143 },
  { "v144", em_v144 },
  { "v145", em_v145 },
  { "v146", em_v146 },
  { "v147", em_v147 },
  { "v148", em_v148 },
  { "v149", em_v149 },
  { "v150", em_v150 },
  { "v151", em_v151 },
  { "v152", em_v152 },
  { "v153", em_v153 },
  { "v154", em_v154 },
  { "v155", em_v155 },
  { "v156", em_v156 },
  { "v157", em_v157 },
  { "v158", em_v158 },
  { "v159", em_v159 },
  { "v160", em_v160 },
  { "v161", em_v161 },
  { "v162", em_v162 },
  { "v163", em_v163 },
  { "v164", em_v164 },
  { "v165", em_v165 },
  { "v166", em_v166 },
  { "v167", em_v167 },
  { "v168", em_v168 },
  { "v169", em_v169 },
  { "v170", em_v170 },
  { "v171", em_v171 },
  { "v172", em_v172 },
  { "v173", em_v173 },
  { "v174", em_v174 },
  { "v175", em_v175 },
  { "v176", em_v176 },
  { "v177", em_v177 },
  { "v178", em_v178 },
  { "v179", em_v179 },
  { "v180", em_v180 },
  { "v181", em_v181 },
  { "v182", em_v182 },
  { "v183", em_v183 },
  { "v184", em_v184 },
  { "v185", em_v185 },
  { "v186", em_v186 },
  { "v187", em_v187 },
  { "v188", em_v188 },
  { "v189", em_v189 },
  { "v190", em_v190 },
  { "v191", em_v191 },
  { "v192", em_v192 },
  { "v193", em_v193 },
  { "v194", em_v194 },
  { "v195", em_v195 },
  { "v196", em_v196 },
  { "v197", em_v197 },
  { "v198", em_v198 },
  { "v199", em_v199 },
  { "v200", em_v200 },
  { "v201", em_v201 },
  { "v202", em_v202 },
  { "v203", em_v203 },
  { "v204", em_v204 },
  { "v205", em_v205 },
  { "v206", em_v206 },
  { "v207", em_v207 },
  { "v208", em_v208 },
  { "v209", em_v209 },
  { "v210", em_v210 },
  { "v211", em_v211 },
  { "v212", em_v212 },
  { "v213", em_v213 },
  { "v214", em_v214 },
  { "v215", em_v215 },
  { "v216", em_v216 },
  { "v217", em_v217 },
  { "v218", em_v218 },
  { "v219", em_v219 },
  { "v220", em_v220 },
  { "v221", em_v221 },
  { "v222", em_v222 },
  { "v223", em_v223 },
  { "v224", em_v224 },
  { "v225", em_v225 },
  { "v226", em_v226 },
  { "v227", em_v227 },
  { "v228", em_v228 },
  { "v229", em_v229 },
  { "v230", em_v230 },
  { "v231", em_v231 },
  { "v232", em_v232 },
  { "v233", em_v233 },
  { "v234", em_v234 },
  { "v235", em_v235 },
  { "v236", em_v236 },
  { "v237", em_v237 },
  { "v238", em_v238 },
  { "v239", em_v239 },
  { "v240", em_v240 },
  { "v241", em_v241 },
  { "v242", em_v242 },
  { "v243", em_v243 },
  { "v244", em_v244 },
  { "v245", em_v245 },
  { "v246", em_v246 },
  { "v247", em_v247 },
  { "v248", em_v248 },
  { "v249", em_v249 },
  { "v250", em_v250 },
  { "v251", em_v251 },
  { "v252", em_v252 },
  { "v253", em_v253 },
  { "v254", em_v254 },
  { "v255", em_v255 },
  { "v256", em_v256 },
  { "v257", em_v257 },
  { "v258", em_v258 },
  { "v259", em_v259 },
  { "v260", em_v260 },
  { "v261", em_v261 },
  { "v262", em_v262 },
  { "v263", em_v263 },
  { "v264", em_v264 },
  { "v265", em_v265 },
  { "v266", em_v266 },
  { "v267", em_v267 },
  { "v268", em_v268 },
  { "v269", em_v269 },
  { "v270", em_v270 },
  { "v271", em_v271 },
  { "v272", em_v272 },
  { "v273", em_v273 },
  { "v274", em_v274 },
  { "v275", em_v275 },
  { "v276", em_v276 },
  { "v277", em_v277 },
  { "v278", em_v278 },
  { "v279", em_v279 },
  { "v280", em_v280 },
  { "v281", em_v281 },
  { "v282", em_v282 },
  { "v283", em_v283 },
  { "v284", em_v284 },
  { "v285", em_v285 },
  { "v286", em_v286 },
  { "v287", em_v287 },
  { "v288", em_v288 },
  { "v289", em_v289 },
  { "v290", em_v290 },
  { "v291", em_v291 },
  { "v292", em_v292 },
  { "v293", em_v293 },
  { "v294", em_v294 },
  { "v295", em_v295 },
  { "v296", em_v296 },
  { "v297", em_v297 },
  { "v298", em_v298 },
  { "v299", em_v299 },
  { "v300", em_v300 },
  { "v301", em_v301 },
  { "v302", em_v302 },
  { "v303", em_v303 },
  { "v304", em_v304 },
  { "v305", em_v305 },
  { "v306", em_v306 },
  { "v307", em_v307 },
  { "v308", em_v308 },
  { "v309", em_v309 },
  { "v310", em_v310 },
  { "v311", em_v311 },
  { "v312", em_v312 },
  { "v313", em_v313 },
  { "v314", em_v314 },
  { "v315", em_v315 },
  { "v316", em_v316 },
  { "v317", em_v317 },
  { "v318", em_v318 },
  { "v319", em_v319 },
  { "v320", em_v320 },
  { "v321", em_v321 },
  { "v322", em_v322 },
  { "v323", em_v323 },
  { "v324", em_v324 },
  { "v325", em_v325 },
  { "v326", em_v326 },
  { "v327", em_v327 },
  { "v328", em_v328 },
  { "v329", em_v329 },
  { "v330", em_v330 },
  { "v331", em_v331 },
  { "v332", em_v332 },
  { "v333", em_v333 },
  { "v334", em_v334 },
  { "v335", em_v335 },
  { "v336", em_v336 },
  { "v337", em_v337 },
  { "v338", em_v338 },
  { "v339", em_v339 },
  { "v340", em_v340 },
  { "v341", em_v341 },
  { "v342", em_v342 },
};

// op, emblema, valor em portugues; -1 vale para qualquer opcao.
static const struct { short op, em; const char *valor; } VALORES_EM[] = {
  { -1, 108, "Automático" },
  { -1, 108, "Automática" },
  { -1, 109, "Desligado" },
  { -1, 109, "Desligada" },
  { -1, 109, "Não" },
  { -1, 109, "Nenhum" },
  { -1, 109, "Nenhuma" },
  { -1, 110, "Ocultar" },
  { -1, 111, "Mostrar" },
  { -1, 112, "Ligado" },
  { -1, 113, "Igual à principal" },
  { -1, 114, "Da conta" },
  { -1, 115, "Todas" },
  { -1, 116, "Da interface" },
  { -1, 117, "Original" },
  { -1, 117, "Original do título" },
  { -1, 118, "Do add-on" },
  { -1, 119, "Cancelar" },
  { -1, 120, "Remover" },
  { -1, 121, "Editar" },
  { -1, 122, "4K" },
  { -1, 122, "4K (experimental)" },
  { -1, 123, "1080p" },
  { -1, 124, "720p" },
  { -1, 124, "720p (leve)" },
  { -1, 125, "480p" },
  { -1, 126, "SD" },
  { -1, 127, "Português" },
  { -1, 127, "Português (Brasil)" },
  { -1, 128, "Português (Portugal)" },
  { -1, 129, "Inglês" },
  { -1, 129, "English" },
  { -1, 130, "Espanhol" },
  { -1, 130, "Español" },
  { -1, 130, "Espanhol (Espanha)" },
  { -1, 131, "Espanhol (Latinoamérica)" },
  { -1, 131, "Espanhol (América Latina)" },
  { -1, 132, "Alemão" },
  { -1, 132, "Deutsch" },
  { -1, 133, "Árabe" },
  { -1, 133, "العربية" },
  { -1, 134, "Chinês" },
  { -1, 134, "中文" },
  { -1, 135, "简体中文" },
  { -1, 136, "繁體中文" },
  { -1, 137, "Dinamarquês" },
  { -1, 137, "Dansk" },
  { -1, 138, "Coreano" },
  { -1, 138, "한국어" },
  { -1, 139, "Francês" },
  { -1, 139, "Français" },
  { -1, 140, "Grego" },
  { -1, 140, "Ελληνικά" },
  { -1, 141, "Hebraico" },
  { -1, 142, "Holandês" },
  { -1, 142, "Nederlands" },
  { -1, 143, "Hindi" },
  { -1, 144, "Húngaro" },
  { -1, 144, "Magyar" },
  { -1, 145, "Indonésio" },
  { -1, 145, "Bahasa Indonesia" },
  { -1, 146, "Italiano" },
  { -1, 147, "Japonês" },
  { -1, 147, "日本語" },
  { -1, 148, "Norueguês" },
  { -1, 148, "Norsk" },
  { -1, 149, "Polonês" },
  { -1, 149, "Polski" },
  { -1, 150, "Romeno" },
  { -1, 150, "Română" },
  { -1, 151, "Russo" },
  { -1, 151, "Русский" },
  { -1, 152, "Sueco" },
  { -1, 152, "Svenska" },
  { -1, 153, "Tailandês" },
  { -1, 154, "Tcheco" },
  { -1, 154, "Čeština" },
  { -1, 155, "Turco" },
  { -1, 155, "Türkçe" },
  { -1, 156, "Ucraniano" },
  { -1, 156, "Українська" },
  { -1, 157, "Vietnamita" },
  { -1, 157, "Tiếng Việt" },
  { -1, 158, "Finlandês" },
  { -1, 159, "Croata" },
  { -1, 160, "Sérvio" },
  { -1, 160, "Srpski" },
  { -1, 161, "Bósnio" },
  { -1, 161, "Bosanski" },
  { -1, 162, "Slovenčina" },
  { -1, 163, "Slovenščina" },
  { -1, 164, "Lietuvių" },
  { -1, 165, "Български" },
  { -1, 166, "Català" },
  { AJ_FONTE_HDR, 167, "Preferir" },
  { AJ_FONTE_HDR, 113, "Indiferente" },
  { AJ_FONTE_HDR, 168, "Evitar" },
  { AJ_FONTE_PRIORIDADE, 169, "Equilíbrio" },
  { AJ_FONTE_PRIORIDADE, 170, "Qualidade máxima" },
  { AJ_FONTE_PRIORIDADE, 171, "Começar rápido" },
  { AJ_FONTE_REPOR, 172, "1 fonte" },
  { AJ_FONTE_REPOR, 173, "2 fontes" },
  { AJ_FONTE_REPOR, 174, "3 fontes" },
  { AJ_FOLHA_CLASSICA, 175, "Nova (ilha)" },
  { AJ_FOLHA_CLASSICA, 176, "Classica Nuvio" },
  { AJ_FONTE_CARGA_BRILHO, 177, "Padrão" },
  { AJ_FONTE_CARGA_BRILHO, 178, "Mais claro" },
  { AJ_FONTE_ESCOPO, 179, "Todas as fontes" },
  { AJ_FONTE_ESCOPO, 118, "Só add-ons instalados" },
  { AJ_FONTE_ESCOPO, 180, "Só plugins ligados" },
  { AJ_FONTE_ORDEM_USO, 169, "Para desempatar" },
  { AJ_FONTE_ORDEM_USO, 181, "Ordem estrita" },
  { AJ_FONTE_AUTO, 182, "Melhor fonte" },
  { AJ_FONTE_AUTO, 183, "Primeira da lista" },
  { AJ_FONTE_REGEX, 184, "Exigir" },
  { AJ_FONTE_REGEX, 167, "Preferir" },
  { AJ_FONTE_REGEX_MODELO, 121, "Personalizado" },
  { AJ_FONTE_REGEX_MODELO, 185, "Multi-áudio (MULTI)" },
  { AJ_FONTE_REGEX_MODELO, 186, "Áudio duplo (DUAL)" },
  { AJ_FONTE_REGEX_MODELO, 122, "4K e Remux" },
  { AJ_FONTE_OCULTAR_DV, 110, "Ligado" },
  { AJ_FONTE_OCULTAR_DV, 111, "Desligado" },
  { AJ_FONTE_OCULTAR_AUDIO, 110, "Ligado" },
  { AJ_FONTE_OCULTAR_AUDIO, 111, "Desligado" },
  { AJ_FONTE_OCULTAR_VIDEO, 110, "Ligado" },
  { AJ_FONTE_OCULTAR_VIDEO, 111, "Desligado" },
  { AJ_FONTE_TEXTO, 187, "Do Nuvio" },
  { AJ_FONTE_TEXTO, 188, "Logo do título" },
  { AJ_FONTE_TEXTO, 189, "Do add-on completo" },
  { AJ_FONTE_ORDEM_ADDON, 190, "Por qualidade" },
  { AJ_SOURCE_BADGE_POSITION, 191, "No topo" },
  { AJ_SOURCE_BADGE_POSITION, 192, "Embaixo" },
  { AJ_SELOS_PACOTE, 193, "Do Nuvio" },
  { AJ_SELOS_PACOTE, 194, "Pacote 1" },
  { AJ_SELOS_PACOTE, 195, "Pacote 2" },
  { AJ_SELOS_PACOTE, 196, "Pacote 3" },
  { AJ_ESTAT_TAMANHO, 197, "Lembrar o último" },
  { AJ_ESTAT_TAMANHO, 198, "Completo" },
  { AJ_ESTAT_TAMANHO, 199, "Compacto" },
  { AJ_ESTAT_TAMANHO, 200, "Mínimo" },
  { AJ_ESTAT_LADO, 201, "Direita" },
  { AJ_ESTAT_LADO, 202, "Esquerda" },
  { AJ_PLR_FORMATO, 203, "Texto" },
  { AJ_PLR_FORMATO, 204, "Pílula" },
  { AJ_PLR_FORMATO, 205, "Marcas" },
  { AJ_PLR_FORMATO, 206, "Selos" },
  { AJ_PLR_FORMATO_POS, 207, "Embaixo do título" },
  { AJ_PLR_FORMATO_POS, 208, "Original" },
  { AJ_TELA_ABERTURA, 209, "Cinema" },
  { AJ_TELA_ABERTURA, 210, "Detalhada" },
  { AJ_ABERTURA_FUNDO, 211, "Arte" },
  { AJ_ABERTURA_FUNDO, 212, "Arte borrada" },
  { AJ_ABERTURA_ESTILO, 213, "Centro" },
  { AJ_ABERTURA_ESTILO, 214, "Canto" },
  { AJ_SAIDA_PLAYER, 215, "Voltar para a home (minimizar na ilha)" },
  { AJ_SAIDA_PLAYER, 188, "Voltar para a página do título" },
  { AJ_PROPORCAO_PADRAO, 197, "Último usado" },
  { AJ_PROPORCAO_PADRAO, 216, "Original" },
  { AJ_PROPORCAO_PADRAO, 217, "Recortar" },
  { AJ_PROPORCAO_PADRAO, 218, "Esticar" },
  { AJ_PROPORCAO_PADRAO, 219, "Zoom leve" },
  { AJ_PROPORCAO_PADRAO, 220, "Zoom cinema" },
  { AJ_PROPORCAO_PADRAO, 221, "Zoom ultra" },
  { AJ_PROPORCAO_PADRAO, 222, "Ajustar altura" },
  { AJ_PROPORCAO_PADRAO, 223, "Ajustar largura" },
  { AJ_TRAILER_ASPECTO, 216, "Original" },
  { AJ_TRAILER_ASPECTO, 219, "Zoom leve" },
  { AJ_TRAILER_ASPECTO, 220, "Zoom cinema" },
  { AJ_TRAILER_ASPECTO, 221, "Zoom ultra" },
  { AJ_COR_PLAYER_VERMELHA, 109, "Desligada" },
  { AJ_COR_PLAYER_VERMELHA, 224, "Estatísticas ao vivo" },
  { AJ_COR_PLAYER_VERMELHA, 225, "Proporção de tela" },
  { AJ_COR_PLAYER_VERMELHA, 189, "Mini guia de canais" },
  { AJ_COR_PLAYER_VERMELHA, 226, "Faixas de áudio e legenda" },
  { AJ_COR_PLAYER_VERMELHA, 227, "Central de controle" },
  { AJ_COR_PLAYER_VERDE, 109, "Desligada" },
  { AJ_COR_PLAYER_VERDE, 224, "Estatísticas ao vivo" },
  { AJ_COR_PLAYER_VERDE, 225, "Proporção de tela" },
  { AJ_COR_PLAYER_VERDE, 189, "Mini guia de canais" },
  { AJ_COR_PLAYER_VERDE, 226, "Faixas de áudio e legenda" },
  { AJ_COR_PLAYER_VERDE, 227, "Central de controle" },
  { AJ_COR_PLAYER_AMARELA, 109, "Desligada" },
  { AJ_COR_PLAYER_AMARELA, 224, "Estatísticas ao vivo" },
  { AJ_COR_PLAYER_AMARELA, 225, "Proporção de tela" },
  { AJ_COR_PLAYER_AMARELA, 189, "Mini guia de canais" },
  { AJ_COR_PLAYER_AMARELA, 226, "Faixas de áudio e legenda" },
  { AJ_COR_PLAYER_AMARELA, 227, "Central de controle" },
  { AJ_COR_PLAYER_AZUL, 109, "Desligada" },
  { AJ_COR_PLAYER_AZUL, 224, "Estatísticas ao vivo" },
  { AJ_COR_PLAYER_AZUL, 225, "Proporção de tela" },
  { AJ_COR_PLAYER_AZUL, 189, "Mini guia de canais" },
  { AJ_COR_PLAYER_AZUL, 226, "Faixas de áudio e legenda" },
  { AJ_COR_PLAYER_AZUL, 227, "Central de controle" },
  { AJ_COR_GUIA_VERMELHA, 109, "Desligada" },
  { AJ_COR_GUIA_VERMELHA, 228, "Favoritar canal" },
  { AJ_COR_GUIA_VERMELHA, 229, "Aba Esportes" },
  { AJ_COR_GUIA_VERMELHA, 230, "Multiview" },
  { AJ_COR_GUIA_VERMELHA, 231, "Recarregar guia" },
  { AJ_COR_GUIA_VERMELHA, 232, "Diagnóstico da Live TV" },
  { AJ_COR_GUIA_VERDE, 109, "Desligada" },
  { AJ_COR_GUIA_VERDE, 228, "Favoritar canal" },
  { AJ_COR_GUIA_VERDE, 229, "Aba Esportes" },
  { AJ_COR_GUIA_VERDE, 230, "Multiview" },
  { AJ_COR_GUIA_VERDE, 231, "Recarregar guia" },
  { AJ_COR_GUIA_VERDE, 232, "Diagnóstico da Live TV" },
  { AJ_COR_GUIA_AMARELA, 109, "Desligada" },
  { AJ_COR_GUIA_AMARELA, 228, "Favoritar canal" },
  { AJ_COR_GUIA_AMARELA, 229, "Aba Esportes" },
  { AJ_COR_GUIA_AMARELA, 230, "Multiview" },
  { AJ_COR_GUIA_AMARELA, 231, "Recarregar guia" },
  { AJ_COR_GUIA_AMARELA, 232, "Diagnóstico da Live TV" },
  { AJ_COR_GUIA_AZUL, 109, "Desligada" },
  { AJ_COR_GUIA_AZUL, 228, "Favoritar canal" },
  { AJ_COR_GUIA_AZUL, 229, "Aba Esportes" },
  { AJ_COR_GUIA_AZUL, 230, "Multiview" },
  { AJ_COR_GUIA_AZUL, 231, "Recarregar guia" },
  { AJ_COR_GUIA_AZUL, 232, "Diagnóstico da Live TV" },
  { AJ_PREVIA_PROVEDOR, 233, "Seekr.tv" },
  { AJ_PREVIA_PROVEDOR, 234, "OpenSeek (servidor próprio)" },
  { AJ_PREVIA_PROVEDOR, 116, "No aparelho (teste)" },
  { AJ_DTS_AC3, 235, "Original" },
  { AJ_DTS_AC3, 236, "5.1 (Dolby Digital)" },
  { AJ_DTS_AC3, 237, "Estéreo (AAC)" },
  { AJ_DV_AUDIO, 235, "Original" },
  { AJ_DV_AUDIO, 236, "5.1 (Dolby Digital)" },
  { AJ_DV_AUDIO, 237, "Estéreo (AAC)" },
  { AJ_MODO_NOITE, 238, "Leve" },
  { AJ_MODO_NOITE, 238, "Forte" },
  { AJ_EXT_AUDIO_CACHE, 111, "Mostrar apagadas" },
  { AJ_EXT_AUDIO_MODO, 239, "Arquivo inteiro" },
  { AJ_EXT_AUDIO_MODO, 240, "Só áudio" },
  { AJ_PLAYER_EXTERNO, 241, "Interno" },
  { AJ_PLAYER_EXTERNO, 242, "Externo" },
  { AJ_PLAYER_EXTERNO, 243, "Perguntar sempre" },
  { AJ_PLAYER_ANIME, 241, "Interno" },
  { AJ_PLAYER_ANIME, 242, "Externo" },
  { AJ_PLAYER_ANIME, 243, "Perguntar sempre" },
  { AJ_LEG_MOSTRAR, 244, "Só meus idiomas" },
  { AJ_LEG_MOSTRAR, 115, "Todas" },
  { AJ_LEG_ASS_PESO, 245, "Sempre completo" },
  { AJ_LEG_ASS_PESO, 246, "Texto simples" },
  { AJ_LEG1_FUNDO, 247, "Nenhum" },
  { AJ_LEG1_FUNDO, 248, "Preto" },
  { AJ_LEG2_FUNDO, 247, "Nenhum" },
  { AJ_LEG2_FUNDO, 249, "Escuro 25%" },
  { AJ_LEG2_FUNDO, 250, "Escuro 50%" },
  { AJ_LEG2_FUNDO, 251, "Escuro 75%" },
  { AJ_LEG2_FUNDO, 248, "Escuro 100%" },
  { AJ_LEG1_BORDA, 252, "Nenhuma" },
  { AJ_LEG1_BORDA, 253, "Contorno" },
  { AJ_LEG1_BORDA, 254, "Sombra" },
  { AJ_LEG2_BORDA, 252, "Nenhuma" },
  { AJ_LEG2_BORDA, 253, "Contorno" },
  { AJ_LEG2_BORDA, 254, "Sombra" },
  { AJ_LEG2_NEGRITO, 255, "Ligado" },
  { AJ_LEG2_NEGRITO, 256, "Desligado" },
  { AJ_LEG2_POS, 257, "No topo" },
  { AJ_LEG2_POS, 258, "Junto da principal" },
  { AJ_BUSCA_NUVIO, 183, "Primeiro" },
  { AJ_BUSCA_NUVIO, 259, "Por último" },
  { AJ_PROVEDORES_ESCOPO, 260, "Compartilhada neste aparelho" },
  { AJ_PROVEDORES_ESCOPO, 261, "Separada para este perfil" },
  { AJ_GUIA_FONTE, 179, "Todas as fontes" },
  { AJ_GUIA_FONTE, 262, "Xtream" },
  { AJ_GUIA_FONTE, 263, "M3U" },
  { AJ_GUIA_FONTE, 264, "Stalker" },
  { AJ_GUIA_FONTE, 118, "Add-ons" },
  { AJ_EPG_MEMORIA, 265, "Pouca memória" },
  { AJ_EPG_MEMORIA, 266, "Grade completa" },
  { AJ_EPG_PAIS, 267, "RO · România" },
  { AJ_EPG_PAIS, 268, "BR · Brasil" },
  { AJ_EPG_PAIS, 269, "PT · Portugal" },
  { AJ_EPG_PAIS, 270, "ES · España" },
  { AJ_EPG_PAIS, 271, "MX · México" },
  { AJ_EPG_PAIS, 272, "AR · Argentina" },
  { AJ_EPG_PAIS, 273, "IT · Italia" },
  { AJ_EPG_PAIS, 274, "FR · France" },
  { AJ_EPG_PAIS, 275, "DE · Deutschland" },
  { AJ_EPG_PAIS, 276, "UK · United Kingdom" },
  { AJ_EPG_PAIS, 277, "TR · Türkiye" },
  { AJ_EPG_PAIS, 278, "GR · Ελλάδα" },
  { AJ_EPG_PAIS, 279, "HU · Magyarország" },
  { AJ_EPG_PAIS, 280, "BG · България" },
  { AJ_EPG_PAIS, 281, "RS · Srbija" },
  { AJ_EPG_PAIS, 282, "HR · Hrvatska" },
  { AJ_EPG_PAIS, 283, "NL · Nederland" },
  { AJ_EPG_PAIS, 284, "AL · Shqipëri" },
  { AJ_EPG_PAIS, 285, "CZ · Česko" },
  { AJ_EPG_PAIS, 286, "SE · Sverige" },
  { AJ_EPG_PAIS, 287, "CL · Chile" },
  { AJ_EPG_PAIS, 288, "CO · Colombia" },
  { AJ_EPG_PAIS, 289, "PE · Perú" },
  { AJ_GUIA_PREVIA_DESTACAR, 290, "Ao destacar" },
  { AJ_GUIA_PREVIA_DESTACAR, 291, "Ao selecionar" },
  { AJ_GUIA_ORDEM, 292, "Categoria" },
  { AJ_GUIA_ORDEM, 114, "Conta" },
  { AJ_GUIA_DIAS, 293, "Um dia" },
  { AJ_GUIA_DIAS, 294, "Três dias" },
  { AJ_GUIA_DIAS, 295, "7 dias" },
  { AJ_TELA_INICIAL, 215, "Home" },
  { AJ_TELA_INICIAL, 296, "Guia ao vivo" },
  { AJ_LIVETV_FORMATO, 297, "HLS (.m3u8)" },
  { AJ_LIVETV_FORMATO, 298, "TS (.ts)" },
  { AJ_LIVETV_MODO, 299, "A (padrão)" },
  { AJ_LIVETV_MODO, 300, "B (sem seleção de faixa)" },
  { AJ_LIVETV_MODO, 301, "C (payload de live)" },
  { AJ_HOME_LAYOUT, 302, "Moderna" },
  { AJ_HOME_LAYOUT, 303, "Padrão" },
  { AJ_HOME_LAYOUT, 304, "Dinâmica" },
  { AJ_FUNDO_DIN, 305, "Cinza" },
  { AJ_FUNDO_DIN, 306, "Cor" },
  { AJ_FUNDO_DIN, 307, "Imersivo" },
  { AJ_FUNDO_DIN, 308, "Cinza escuro" },
  { AJ_FUNDO_DIN, 309, "Brilho" },
  { AJ_HERO_TAMANHO, 310, "Normal" },
  { AJ_HERO_TAMANHO, 311, "Grande" },
  { AJ_HERO_TAMANHO, 312, "Muito grande" },
  { AJ_HERO_SINOPSE_TAM, 313, "Normal" },
  { AJ_HERO_SINOPSE_TAM, 314, "Grande" },
  { AJ_HERO_TRANSICAO, 315, "Deslizar" },
  { AJ_HERO_TRANSICAO, 316, "Esmaecer" },
  { AJ_TITULO_FIL, 317, "Clássico" },
  { AJ_TITULO_FIL, 318, "Ilha" },
  { AJ_TITULO_FIL, 319, "Editorial" },
  { AJ_TITULO_FIL, 320, "Acento" },
  { AJ_PALCO_FUNDO, 321, "Cortina" },
  { AJ_PALCO_FUNDO, 113, "Como está" },
  { AJ_PALCO_FUNDO, 211, "Só arte" },
  { AJ_PALCO_FUNDO, 322, "Preto" },
  { AJ_PALCO_FUNDO, 323, "Aura" },
  { AJ_PALCO_FUNDO, 324, "Tríptico" },
  { AJ_PALCO_FUNDO, 325, "Monumento" },
  { AJ_ABAS_ESTILO, 326, "Chips" },
  { AJ_ABAS_ESTILO, 327, "Menu suspenso" },
  { AJ_ABAS_ESTILO, 328, "Barra central" },
  { AJ_ABAS_ESTILO, 329, "Páginas" },
  { AJ_ABAS_ESTILO, 330, "Menu no topo" },
  { AJ_AMIGOS_ESTILO, 331, "Em alta entre amigos" },
  { AJ_AMIGOS_ESTILO, 332, "Diário por dia" },
  { AJ_AMIGOS_ESTILO, 333, "Diário por amigo" },
  { AJ_NOTAS_HOME, 228, "Mostrar" },
  { AJ_NOTAS_HOME, 334, "Ocultar" },
  { AJ_SELO_VISTO, 335, "Ícone" },
  { AJ_SELO_VISTO, 336, "Escrito" },
  { AJ_COLECAO_EXIBICAO, 266, "Grade" },
  { AJ_COLECAO_EXIBICAO, 337, "Linha do tempo" },
  { AJ_COLECAO_EXIBICAO, 338, "Ranking" },
  { AJ_COLECAO_EXIBICAO, 339, "Saga" },
  { AJ_COLECAO_EXIBICAO, 340, "Décadas" },
  { AJ_COLECAO_EXIBICAO, 341, "Mural" },
  { AJ_COLECAO_EXIBICAO, 342, "Vitrine" },
  { AJ_COLECAO_EXIBICAO, 343, "Fluxo de capas" },
  { AJ_CW_OK, 344, "Retomar" },
  { AJ_CW_OK, 188, "Abrir página" },
  { AJ_CW_ESTILO, 345, "Card" },
  { AJ_CW_ESTILO, 346, "Largo" },
  { AJ_CW_ESTILO, 347, "Pôster" },
  { AJ_CW_ORDEM, 197, "Padrão" },
  { AJ_CW_ORDEM, 188, "Estilo streaming" },
  { AJ_CW_ORDEM, 348, "Separar futuros" },
  { AJ_CW_FONTE, 179, "Todas as fontes" },
  { AJ_CW_FONTE, 233, "Conta Nuvio" },
  { AJ_CW_FONTE, 349, "Trakt" },
  { AJ_CW_FONTE, 350, "Simkl" },
  { AJ_MENU_TOPO, 351, "Na lateral" },
  { AJ_MENU_TOPO, 352, "No topo" },
  { AJ_RAIL, 353, "Recolhida" },
  { AJ_RAIL, 354, "Fixa" },
  { AJ_MIC_BUSCA, 355, "Ligado" },
  { AJ_MIC_BUSCA, 356, "Desligado" },
  { AJ_PS_FUNDO, 117, "Filmes" },
  { AJ_PS_FUNDO, 357, "Listras" },
  { AJ_PS_FUNDO, 261, "Arte do perfil" },
  { AJ_PS_FUNDO, 358, "Luz" },
  { AJ_PS_FUNDO, 359, "Projetor" },
  { AJ_PS_TAMANHO, 360, "Pequeno" },
  { AJ_PS_TAMANHO, 361, "Médio" },
  { AJ_PS_TAMANHO, 362, "Grande" },
  { AJ_EP_TAMANHO, 363, "Pequeno" },
  { AJ_EP_TAMANHO, 364, "Médio" },
  { AJ_EP_TAMANHO, 365, "Grande" },
  { AJ_ARTE_TOM, 366, "Vívido" },
  { AJ_ARTE_TOM, 367, "Claro" },
  { AJ_FUNDO, 211, "Arte" },
  { AJ_FUNDO, 212, "Arte borrada" },
  { AJ_FUNDO, 368, "Frost" },
  { AJ_VIDRO, 369, "Ligado" },
  { AJ_VIDRO, 370, "Desligado" },
  { AJ_VIDRO_FOSCO, 369, "Ligado" },
  { AJ_VIDRO_FOSCO, 370, "Desligado" },
  { AJ_FOCO_ESTILO, 371, "Claro" },
  { AJ_FOCO_ESTILO, 372, "Discreto" },
  { AJ_SUAVIZAR_DEGRADES, 373, "Forte" },
  { AJ_SUAVIZAR_DEGRADES, 374, "Desligado" },
  { AJ_VIDRO_QUALIDADE, 375, "Desempenho" },
  { AJ_VIDRO_QUALIDADE, 170, "Alta" },
  { AJ_DET_ESPACO, 376, "Compacto" },
  { AJ_DET_ESPACO, 377, "Normal" },
  { AJ_DET_ESPACO, 378, "Confortável" },
  { AJ_LAYOUT_AJUSTES, 379, "Painel" },
  { AJ_LAYOUT_AJUSTES, 380, "Lista" },
  { AJ_RELOGIO_12H, 381, "24 horas" },
  { AJ_RELOGIO_12H, 382, "12 horas (AM/PM)" },
  { AJ_RELOGIO_PESO, 383, "Normal" },
  { AJ_RELOGIO_PESO, 381, "Negrito" },
  { AJ_ANIM, 384, "Completas" },
  { AJ_ANIM, 385, "Reduzidas" },
  { AJ_PAGINA_ESTILO, 386, "Fluxo" },
  { AJ_PAGINA_ESTILO, 387, "Abas" },
  { AJ_PAGINA_ESTILO, 388, "Palco" },
  { AJ_PAGINA_ESTILO, 342, "Vitrine" },
  { AJ_DET_PROG_TRILHA, 389, "Barras" },
  { AJ_DET_PROG_TRILHA, 390, "Trilha" },
  { AJ_ABERTURA, 187, "Padrão" },
  { AJ_ABERTURA, 391, "Só esmaece" },
  { AJ_ABERTURA, 171, "Direto" },
  { AJ_DESCANSO_ESTILO, 392, "Vitrine" },
  { AJ_DESCANSO_ESTILO, 393, "Relógio" },
  { AJ_DESCANSO_ESTILO, 238, "Só escurecer" },
  { AJ_DESCANSO_FONTE, 187, "Escolhas do Sense" },
  { AJ_DESCANSO_FONTE, 394, "Catálogo" },
  { AJ_DESCANSO_FONTE, 395, "Minha lista e Continuar" },
  { AJ_INTERFACE_MODO, 116, "TV" },
  { AJ_INTERFACE_MODO, 396, "Mobile" },
  { AJ_TECLADO_ANDROID, 397, "Do app" },
  { AJ_TECLADO_ANDROID, 398, "Do Android" },
  { AJ_DET_TOPO, 187, "Versão pronta" },
  { AJ_DET_TOPO, 261, "Pessoal" },
  { AJ_DET_TOPO, 179, "As duas" },
  { AJ_NT_EP, 113, "Como na linha do título" },
  { AJ_NT_EP, 399, "IMDb" },
  { AJ_NT_EP, 400, "TMDB" },
  { AJ_NT_EP, 401, "IMDb + TMDB" },
  { AJ_HERO_FUNDO, 394, "Catálogo / Cinemeta" },
  { AJ_HERO_FUNDO, 399, "IMDb / Metahub" },
  { AJ_HERO_FUNDO, 400, "TMDB" },
  { AJ_HERO_FUNDO, 349, "Trakt" },
  { AJ_HERO_FUNDO, 241, "Apple TV" },
  { AJ_HERO_FUNDO, 402, "fanart.tv" },
  { AJ_HERO_FUNDO, 403, "Anime (Kitsu / AniList)" },
  { AJ_POSTER_PROV, 179, "SpatialPosters" },
  { AJ_POSTER_PROV, 228, "RPDB" },
  { AJ_POSTER_PROV, 404, "Posters+" },
  { AJ_POSTER_PROV, 405, "Modelo próprio" },
  { AJ_FOCO_TRAILER, 406, "Tela cheia" },
  { AJ_FOCO_TRAILER, 407, "No card" },
  { AJ_TRAILER_QUAL, 408, "Máxima" },
  { AJ_TRAILER_FONTE, 241, "Apple TV" },
  { AJ_TRAILER_FONTE, 399, "IMDb" },
  { AJ_TRAILER_FONTE, 188, "Trailerio" },
  { AJ_SALVOS_DEST, 395, "Lista do Nuvio" },
  { AJ_SALVOS_DEST, 349, "Watchlist do Trakt" },
  { AJ_SALVOS_DEST, 350, "Plan to Watch do Simkl" },
  { AJ_CARTAO_ACAB, 409, "Padrão" },
  { AJ_CARTAO_ACAB, 410, "Cristal" },
  { AJ_CARTAO_ACAB, 411, "Projeção" },
  { AJ_LUZ_FUNDO, 412, "Mínimo" },
  { AJ_LUZ_FUNDO, 413, "Mais suave" },
  { AJ_LUZ_FUNDO, 414, "Normal" },
  { AJ_LUZ_FUNDO, 415, "Forte" },
  { AJ_TEXTO_BRILHO, 416, "Mais suave" },
  { AJ_TEXTO_BRILHO, 417, "Normal" },
  { AJ_TEXTO_BRILHO, 418, "Mais claro" },
  { AJ_TEXTO_BRILHO, 419, "Máximo" },
  { AJ_GPU_EFEITOS, 187, "Completos" },
  { AJ_GPU_EFEITOS, 420, "Leves" },
  { AJ_GPU_EFEITOS, 375, "Mínimos" },
  { AJ_AMPLIAR_UI, 116, "Pela TV" },
  { AJ_AMPLIAR_UI, 421, "Pelo app (4K)" },
  { AJ_AMPLIACAO_ALGO, 422, "SGSR" },
  { AJ_AMPLIACAO_ALGO, 423, "SGSR nítido" },
  { AJ_AMPLIACAO_ALGO, 424, "FSR 1 (EASU+RCAS)" },
  { AJ_AMPLIACAO_ALGO, 425, "Lanczos" },
  { AJ_AMPLIACAO_ALGO, 230, "Bilinear" },
  { AJ_QUALIDADE_IMG, 426, "Baixa" },
  { AJ_QUALIDADE_IMG, 427, "Padrão" },
  { AJ_QUALIDADE_IMG, 428, "Alta" },
  { AJ_GRAV_LUGAR, 429, "Pendrive, se houver" },
  { AJ_GRAV_LUGAR, 116, "Esta TV" },
  { AJ_COPIA_AJUSTES, 429, "No pendrive" },
  { AJ_COPIA_AJUSTES, 430, "Não copiar" },
  { AJ_P2P_DESTINO, 431, "Interno" },
  { AJ_P2P_DESTINO, 429, "Pendrive USB" },
  { AJ_MEDIDOR, 432, "Mínimo" },
  { AJ_MEDIDOR, 433, "Menor" },
  { AJ_MEDIDOR, 434, "Grande" },
  { AJ_FAROL_AVISOS, 435, "Só quando eu abrir" },
  { AJ_FAROL_AVISOS, 436, "Ligado" },
  { AJ_SENSE_SEGURAR_ILHA, 355, "Nuvio Sense (falar)" },
  { AJ_SENSE_SEGURAR_ILHA, 227, "Central de controle" },
  { AJ_SENSE_BYOK_PROVEDOR, 233, "Servidor Nuvio" },
  { AJ_SENSE_BYOK_PROVEDOR, 423, "Gemini" },
  { AJ_SENSE_BYOK_PROVEDOR, 437, "OpenAI" },
  { AJ_SENSE_BYOK_PROVEDOR, 438, "Claude" },
  { AJ_SENSE_BYOK_PROVEDOR, 171, "Groq" },
  { AJ_PLR_BOTOES_LADO, 439, "Direita" },
  { AJ_PLR_BOTOES_LADO, 440, "Esquerda" },
  { AJ_PLR_INFO_POS, 441, "Ao lado" },
  { AJ_PLR_INFO_POS, 442, "Acima" },
  { AJ_OUTRO_CORTE, 243, "Perguntar" },
  { AJ_OUTRO_CORTE, 443, "Manual" },
  { AJ_BUSCA_CELULAR, 243, "Perguntar" },
  { AJ_BUSCA_CELULAR, 396, "Sempre" },
  { AJ_BUSCA_CELULAR, 430, "Nunca" },
  { AJ_CARTAO_FORMA, 444, "Pôsteres" },
  { AJ_CARTAO_FORMA, 445, "Rico" },
  { AJ_CARTAO_FORMA, 446, "Pôster grande" },
  { AJ_CARTAO_FORMA, 447, "Paisagem média" },
  { AJ_CARTAO_FORMA, 448, "Faixa com título" },
  { AJ_CARTAO_FORMA, 449, "Destaque 4:3" },
  { AJ_CARTAO_FORMA, 450, "Palco" },
};
