/* Fluxo 05 · Meus times (E-09) e Escolher times (E-10): a folha do relogio com
 * a lista e, a esquerda, a vitrine do item em foco. Incluido por guiav5_agenda.inc. */
static GfxRect gd_capsula(void);
static void gd_relogio(float dir, float a);
#define GT_TIMES 8
static int gt_pagina(void) { return !strcmp(screen, "esportes-favoritos") ? 1 : !strcmp(screen, "esportes-times") ? 2 : 0; }
/* A vitrine guarda o tamanho real; GT_OX/GT_OY levam o que esta no meio dela. */
#define GT_Q {ANC(96.0f), 150.0f + GS_DY, ANC(1040.0f), ANC(585.0f)}
#define GT_OX (ANC(96.0f) - 96.0f + (ANC(1040.0f) - 1040.0f) * 0.5f)
#define GT_OY (GS_DY + (ANC(585.0f) - 585.0f) * 0.5f)
static void gt_textos(const char *t, const char *d) {
  float x = ANC(96.0f), y = 188.0f + GS_DY + ANC(585.0f), w = ANC(1040.0f);
  gd_tx(GD_PAPEL(40, 700), t, NV_C_TEXT_PRIMARY, x, y, w);
  txt_bloco(GD_PAPEL(24, 400), d, GFX_TOK_BYTES(NV_C_GLASS_FG_88), x, y + 56.0f, w, 34.0f, 0.88f, 2);
}
static void gt_centro(TxtEstilo e, const char *t, float cx, float y, float w) {
  gd_tx(e, t, NV_C_TEXT_PRIMARY, cx - fminf(gd_larg(e, t), w) * 0.5f, y, w);
}
/* Nomes dos times seguidos que aparecem nos jogos carregados. */
static void gt_seguidos(char *out, size_t n) {
  char vistos[4][100]; int q = 0; size_t k = 0;
  out[0] = 0;
  for (int i = 0; i < esportes_favoritos_n() && q < 4; i++) {
    const EspEvento *e = esportes_favoritos_evento(i);
    for (int p = 0; e && p < e->nParticipantes && p < 2 && q < 4; p++) {
      const char *nome = gj_curto(&e->participantes[p]); int ja = 0;
      if (!esportes_favorito(e, p)) continue;
      for (int j = 0; j < q; j++) if (!strcmp(vistos[j], nome)) ja = 1;
      if (ja || k >= n) continue;
      snprintf(vistos[q], sizeof vistos[q], "%s", nome); q++;
      k += (size_t)snprintf(out + k, n - k, "%s%s", k ? ", " : "", nome);
    }
  }
}
static void gt_vitrine_jogo(const EspEvento *e, int spoiler) {
  const GfxRect q = GT_Q;
  char t[300], d[400], min[16], did[128], dn[160];
  int sport = gs_sport_id(e->modalidade);
  if (sport < 0) sport = 0;
  gs_preview_veu = 0;
  gs_preview_desenhar(q, e, sport, 1.0f, 28.0f, 0, 0, 0);
  gs_cor(q, 28.0f, NV_C_HOME21_C_080B1266, 1.0f);
  for (int p = 0; p < e->nParticipantes && p < 2 && e->nParticipantes == 2; p++) {
    float cx = (p ? 791.0f : 441.0f) + GT_OX;
    gs_team(&e->participantes[p], sport, cx - 85.0f, 325.0f + GT_OY, 170.0f);
    gt_centro(GD_PAPEL(29, 700), gj_curto(&e->participantes[p]), cx, 519.0f + GT_OY, 320.0f);
  }
  gs_mc_minuto(e->detalhe, min, sizeof min);
  if (e->estado == 1) snprintf(t, sizeof t, "%s%s%s", i18n("Ao vivo"), min[0] ? " · " : "", min);
  else snprintf(t, sizeof t, "%s · %s", gs_dia(e->inicio), gs_hora(e->inicio));
  float w = gd_larg(GD_PAPEL(18, 600), t) + 36.0f + (e->estado == 1 ? 30.0f : 0.0f), x = q.x + q.w - 24.0f - w;
  gs_cor((GfxRect){x, q.y + 24.0f, w, 44.0f}, 22.0f, NV_C_FLOW00_VIGNETTE_EDGE, 1.0f);
  if (e->estado == 1) { gd_icone("aj_radio", x + 18.0f, q.y + 36.0f, 20.0f, NV_C_TEXT_PRIMARY); x += 30.0f; }
  gd_tx(GD_PAPEL(18, 600), t, NV_C_TEXT_PRIMARY, x + 18.0f, q.y + 35.0f, 320.0f);
  if (e->nParticipantes == 2) snprintf(t, sizeof t, "%s × %s", e->participantes[0].nome, e->participantes[1].nome);
  else snprintf(t, sizeof t, "%s", e->nome);
  const char *c = gs_evento_canal(e, did, sizeof did, dn, sizeof dn);
  if (e->estado == 1 && spoiler) snprintf(d, sizeof d, "%s", i18n("Ao vivo agora. O placar fica oculto porque você pediu."));
  else if (e->estado == 1 && e->nParticipantes == 2)
    snprintf(d, sizeof d, i18n("Ao vivo agora: %s a %s%s%s."), e->participantes[0].pontos[0] ? e->participantes[0].pontos : "0",
             e->participantes[1].pontos[0] ? e->participantes[1].pontos : "0", c[0] ? ", " : "", c);
  else snprintf(d, sizeof d, "%s · %s", e->liga, c[0] ? c : i18n("canal a confirmar"));
  gt_textos(t, d);
}
static void gt_vitrine_times(int n) {
  const GfxRect q = GT_Q;
  gs_cor(q, 28.0f, NV_C_HOME21_C_131417, 1.0f);
  for (int j = 0; j < GT_TIMES && gs_page + j < n; j++) {
    const EspParticipante *t = esportes_time(gs_team_ids[gs_page + j]);
    EspEvento e = gs_team_event(gs_team_ids[gs_page + j]);
    GfxRect c = {136.0f + GT_OX + 244.0f * (float)(j % 4), 198.0f + GT_OY + 252.0f * (float)(j / 4), 228.0f, 236.0f};
    int on = esportes_segue_time(&e, 0);
    gs_cor(c, 22.0f, on ? NV_C_DOCK_ATIVO : NV_C_DOCK_NOTA, 1.0f);
    float og = gfx_opacidade_grupo;
    gfx_opacidade_grupo = og * (on ? 1.0f : 0.5f);
    esportesui_logo(t->logo, gs_sport < 0 ? 0 : gs_sport, (GfxRect){c.x + 61.0f, c.y + 44.0f, 106.0f, 106.0f});
    gt_centro(GD_PAPEL(20, 600), gj_curto(t), c.x + 114.0f, c.y + 163.0f, 208.0f);
    gfx_opacidade_grupo = og;
  }
  char t[160];
  int k = esportes_favoritos_times();
  if (!k) snprintf(t, sizeof t, "%s", i18n("Escolha os times que você segue"));
  else if (k == 1) snprintf(t, sizeof t, "%s", i18n("Você segue 1 time"));
  else snprintf(t, sizeof t, i18n("Você segue %d times"), k);
  gt_textos(t, i18n("Os jogos deles aparecem primeiro na Agenda e nos avisos."));
}
static void gt_desenhar(void) {
  static float abre; static unsigned visto; static char ult[48];
  static int foco_jogo;
  int pag = gt_pagina(), n = 0, base = gs_lista_base(&n), vis = gs_lista_lin(), spoiler = gs_sem_spoiler();
  int est = gs_empty_state(screen);
  gs_pager(n, vis);
  /* De Meus times para Escolher times a folha ja esta aberta: so troca o conteudo. */
  if (g5_quadro_seq - visto > 2) abre = 0.0f;
  else if (strcmp(ult, screen)) abre = 0.45f;
  snprintf(ult, sizeof ult, "%s", screen);
  visto = g5_quadro_seq;
  abre = gv_reduzir_movimento() ? 1.0f : gv_ramp_ms(abre, gv_dt, 1, (float)F05_DUR_ILHA_ABRIR_MS);
  float k = anim_saida(abre), og = gfx_opacidade_grupo;
  gs_cor((GfxRect){0.0f, 0.0f, NV_TELA_W, NV_TELA_H}, 0.0f, NV_C_GLASS_BG, 1.0f);
  if (gv_reg) { num_focus = 0; ponteiro_camada(); }
  if (focus >= base && focus < base + vis) foco_jogo = gs_page + focus - base;
  if (foco_jogo >= n) foco_jogo = n ? n - 1 : 0;

  gfx_opacidade_grupo = og * anim_clamp((k - 0.2f) / 0.8f, 0.0f, 1.0f);
  if (pag == 2) gt_vitrine_times(n);
  else if (n) gt_vitrine_jogo(&gs_games[foco_jogo], spoiler);
  else {
    int tem = esportes_favoritos_times() > 0;
    gs_cor((GfxRect)GT_Q, 28.0f, NV_C_HOME21_C_131417, 1.0f);
    if (est > 0) plrui_anel_solto(616.0f + GT_OX, 442.0f + GT_OY, 34.0f, SDL_GetTicks(), 0.85f);
    else gd_icone(est < 0 ? "aj_wifi-off" : tem ? "aj_calendar" : "aj_star", 568.0f + GT_OX, 394.0f + GT_OY, 96.0f, NV_C_GLASS_FG_66);
    gt_textos(i18n(est > 0 ? "Procurando os jogos…" : est < 0 ? "Não foi possível atualizar" : tem ? "Nenhum jogo marcado" : "Escolha os times que você segue"),
              i18n(est < 0 ? "Confira a internet e tente de novo." : tem ? "Quando sair a data do próximo jogo, ele aparece aqui." : "Os jogos deles aparecem primeiro na Agenda e nos avisos."));
  }
  gfx_opacidade_grupo = og;

  const float x = 1260.0f + GS_DX, w = 584.0f;
  int mostra = n - gs_page > vis ? vis : n - gs_page;
  if (mostra < 0) mostra = 0;
  float h = pag == 2 ? 147.0f + 72.0f * (float)(1 + mostra) - 8.0f + 28.0f - 31.0f
                     : 120.0f + (mostra ? 27.0f + 72.0f * (float)mostra : 0.0f) + 27.0f + 72.0f * (est < 0 ? 2.0f : 1.0f) - 8.0f + 28.0f - 31.0f;
  static float hv;
  if (abre < 0.02f || gv_reduzir_movimento()) hv = h;
  else hv += (h - hv) * (1.0f - expf(-gv_dt * 16.0f));
  GfxRect c = gd_capsula(), r = {anim_mistura(c.x, 1232.0f + GS_DX, k), 31.0f + GS_DY, anim_mistura(c.w, 640.0f, k), anim_mistura(c.h, hv, k)};
  gd_sombra(r, 36.0f, 1.0f);
  gd_painel(r, anim_mistura(c.h * 0.5f, 36.0f, k), 1, 1.0f);
  gd_relogio(r.x + r.w, 1.0f);
  gfx_opacidade_grupo = og * anim_clamp((abre - 0.12f) / 0.6f, 0.0f, 1.0f);
  GfxRecorteAnt clip = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
  gd_tx(GD_TITLE, i18n(pag == 2 ? "Escolher times" : "Meus times"), NV_C_GLASS_FG, x, 46.0f + GS_DY, 400.0f);
  gs_cor((GfxRect){1232.0f + GS_DX, 95.0f + GS_DY, 640.0f, 1.0f}, 0.0f, NV_C_GLASS_DIVIDER, 1.0f);
  float y = 120.0f + GS_DY;
  if (pag == 2) {
    char g[260], p[64];
    const EspLiga *l = esportes_catalogo_liga(gs_league);
    snprintf(g, sizeof g, "%s · %s", gs_sport >= 0 ? i18n(esportes_modalidade(gs_sport)->nome) : "", l ? l->nome : gs_comp_league.nome);
    gd_tx(GD_PAPEL(16, 600), g, NV_C_GLASS_FG_66, x, y, 440.0f);
    if (n) { snprintf(p, sizeof p, i18n("%d–%d de %d"), gs_page + 1, gs_page + mostra, n); gs_tx_dir(GD_PAPEL(16, 600), p, NV_C_GLASS_FG_66, x + w, y, 140.0f); }
    y += 27.0f;
    gd_linha(2021, "aj_search", query[0] ? query : i18n("Buscar time"), !n && est > 0 ? i18n("Carregando…") : NULL, NULL, x, y, w); y += 72.0f;
    for (int j = 0; j < mostra; j++, y += 72.0f) {
      const EspParticipante *t = esportes_time(gs_team_ids[gs_page + j]);
      EspEvento e = gs_team_event(gs_team_ids[gs_page + j]);
      int on = esportes_segue_time(&e, 0);
      gs_chave = 0x5000000 + gs_page + j;
      gd_linha(2800 + j, on ? "aj_star" : "aj_shield", t->nome, NULL, on ? gd_liga : gd_desliga, x, y, w);
    }
    gs_chave = 0;
  } else {
    if (mostra) { gd_tx(GD_PAPEL(16, 600), i18n("Agora e a seguir"), NV_C_GLASS_FG_66, x, y, w); y += 27.0f; }
    for (int j = 0; j < mostra; j++, y += 72.0f) {
      const EspEvento *e = &gs_games[gs_page + j];
      char t[260], s[220], did[128], dn[160], dia[64];
      if (e->nParticipantes == 2) snprintf(t, sizeof t, "%s × %s", gj_curto(&e->participantes[0]), gj_curto(&e->participantes[1]));
      else snprintf(t, sizeof t, "%s", e->nome);
      const char *cn = gs_evento_canal(e, did, sizeof did, dn, sizeof dn);
      if (!cn[0] && e->nEmissoras) cn = e->emissoras[0];
      snprintf(dia, sizeof dia, "%s", gs_dia(e->inicio));
      if (e->estado == 1) snprintf(s, sizeof s, "%s%s%s", cn, cn[0] ? " · " : "", i18n("ao vivo"));
      else snprintf(s, sizeof s, "%s, %s%s%s", dia, gs_hora(e->inicio), cn[0] ? " · " : "", cn);
      gs_chave = 0x5100000 + gs_page + j;
      gd_linha(2200 + j, e->estado == 1 ? "aj_radio" : "aj_calendar", t, s, gd_seta, x, y, w);
    }
    gs_chave = 0;
    char seg[320], tit[96];
    int nt = esportes_favoritos_times();
    gt_seguidos(seg, sizeof seg);
    gd_tx(GD_PAPEL(16, 600), i18n("Quem você segue"), NV_C_GLASS_FG_66, x, y, w); y += 27.0f;
    if (nt == 1) snprintf(tit, sizeof tit, "%s", i18n("1 time"));
    else if (nt) snprintf(tit, sizeof tit, i18n("%d times"), nt);
    else snprintf(tit, sizeof tit, "%s", i18n("Escolher times"));
    if (est < 0) { gd_linha(2034, "aj_rotate-cw", i18n("Tentar novamente"), NULL, NULL, x, y, w); y += 72.0f; }
    gd_linha(2022, nt ? "aj_star" : "aj_plus", tit, nt ? (seg[0] ? seg : i18n("Escolher times")) : NULL, gd_seta, x, y, w);
  }
  gfx_recorte_voltar(clip);
  gfx_opacidade_grupo = og;
}
static int gt_seta(SDL_Keycode k) {
  int pag = gt_pagina(), n = 0;
  if (!pag) return 0;
  if (k == SDLK_LEFT || k == SDLK_RIGHT) return 1;
  int base = gs_lista_base(&n), vis = gs_lista_lin(), at = focus >= base && focus < base + vis ? gs_page + focus - base : -1;
  int ini = pag == 2 ? 2021 : -1, fim = pag == 1 ? 2022 : -1, erro = pag == 1 && gs_empty_state(screen) < 0;
  if (at < 0) {
    if (focus == 2034) { if (k == SDLK_DOWN) focus = 2022; else if (n) at = n; }
    else if (focus == 2022 && k == SDLK_UP) { if (erro) focus = 2034; else at = n; }
    else if (focus == 2021 && k == SDLK_DOWN) at = -1;
    else return 1;
    if (focus == 2034 && at < 0) return 1;
    if (focus == 2022 && k == SDLK_DOWN) return 1;
  }
  at += k == SDLK_DOWN ? 1 : -1;
  if (at < 0) { if (ini > 0) focus = ini; return 1; }
  if (at >= n) { if (fim > 0) focus = erro ? 2034 : fim; return 1; }
  gs_page = gd_topo(gs_page, at, vis, n, 1);
  focus = base + at - gs_page;
  return 1;
}
