/* --- C-08 e E-22 · Onde assistir: a Ilha sobre o jogo escurecido --------------- */
static GfxRect gd_capsula(void);
static void gd_relogio(float dir, float a);
static void gs_watch_sheet_draw(void) {
  gs_watch_sync_active();
  if (strcmp(screen, "esportes-onde-assistir")) return;
  gfx_sem_transformar();
  static float abre;
  static unsigned visto;
  const EspEvento *e = &gs_selected;
  float ogIn = gfx_opacidade_grupo;
  int sport = gs_sport_id(e->modalidade), reg = gv_reg, sp = gd_sem_ponteiro;
  if (sport < 0) sport = 0;
  if (g5_quadro_seq - visto > 2) abre = 0.0f;
  visto = g5_quadro_seq;
  abre = gv_reduzir_movimento() ? 1.0f : gv_ramp_ms(abre, gv_dt, 1, (float)F05_DUR_ILHA_ABRIR_MS);
  float k = anim_saida(abre);
  gfx_opacidade_grupo = 1.0f;
  gv_reg = 0; gd_sem_ponteiro = 1;
  gj_cena(e, sport, (GfxRect){0.0f, 0.0f, NV_TELA_W, NV_TELA_H}, 0.0f, 1.0f);
  gj_cabecalho(1.0f);
  gj_copia(e, sport, gs_sem_spoiler(), 0.0f, 0.0f, 0, 1);
  gs_cor((GfxRect){0.0f, 0.0f, NV_TELA_W, NV_TELA_H}, 0.0f, NV_C_FLOW00_HERO_SCRIM_65, k);
  gv_reg = reg; gd_sem_ponteiro = sp;
  if (gv_reg) ponteiro_camada();

  const float fw = 640.0f, fx = NV_TELA_W - ANC(48.0f) - fw, x = fx + 28.0f, w = fw - 56.0f;
  int n = gs_watch_sheet_mode ? (gs_watch_n > 6 ? 6 : gs_watch_n) : e->nParticipantes + 1;
  float h = gs_watch_sheet_mode ? (n ? 128.0f + 92.0f * (float)n - 8.0f + 28.0f : 333.0f) : 116.0f + 72.0f * (float)n - 8.0f + 28.0f;
  GfxRect c = gd_capsula(), r = {anim_mistura(c.x, fx, k), 31.0f + GS_DY, anim_mistura(c.w, fw, k), anim_mistura(c.h, h, k)};
  gd_sombra(r, 36.0f, 1.0f);
  gd_painel(r, 36.0f, 1, 1.0f);
  gd_relogio(r.x + r.w, 1.0f);
  gfx_opacidade_grupo = anim_clamp((abre - 0.12f) / 0.6f, 0.0f, 1.0f);
  GfxRecorteAnt clip = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
  gd_tx(GD_TITLE, i18n(gs_watch_sheet_mode ? "Onde assistir" : "Seguir"), NV_C_GLASS_FG, x, 46.0f + GS_DY, 400.0f);
  gs_cor((GfxRect){fx, 95.0f + GS_DY, fw, 1.0f}, 0.0f, NV_C_GLASS_DIVIDER, 1.0f);
  gd_tx(GD_PAPEL(16, 600), e->nome, NV_C_GLASS_FG_66, x, 120.0f + GS_DY, w);
  if (gs_watch_sheet_mode) {
    for (int j = 0; j < n; j++) gj_canal(2040 + j, j, x, 159.0f + GS_DY + 92.0f * (float)j, w, 1);
    if (!n) {
      char d[400];
      gd_tx(GD_PAPEL(26, 700), i18n("Nenhum canal seu transmite este jogo"), NV_C_TEXT_PRIMARY, x, 159.0f + GS_DY, w);
      if (e->nEmissoras) snprintf(d, sizeof d, i18n("A transmissão oficial é de %s."), e->emissoras[0]);
      else snprintf(d, sizeof d, "%s", i18n("A emissora ainda não foi anunciada."));
      gd_tx(GD_PAPEL(21, 500), d, NV_C_GLASS_FG_88, x, 202.0f + GS_DY, w);
      gj_btn(2049, i18n("Voltar"), "aj_arrow-left", x, 280.0f + GS_DY);
    }
  } else {
    for (int p = 0; p <= e->nParticipantes; p++) {
      int time = p < e->nParticipantes, on = time ? esportes_favorito(e, p) : esportes_segue_jogo(e);
      gd_linha(2040 + p, time ? "aj_star" : "aj_bell", time ? e->participantes[p].nome : i18n("Só este jogo"),
               i18n(time ? "Avisa em todos os jogos do time" : "Avisa quando começar"), on ? gd_liga : gd_desliga, x, 147.0f + GS_DY + 72.0f * (float)p, w);
    }
  }
  gfx_recorte_voltar(clip);
  gfx_opacidade_grupo = ogIn;
}
