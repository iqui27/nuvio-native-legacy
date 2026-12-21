/* Fluxo 05 · E-01 Sports Hub (dOd93):
 * - Subheader (Esportes + Ao vivo e a seguir + Buscar 2021, Ligas e esportes 2010,
 *   Meus times 2001, Filtros 2002, Agenda completa 2003)
 * - Hero (48, 208, 1196, 496) with Assistir ao vivo (2060, default focus) & Detalhes (2061)
 * - Agenda right column (3000..3003) opening Match Center directly expanded (T0b)
 * - Modalities shelf starting at y=728 (2070..2073) opening E-02 on that sport (T6)
 * - 100% NV_* tokens, spoiler-free masking, and long-OK Where to Watch (C-08) */

static float gs_hero_t = 1.0f;
static float gs_fixture_expand[4] = {1.0f, 0.0f, 0.0f, 0.0f};

static void gs_hub_agenda_sync(void) {
  char prevId[100] = "", prevMod[32] = "", prevLig[80] = "";
  if (gs_hero_idx >= 0 && gs_hero_idx < gs_agenda_n) {
    int k = gs_agenda_ids[gs_hero_idx];
    if (k >= 0 && k < gs_n) {
      snprintf(prevId, sizeof prevId, "%s", gs_games[k].id);
      snprintf(prevMod, sizeof prevMod, "%s", gs_games[k].modalidade);
      snprintf(prevLig, sizeof prevLig, "%s", gs_games[k].ligaId);
    }
  }
  gs_agenda_n = 0;
  for (int i = 0; i < gs_n && gs_agenda_n < 4; i++) {
    gs_agenda_ids[gs_agenda_n++] = i;
  }
  if (gs_agenda_n == 0) {
    gs_hero_idx = 0;
    gs_hero_prev = -1;
    gs_hero_t = 1.0f;
    return;
  }
  if (prevId[0]) {
    for (int i = 0; i < gs_agenda_n; i++) {
      const EspEvento *g = &gs_games[gs_agenda_ids[i]];
      if (!strcmp(g->id, prevId) && !strcmp(g->modalidade, prevMod) && !strcmp(g->ligaId, prevLig)) {
        gs_hero_idx = i;
        return;
      }
    }
  }
  if (gs_hero_idx >= gs_agenda_n) gs_hero_idx = 0;
}

static void gs_hub_hero_select(int idx) {
  if (idx < 0 || idx >= gs_agenda_n || idx == gs_hero_idx) return;
  /* Reduced motion keeps the old and new cards in the same state order. The
   * geometry stays put, while the shared 120 ms fade makes the replacement
   * legible on a TV viewed from distance. */
  gs_hero_prev = gs_hero_idx;
  gs_hero_idx = idx;
  gs_hero_t = 0.0f;
}

static int gs_hub_sport_slots(int slots[4]) {
  int n = 0;
  for (int m = 0; m < esportes_modalidades_n() && n < 4; m++) {
    if (esportes_habilitado(m)) slots[n++] = m;
  }
  for (int m = 0; m < esportes_modalidades_n() && n < 4; m++) {
    int dup = 0;
    for (int j = 0; j < n; j++) if (slots[j] == m) dup = 1;
    if (!dup) slots[n++] = m;
  }
  return n;
}

static void gs_hub_hold(int id, int unused) {
  (void)unused;
  gs_hub_agenda_sync();
  const EspEvento *ev = NULL;
  if (id >= 3000 && id < 3000 + gs_agenda_n) {
    ev = &gs_games[gs_agenda_ids[id - 3000]];
  } else if ((id == 2060 || id == 2061) && gs_agenda_n > 0) {
    ev = &gs_games[gs_agenda_ids[gs_hero_idx]];
  }
  if (ev) {
    focus = id;
    gs_watch_abrir(ev, (GfxRect){48.0f, 208.0f, 1196.0f, 496.0f});
  }
}

static void gs_hub_draw_hero_card(const EspEvento *e, GfxRect heroR, float alpha, int spoiler, int interactive) {
  if (!e || alpha <= 0.01f) return;
  float og = gfx_opacidade_grupo;
  gfx_opacidade_grupo = og * alpha;
  int sport = gs_sport_id(e->modalidade);
  if (sport < 0) sport = 0;
  float radPx = (float)NV_R_PANEL;

  gs_preview_desenhar(heroR, e, sport, 1.0f, radPx, 1, 0, 0);
  {
    GfxRecorteAnt ant = gfx_recorte_dentro(heroR.x, heroR.y, heroR.w, heroR.h);
    /* Smooth horizontal + bottom gradient transition between dark left half and stadium art (P2-05). */
    gfx_veu_css(heroR, 2, 0.0f, 0.78f, 0.96f);
    gfx_veu_css(heroR, 0, 0.0f, 0.58f, 0.72f);
    gfx_recorte_voltar(ant);
  }
  gs_anel(heroR, radPx, (float)NV_BORDER_FLOW00_HAIRLINE, NV_C_STROKE_SOFT, 0.85f);

  float cx = heroR.x + 36.0f;
  float cy = heroR.y + 42.0f;
  const char *stBadge = e->estado == 1 ? i18n("Ao vivo")
                      : e->estado == 2 ? i18n("Encerrado")
                      : i18n("Em breve");
  TxtLinha bl = txt_linha_bruta(TXT_G16B, stBadge, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  GfxRect badgeR = {cx, cy, (float)bl.w + 42.0f, 32.0f};
  gs_cor(badgeR, (float)NV_R_BADGE, e->estado == 1 ? NV_C_STATUS_RED_TINT : NV_C_GLASS_CHIP, 1.0f);
  gs_cor((GfxRect){cx + 12.0f, cy + 12.0f, 8.0f, 8.0f}, 4.0f,
         e->estado == 1 ? NV_C_STATUS_RED : NV_C_GLASS_FG_66, 1.0f);
  txt_desenhar(bl, cx + 28.0f, cy + (badgeR.h - (float)bl.h) * 0.5f);

  /* Clock / status detail next to badge (masked when Ocultar placares is ON) */
  if (e->detalhe[0] && !(spoiler && e->estado != 0)) {
    gs_tx(TXT_ILHA_SUB, e->detalhe, NV_C_GLASS_FG_88, cx + badgeR.w + 14.0f, cy + 5.0f, heroR.w * 0.42f);
  }

  /* League name below status badge */
  gs_tx(TXT_ILHA_CORPO, e->liga, NV_C_GLASS_FG_88, cx, cy + 48.0f, heroR.w * 0.56f);

  /* Matchup headline & score (masked as "–" when Ocultar placares is ON) */
  float ty = heroR.y + 150.0f;
  if (e->nParticipantes == 2) {
    for (int p = 0; p < 2; p++) {
      gs_team(&e->participantes[p], sport, cx, ty + (float)p * 74.0f, 52.0f);
      TxtLinha tn = txt_linha_corta_bruta(TXT_ILHA_TITULO, e->participantes[p].nome,
                                          GFX_TOK_BYTES(NV_C_GLASS_FG), 255, heroR.w * 0.46f);
      txt_desenhar(tn, cx + 68.0f, ty + (float)p * 74.0f + 4.0f);
      const char *pts = (e->estado == 0) ? ""
                      : (spoiler ? "–"
                      : (e->participantes[p].pontos[0] ? e->participantes[p].pontos : "0"));
      if (pts[0]) {
        TxtLinha pl = txt_linha_bruta(TXT_AJ_NUM58, pts, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
        txt_desenhar(pl, cx + heroR.w * 0.58f - (float)pl.w, ty + (float)p * 74.0f - 2.0f);
      }
    }
  } else {
    gs_tx(TXT_ILHA_TITULO, e->nome, NV_C_GLASS_FG, cx, ty + 20.0f, heroR.w * 0.68f);
  }

  /* Hero CTA row: 2060 Assistir ao vivo (default focus) + 2061 Detalhes (T0, dynamic widths) */
  if (interactive) {
    float by = heroR.y + heroR.h - 90.0f;
    const char *tPlay = i18n("Assistir ao vivo"), *tDet = i18n("Detalhes");
    float bwPlay = fmaxf(232.0f, gs_pill_btn_w(tPlay, "pl_play-f"));
    float bwDet = fmaxf(182.0f, gs_pill_btn_w(tDet, "aj_arrow-up-right"));
    gv_button(2060, tPlay, "pl_play-f", cx, by, bwPlay, 0, 0);
    ponteiro_alvo_segurar(gs_hub_hold);
    gv_button(2061, tDet, "aj_arrow-up-right", cx + bwPlay + 14.0f, by, bwDet, 0, 0);
    ponteiro_alvo_segurar(gs_hub_hold);
  }
  gfx_opacidade_grupo = og;
}

static void gs_hub_draw_inner(int draw_hero) {
  float sx = GV_MW / 1824.0f;
  int spoiler = gs_sem_spoiler();

  /* Hero crossfade uses the shared 160 ms normal / 120 ms reduced contract.
   * Reduced motion removes the agenda spring, but keeps the card replacement
   * observable and interruptible from its displayed pose. */
  if (gv_dt > 0.0f) {
    if (gs_hero_t < 1.0f) {
      float dur = gv_reduzir_movimento() ? (float)F05_DUR_REDUZIDO_MS / 1000.0f :
                                          (float)F05_DUR_VEU_MS / 1000.0f;
      gs_hero_t = fminf(1.0f, gs_hero_t + gv_dt / dur);
      if (gs_hero_t >= 1.0f) gs_hero_prev = -1;
    }
    for (int i = 0; i < 4; i++) {
      float goal = (i == gs_hero_idx) ? 1.0f : 0.0f;
      gs_fixture_expand[i] = gv_reduzir_movimento()
        ? goal
        : (float)f05_mola1_passo(gs_fixture_expand[i], goal, gv_dt, 14.0);
    }
  }

  /* Sync Hero preview smoothly when Agenda row (3000..3003) is focused */
  if (focus >= 3000 && focus < 3000 + gs_agenda_n) {
    gs_hub_hero_select(focus - 3000);
  }

  /* 1. Subheader row (y=130..186): Esportes + Ao vivo e a seguir + 5 dynamic-width pills (F05-P1-06) */
  {
    float subY = 132.0f;
    const char *titTxt = i18n("Esportes");
    TxtLinha tlTit = txt_linha_bruta(TXT_ILHA_TITULO, titTxt, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    txt_desenhar(tlTit, GV_MX, subY + 2.0f);
    gs_tx(TXT_ILHA_CORPO, i18n("Ao vivo e a seguir"), NV_C_GLASS_FG_66,
          GV_MX + (float)tlTit.w + 20.0f, subY + 12.0f, 360.0f);

    const char *tBuscar = query[0] ? query : i18n("Buscar");
    const char *tLigas = i18n("Ligas e esportes");
    const char *tTimes = i18n("Meus times");
    const char *tFiltros = i18n("Filtros");
    const char *tAgenda = i18n("Agenda completa");
    float bwBuscar = fminf(260.0f, fmaxf(136.0f, gs_pill_btn_w(tBuscar, "aj_search")));
    float bwLigas = fmaxf(210.0f, gs_pill_btn_w(tLigas, "aj_rows-3"));
    float bwTimes = fmaxf(170.0f, gs_pill_btn_w(tTimes, "aj_star"));
    float bwFiltros = fmaxf(130.0f, gs_pill_btn_w(tFiltros, "aj_sliders-horizontal"));
    float bwAgenda = fmaxf(210.0f, gs_pill_btn_w(tAgenda, "aj_calendar-clock"));
    float gap = 12.0f * sx;
    float rx = GV_MX + GV_MW;
    float xAgenda = rx - bwAgenda;
    float xFiltros = xAgenda - gap - bwFiltros;
    float xTimes = xFiltros - gap - bwTimes;
    float xLigas = xTimes - gap - bwLigas;
    float xBuscar = xLigas - gap - bwBuscar;

    gv_button(2021, tBuscar, "aj_search", xBuscar, subY - 2.0f, bwBuscar, query[0] != 0, 1);
    gv_button(2010, tLigas, "aj_rows-3", xLigas, subY - 2.0f, bwLigas, gs_hub_league[0] != 0 || gs_sport >= 0, 1);
    gv_button(2001, tTimes, "aj_star", xTimes, subY - 2.0f, bwTimes, gs_so_meus_times, 1);
    gv_button(2002, tFiltros, "aj_sliders-horizontal", xFiltros, subY - 2.0f, bwFiltros, spoiler || gs_so_meus_times, 1);
    gv_button(2003, tAgenda, "aj_calendar-clock", xAgenda, subY - 2.0f, bwAgenda, 0, 1);
  }

  /* 2. Hero (48, 208, 1196, 496) + Agenda column (1268, 208, 604, 496) */
  gs_hub_agenda_sync();
  if (draw_hero && gv_reg && focus < 0 && gs_agenda_n > 0) focus = 2060;
  {
    float heroW = 1196.0f * sx;
    float midGap = 24.0f * sx;
    float agW = GV_MW - heroW - midGap;
    float midY = 208.0f, midH = 496.0f;
    GfxRect heroR = {GV_MX, midY, heroW, midH};
    GfxRect agR = {GV_MX + heroW + midGap, midY, agW, midH};

    if (draw_hero) {
      if (gs_agenda_n > 0) {
        if (gs_hero_prev >= 0 && gs_hero_prev < gs_agenda_n && gs_hero_t < 1.0f) {
          gs_hub_draw_hero_card(&gs_games[gs_agenda_ids[gs_hero_prev]], heroR, 1.0f - gs_hero_t, spoiler, 0);
          gs_hub_draw_hero_card(&gs_games[gs_agenda_ids[gs_hero_idx]], heroR, gs_hero_t, spoiler, 1);
        } else {
          gs_hub_draw_hero_card(&gs_games[gs_agenda_ids[gs_hero_idx]], heroR, 1.0f, spoiler, 1);
        }
      } else {
        int st = gs_empty_state("esportes-ligas");
        gs_cor(heroR, (float)NV_R_PANEL, NV_C_GLASS_SOLID, 0.92f);
        gs_anel(heroR, (float)NV_R_PANEL, (float)NV_BORDER_FLOW00_HAIRLINE, NV_C_STROKE_SOFT, 0.8f);
        if (st > 0) {
          plrui_anel_solto(heroR.x + 48.0f, heroR.y + 52.0f, 26.0f, SDL_GetTicks(), 0.85f);
          gs_tx(TXT_ILHA_TITULO, i18n("Carregando…"), NV_C_GLASS_FG, heroR.x + 88.0f, heroR.y + 38.0f, heroW - 140.0f);
        } else {
          int failed = st < 0;
          gfx_icone((GfxRect){heroR.x + 42.0f, heroR.y + 44.0f, 44.0f, 44.0f},
                    failed ? "aj_wifi-off" : "aj_calendar", GFX_TOK_RGBA(NV_C_GLASS_FG_66));
          gs_tx(TXT_ILHA_TITULO,
                i18n(failed ? "Não foi possível atualizar os eventos" : "Nenhum resultado"),
                NV_C_GLASS_FG, heroR.x + 102.0f, heroR.y + 46.0f, heroW - 150.0f);
          gs_tx(TXT_ILHA_CORPO,
                i18n(failed ? "Não foi possível carregar. Use Atualizar para tentar novamente."
                            : "Ajuste a busca ou restaure todas as ligas e esportes."),
                NV_C_GLASS_FG_66, heroR.x + 102.0f, heroR.y + 104.0f, heroW - 150.0f);
          gv_button(failed ? 2034 : 2062, i18n(failed ? "Atualizar" : "Limpar filtros"),
                    "aj_rotate-cw", heroR.x + 102.0f, heroR.y + 170.0f, 240.0f, 0, 0);
        }
      }
    }

    /* Agenda column right of Hero */
    {
      float ax = agR.x + 12.0f, aw = agR.w - 16.0f;
      gs_tx(TXT_ILHA_NOME, i18n("Hoje"), NV_C_GLASS_FG, ax, agR.y + 4.0f, aw * 0.55f);
      char dateLbl[64] = "";
      time_t now = time(NULL);
      struct tm lt;
      if (gs_hub_league_name[0]) snprintf(dateLbl, sizeof dateLbl, "%s", gs_hub_league_name);
      else if (localtime_r(&now, &lt)) strftime(dateLbl, sizeof dateLbl, ajustes_idioma() == IDIOMA_EN ? "%m/%d" : "%d/%m", &lt);
      if (dateLbl[0]) {
        TxtLinha hl = txt_linha_corta_bruta(TXT_ILHA_SUB, dateLbl, GFX_TOK_BYTES(NV_C_GLASS_FG_66), 255, aw * 0.45f);
        txt_desenhar(hl, agR.x + agR.w - 4.0f - (float)hl.w, agR.y + 8.0f);
      }

      if (gs_agenda_n > 0) {
        GfxRecorteAnt ant = gfx_recorte_dentro(agR.x, agR.y + 42.0f, agR.w, agR.h - 44.0f);
        float fy = agR.y + 48.0f;
        for (int i = 0; i < gs_agenda_n && i < 4; i++) {
          const EspEvento *fx = &gs_games[gs_agenda_ids[i]];
          float rowH = 104.0f;
          int id = 3000 + i;
          int foc = gv_btn_foc(id);
          GfxRect rr = {ax, fy, aw, rowH};
          if (foc) plrui_pilula_foco(gv_foco_folha(rr), 1.0f);
          else if (i == gs_hero_idx) gs_cor(rr, (float)NV_R_CARD, NV_C_GLASS_CHIP, 1.0f);
          else gs_cor(rr, (float)NV_R_CARD, NV_C_CARD_SOFT, 1.0f);

          float cr, cg, cb;
          gv_tinta(foc, 0, &cr, &cg, &cb);

          char kick[24] = "";
          struct tm tm;
          if (localtime_r(&fx->inicio, &tm)) hora_tela(kick, sizeof kick, &tm);
          const char *timeTxt = (fx->estado == 1) ? i18n("Ao vivo") : (kick[0] ? kick : "–");
          TxtLinha kl = txt_linha_corta_bruta(TXT_ILHA_NOME, timeTxt, (int)(cr * 255), (int)(cg * 255), (int)(cb * 255), 255, 108.0f);
          txt_desenhar(kl, rr.x + 16.0f, rr.y + 18.0f);
          TxtLinha hj = txt_linha_corta_bruta(TXT_ILHA_SUB, i18n("Hoje"), (int)(cr * 190), (int)(cg * 190), (int)(cb * 190), 255, 108.0f);
          txt_desenhar(hj, rr.x + 16.0f, rr.y + 54.0f);

          float tx = rr.x + 128.0f, tw = aw - 144.0f;
          TxtLinha ml = txt_linha_corta_bruta(TXT_ILHA_SUB, fx->liga, (int)(cr * 195), (int)(cg * 195), (int)(cb * 195), 255, tw);
          txt_desenhar(ml, tx, rr.y + 12.0f);

          char vsTxt[280];
          if (fx->nParticipantes == 2) {
            const char *s0 = (fx->estado == 0 || spoiler) ? "" : fx->participantes[0].pontos;
            const char *s1 = (fx->estado == 0 || spoiler) ? "" : fx->participantes[1].pontos;
            const char *n0 = fx->participantes[0].curto[0] ? fx->participantes[0].curto : fx->participantes[0].nome;
            const char *n1 = fx->participantes[1].curto[0] ? fx->participantes[1].curto : fx->participantes[1].nome;
            if (s0[0] && s1[0]) snprintf(vsTxt, sizeof vsTxt, "%s %s × %s %s", n0, s0, s1, n1);
            else snprintf(vsTxt, sizeof vsTxt, "%s × %s", n0, n1);
          } else {
            snprintf(vsTxt, sizeof vsTxt, "%s", fx->nome);
          }
          TxtLinha vl = txt_linha_corta_bruta(TXT_ILHA_NOME, vsTxt, (int)(cr * 255), (int)(cg * 255), (int)(cb * 255), 255, tw);
          txt_desenhar(vl, tx, rr.y + 38.0f);

          char cid[128], cnome[160];
          const char *src = espcasar_resolver_canal_preferido(fx, cid, sizeof cid, cnome, sizeof cnome, NULL, 0)
                              ? cnome : (fx->nEmissoras ? fx->emissoras[0] : i18n("Onde assistir"));
          TxtLinha el = txt_linha_corta_bruta(TXT_ILHA_SUB, src, (int)(cr * 190), (int)(cg * 190), (int)(cb * 190), 255, tw);
          txt_desenhar(el, tx, rr.y + 72.0f);

          ponteiro_alvo(rr.x, rr.y, rr.w, rr.h, point_focus, point_activate, id, 0);
          ponteiro_alvo_segurar(gs_hub_hold);
          gv_registra(id, rr.x, rr.y, rr.w, rr.h);
          fy += rowH + 10.0f;
        }
        gfx_recorte_voltar(ant);
      } else {
        gs_tx(TXT_ILHA_CORPO, i18n("Nenhum resultado"), NV_C_GLASS_FG_66, ax, agR.y + 84.0f, aw);
        if (gs_empty_state("esportes-ligas") == 0) {
          gv_button(2063, i18n("Limpar filtros"), "aj_rotate-cw", ax, agR.y + 138.0f, 220.0f, 0, 1);
        }
      }
    }
  }

  /* 3. Modalities shelf starting at y=728 (4 cards 441x201, r24) */
  {
    int slots[4];
    int ns = gs_hub_sport_slots(slots);
    gs_tx(TXT_ILHA_NOME, i18n("Explorar modalidades"), NV_C_GLASS_FG, GV_MX, 728.0f, 600.0f);
    float cw = (GV_MW - 60.0f * sx) / 4.0f;
    float ch = 201.0f;
    float cy = 768.0f;
    for (int i = 0; i < ns && i < 4; i++) {
      int m = slots[i];
      int id = 2070 + i;
      int foc = gv_btn_foc(id);
      const EspModalidade *mod = esportes_modalidade(m);
      GfxRect r = {GV_MX + (float)i * (cw + 20.0f * sx), cy, cw, ch};
      float radPx = (float)NV_R_CONTAINER;
      gs_cor(r, radPx, NV_C_SOLID_INFO, 1.0f);
      {
        GfxRecorteAnt ca = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
        esportesui_fundo(r, m, foc);
        gs_cor((GfxRect){r.x, r.y + r.h * 0.42f, r.w, r.h * 0.58f}, 0.0f, NV_C_FLOW00_TITLE_SCRIM, 0.92f);
        gfx_recorte_voltar(ca);
      }
      if (foc) gv_linha_foco(r, radPx, 1.0f);
      else gs_anel(r, radPx, (float)NV_BORDER_FLOW00_HAIRLINE, NV_C_STROKE_SOFT, 0.85f);

      char icon[64];
      snprintf(icon, sizeof icon, "esp_%s", mod->id);
      gfx_icone((GfxRect){r.x + 22.0f, r.y + ch - 76.0f, 24.0f, 24.0f}, icon, GFX_TOK_RGBA(NV_C_GLASS_FG));

      int cnt = 0, liveC = 0;
      for (int g = 0; g < gs_n; g++) {
        if (!strcmp(gs_games[g].modalidade, mod->id)) {
          cnt++;
          if (gs_games[g].estado == 1) liveC++;
        }
      }
      char sub[80];
      if (liveC > 0) snprintf(sub, sizeof sub, "%d %s", liveC, i18n("ao vivo"));
      else if (cnt > 0) snprintf(sub, sizeof sub, "%d %s", cnt, i18n(cnt == 1 ? "partida" : "partidas"));
      else snprintf(sub, sizeof sub, "%s", i18n("Ligas"));

      gs_tx(TXT_ILHA_NOME, i18n(mod->nome), NV_C_GLASS_FG, r.x + 54.0f, r.y + ch - 80.0f, cw - 76.0f);
      gs_tx(TXT_ILHA_SUB, sub, NV_C_GLASS_FG_88, r.x + 22.0f, r.y + ch - 42.0f, cw - 44.0f);
      ponteiro_alvo(r.x, r.y, r.w, r.h, point_focus, point_activate, id, 0);
      gv_registra(id, r.x, r.y, r.w, r.h);
    }
  }
}

static void gs_hub_draw_backdrop_only(void) {
  gs_hub_draw_inner(0);
}

static void gs_hub(void) {
  gs_hub_draw_inner(1);
}

static int gs_hub_activate(void) {
  if (strcmp(screen, "esportes-ligas")) return 0;
  if (focus == 2010) {
    gs_picker_abrir(focus, gs_sport >= 0 ? gs_sport : 0, 0);
    return 1;
  }
  if (focus == 2003) {
    gs_open("esportes-hoje");
    return 1;
  }
  if (focus == 2060) {
    gs_hub_agenda_sync();
    if (gs_agenda_n > 0) {
      const EspEvento *ev = &gs_games[gs_agenda_ids[gs_hero_idx]];
      char cid[128] = "";
      if (ev->estado == 1 && espcasar_resolver_canal_preferido(ev, cid, sizeof cid, NULL, 0, NULL, 0) && cid[0]) {
        if (guia_pedir_canal_id(cid)) return 1;
      }
      gs_event_open_origem(ev, 0, 0, GS_ORIGEM_HUB_HERO, (GfxRect){48.0f, 208.0f, 1196.0f, 496.0f});
    }
    return 1;
  }
  if (focus == 2061) {
    gs_hub_agenda_sync();
    if (gs_agenda_n > 0) {
      gs_event_open_origem(&gs_games[gs_agenda_ids[gs_hero_idx]], 0, 0,
                           GS_ORIGEM_HUB_HERO, (GfxRect){48.0f, 208.0f, 1196.0f, 496.0f});
    }
    return 1;
  }
  if (focus == 2062 || focus == 2063) {
    query[0] = 0;
    gs_sport = -1;
    gs_so_meus_times = 0;
    gs_hub_league[0] = 0;
    gs_hub_league_name[0] = 0;
    gs_hero_idx = 0;
    gs_hero_prev = -1;
    esportes_catalogo_iniciar(-1, 0);
    gs_revision = ~0u;
    focus = 2010;
    return 1;
  }
  if (focus >= 2070 && focus < 2074) {
    int slots[4], ns = gs_hub_sport_slots(slots);
    int at = focus - 2070;
    if (at < ns) {
      /* Open E-02 pre-selected on the modality (never skip league picker). */
      gs_picker_abrir(focus, slots[at], 1);
    }
    return 1;
  }
  if (focus >= 3000 && focus < 3004) {
    int at = focus - 3000;
    gs_hub_agenda_sync();
    if (at < gs_agenda_n) {
      gs_event_open_origem(&gs_games[gs_agenda_ids[at]], 1, 0,
                           GS_ORIGEM_HUB_AGENDA, (GfxRect){48.0f, 208.0f, 1196.0f, 496.0f});
    }
    return 1;
  }
  return 0;
}
