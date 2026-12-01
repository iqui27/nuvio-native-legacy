/* Onda 2 Sports Hub (H1xe5G / hgSiG):
 * - V6j4Pf subheader (title, live green pill, Buscar, Ligas e esportes, Meus times, Filtros)
 * - bz596 Hero 1216x524 + Agenda $glass-island 584x524 (160ms crossfade, expanding rows,
 *   Sem spoilers score masking, muted preview tag, empty-filter recovery CTA)
 * - yMREu 4-card Explore Sports shelf (441x201, r24)
 * - u5p8tO key hints bar */

static int gs_agenda_ids[4], gs_agenda_n, gs_hero_idx, gs_hero_prev = -1;
static float gs_hero_t = 1.0f;
static float gs_fixture_expand[4] = {1.0f, 0.0f, 0.0f, 0.0f};

static void gs_hub_agenda_sync(void) {
  int prevId = (gs_hero_idx >= 0 && gs_hero_idx < gs_agenda_n) ? gs_agenda_ids[gs_hero_idx] : -1;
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
  if (prevId >= 0) {
    for (int i = 0; i < gs_agenda_n; i++) {
      if (gs_agenda_ids[i] == prevId) { gs_hero_idx = i; return; }
    }
  }
  if (gs_hero_idx >= gs_agenda_n) gs_hero_idx = 0;
}

static void gs_hub_hero_select(int idx) {
  if (idx < 0 || idx >= gs_agenda_n || idx == gs_hero_idx) return;
  if (ajustes_animacoes_reduzidas()) {
    gs_hero_prev = -1;
    gs_hero_idx = idx;
    gs_hero_t = 1.0f;
    return;
  }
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

static int gs_hub_count_live(void) {
  int c = 0;
  for (int i = 0; i < gs_n; i++) if (gs_games[i].estado == 1) c++;
  return c;
}

static void gs_hub_draw_hero_card(const EspEvento *e, GfxRect heroR, float alpha, int spoiler, int interactive) {
  if (!e || alpha <= 0.01f) return;
  float og = gfx_opacidade_grupo;
  gfx_opacidade_grupo = og * alpha;
  int sport = gs_sport_id(e->modalidade);
  if (sport < 0) sport = 0;
  float rad = 28.0f / fmaxf(1.0f, heroR.h);

  gfx_cor(heroR, rad, 0.063f, 0.118f, 0.161f, 1.0f);
  {
    GfxRecorteAnt ant = gfx_recorte_dentro(heroR.x, heroR.y, heroR.w, heroR.h);
    esportesui_fundo(heroR, sport, 1);
    gfx_cor((GfxRect){heroR.x, heroR.y, heroR.w * 0.68f, heroR.h}, 0.0f, 0.055f, 0.059f, 0.106f, 0.78f);
    gfx_cor((GfxRect){heroR.x, heroR.y + heroR.h * 0.45f, heroR.w, heroR.h * 0.55f},
            0.0f, 0.031f, 0.035f, 0.063f, 0.72f);
    gfx_recorte_voltar(ant);
  }
  gfx_vidro_aro(heroR, rad, 1.2f, 1, 1, 1, 0.14f);

  float cx = heroR.x + 38.0f;
  float cy = heroR.y + 34.0f;
  const char *stBadge = e->estado == 1 ? i18n("AO VIVO")
                      : e->estado == 2 ? i18n("Encerrado")
                      : i18n("A SEGUIR");
  TxtLinha bl = txt_linha_bruta(TXT_G16B, stBadge, 245, 243, 246, 255);
  GfxRect badgeR = {cx, cy, (float)bl.w + 46.0f, 34.0f};
  gfx_cor(badgeR, 7.0f / badgeR.h, 0.098f, 0.075f, 0.118f, 0.86f);
  if (e->estado == 1) {
    gfx_cor((GfxRect){cx + 14.0f, cy + 12.5f, 9.0f, 9.0f}, 0.5f, 1.0f, 0.39f, 0.77f, 1.0f);
  } else {
    gfx_cor((GfxRect){cx + 14.0f, cy + 12.5f, 9.0f, 9.0f}, 0.5f, 0.72f, 0.70f, 0.76f, 1.0f);
  }
  txt_desenhar(bl, cx + 31.0f, cy + (badgeR.h - (float)bl.h) * 0.5f);

  /* Muted initial preview badge top-right inside Hero */
  {
    const char *mtxt = i18n("Prévia sem som");
    TxtLinha ml = txt_linha_bruta(TXT_G18M, mtxt, 245, 243, 246, 255);
    GfxRect mr = {heroR.x + heroR.w - (float)ml.w - 64.0f, cy, (float)ml.w + 38.0f, 34.0f};
    gfx_cor(mr, 11.0f / mr.h, 0.055f, 0.059f, 0.071f, 0.78f);
    gfx_icone((GfxRect){mr.x + 12.0f, mr.y + 8.0f, 18.0f, 18.0f}, "aj_volume-2", 0.72f, 0.74f, 0.78f, 1.0f);
    txt_desenhar(ml, mr.x + 34.0f, mr.y + (mr.h - (float)ml.h) * 0.5f);
  }

  /* Matchup headline & score (masked when Sem spoilers is active) */
  float ty = heroR.y + 132.0f;
  if (e->nParticipantes == 2) {
    for (int p = 0; p < 2; p++) {
      gs_team(&e->participantes[p], sport, cx, ty + (float)p * 74.0f, 52.0f);
      TxtLinha tn = txt_linha_corta_bruta(TXT_ILHA_TITULO, e->participantes[p].nome,
                                          245, 243, 246, 255, heroR.w * 0.52f);
      txt_desenhar(tn, cx + 68.0f, ty + (float)p * 74.0f + 4.0f);
      const char *pts = (e->estado == 0) ? ""
                      : (spoiler ? "–"
                      : (e->participantes[p].pontos[0] ? e->participantes[p].pontos : "0"));
      if (pts[0]) {
        TxtLinha pl = txt_linha_bruta(TXT_AJ_NUM58, pts, 245, 243, 246, 255);
        txt_desenhar(pl, cx + heroR.w * 0.62f - (float)pl.w, ty + (float)p * 74.0f - 2.0f);
      }
    }
  } else {
    gv_label(TXT_ILHA_TITULO, e->nome, cx, ty + 20.0f, heroR.w * 0.68f, 0);
  }

  /* Source & metadata strip */
  {
    char meta[320] = "", kick[32] = "";
    struct tm tm;
    if (localtime_r(&e->inicio, &tm)) hora_tela(kick, sizeof kick, &tm);
    char cid[128], cnome[160];
    const char *src = espcasar_resolver_canal_preferido(e, cid, sizeof cid, cnome, sizeof cnome, NULL, 0)
                        ? cnome : (e->nEmissoras ? e->emissoras[0] : "");
    snprintf(meta, sizeof meta, "%s%s%s%s%s",
             e->liga,
             src[0] ? " · " : "", src,
             e->detalhe[0] ? " · " : (kick[0] ? " · " : ""),
             e->detalhe[0] ? e->detalhe : kick);
    gv_label(TXT_ILHA_NOME, meta, cx, heroR.y + 340.0f, heroR.w * 0.72f, 1);
  }

  if (interactive) {
    gv_button(2060, i18n("Detalhes do jogo"), "pl_play-f", cx, heroR.y + heroR.h - 86.0f, 250.0f, 0, 0);
    gv_button(2061, i18n("Onde assistir"), "aj_tv", cx + 264.0f, heroR.y + heroR.h - 86.0f, 224.0f, 0, 0);
  }
  gfx_opacidade_grupo = og;
}

static void gs_hub(void) {
  float sx = GV_MW / 1824.0f;
  float ar, ag, ab;
  ajustes_acento(&ar, &ag, &ab);
  int spoiler = gs_sem_spoiler();

  /* Advance 160 ms Hero crossfade & agenda expansion springs */
  if (ajustes_animacoes_reduzidas()) {
    gs_hero_t = 1.0f;
    gs_hero_prev = -1;
    for (int i = 0; i < 4; i++) gs_fixture_expand[i] = (i == gs_hero_idx) ? 1.0f : 0.0f;
  } else if (gv_dt > 0.0f) {
    if (gs_hero_t < 1.0f) {
      gs_hero_t = fminf(1.0f, gs_hero_t + gv_dt / 0.160f);
      if (gs_hero_t >= 1.0f) gs_hero_prev = -1;
    }
    for (int i = 0; i < 4; i++) {
      float goal = (i == gs_hero_idx) ? 1.0f : 0.0f;
      gs_fixture_expand[i] += (goal - gs_fixture_expand[i]) * (1.0f - expf(-14.0f * gv_dt));
    }
  }

  /* If a fixture row is focused (3000..3003), sync Hero preview smoothly */
  if (focus >= 3000 && focus < 3000 + gs_agenda_n) {
    gs_hub_hero_select(focus - 3000);
  }

  /* 1. V6j4Pf Subheader (y=162, safely below gv_topbar chip strip y=96..152) */
  {
    float subY = 162.0f;
    gv_label(TXT_TITULO2, i18n("Esportes"), GV_MX, subY, 240.0f, 0);

    int liveMatches = gs_hub_count_live();
    int liveChans = gs_live(-1, NULL, NULL, NULL);
    int pillCount = liveMatches > 0 ? liveMatches : liveChans;
    char pillLbl[80];
    if (pillCount > 0) snprintf(pillLbl, sizeof pillLbl, "%d %s", pillCount, i18n("ao vivo"));
    else snprintf(pillLbl, sizeof pillLbl, "%s", i18n("Ao vivo e a seguir"));

    float pillX = GV_MX + 204.0f * sx;
    float pillW = fminf(260.0f, (float)txt_linha_bruta(TXT_G18M, pillLbl, 245, 243, 246, 255).w + 60.0f);
    GfxRect pillR = {pillX, subY + 4.0f, pillW, 40.0f};
    int pfoc = liveChans > 0 && gv_btn_foc(2076);
    gfx_cor(pillR, 0.5f, 0.086f, 0.639f, 0.290f, pfoc ? 0.38f : 0.22f);
    gfx_vidro_aro(pillR, 0.5f, pfoc ? 2.5f : 1.2f, 0.133f, 0.773f, 0.369f, pfoc ? 0.95f : 0.55f);
    gfx_cor((GfxRect){pillR.x + 16.0f, pillR.y + 15.5f, 9.0f, 9.0f}, 0.5f, 0.133f, 0.773f, 0.369f, 1.0f);
    {
      TxtLinha pl = txt_linha_corta_bruta(TXT_G18M, pillLbl, 214, 252, 226, 255, pillW - 44.0f);
      txt_desenhar(pl, pillR.x + 34.0f, pillR.y + (pillR.h - (float)pl.h) * 0.5f);
    }
    if (liveChans > 0) {
      ponteiro_alvo(pillR.x, pillR.y, pillR.w, pillR.h, point_focus, point_activate, 2076, 0);
      gv_registra(2076, pillR.x, pillR.y, pillR.w, pillR.h);
    }

    /* Right tools: Buscar (2021), Ligas e esportes (2010), Meus times (2001), Filtros (2002) */
    float bwBuscar = 152.0f * sx, bwLigas = 264.0f * sx, bwTimes = 204.0f * sx, bwFiltros = 152.0f * sx;
    float gap = 12.0f * sx;
    float rx = GV_MX + GV_MW;
    float xFiltros = rx - bwFiltros;
    float xTimes = xFiltros - gap - bwTimes;
    float xLigas = xTimes - gap - bwLigas;
    float xBuscar = xLigas - gap - bwBuscar;
    gv_button(2021, query[0] ? query : i18n("Buscar"), "aj_search", xBuscar, subY - 2.0f, bwBuscar, query[0] != 0, 1);
    gv_button(2010, i18n("Ligas e esportes"), "aj_rows-3", xLigas, subY - 2.0f, bwLigas, gs_hub_league[0] != 0 || gs_sport >= 0, 1);
    gv_button(2001, i18n("Meus times"), "aj_star", xTimes, subY - 2.0f, bwTimes, 0, 1);
    gv_button(2002, i18n("Filtros"), "aj_sliders-horizontal", xFiltros, subY - 2.0f, bwFiltros, spoiler, 1);
  }

  /* 2. bz596 Hero (1216x524) + Agenda $glass-island (584x524) at y=218..742 */
  gs_hub_agenda_sync();
  {
    float heroW = 1216.0f * sx;
    float agW = 584.0f * sx;
    float midGap = GV_MW - heroW - agW;
    float midY = 218.0f, midH = 524.0f;
    GfxRect heroR = {GV_MX, midY, heroW, midH};
    GfxRect agR = {GV_MX + heroW + midGap, midY, agW, midH};

    if (gs_agenda_n > 0) {
      if (gs_hero_prev >= 0 && gs_hero_prev < gs_agenda_n && gs_hero_t < 1.0f) {
        gs_hub_draw_hero_card(&gs_games[gs_agenda_ids[gs_hero_prev]], heroR, 1.0f - gs_hero_t, spoiler, 0);
        gs_hub_draw_hero_card(&gs_games[gs_agenda_ids[gs_hero_idx]], heroR, gs_hero_t, spoiler, 1);
      } else {
        gs_hub_draw_hero_card(&gs_games[gs_agenda_ids[gs_hero_idx]], heroR, 1.0f, spoiler, 1);
      }
    } else {
      int st = gs_empty_state("esportes-ligas");
      plrui_cartao(heroR, 28.0f, 1.0f);
      if (st > 0) {
        plrui_anel_solto(heroR.x + 48.0f, heroR.y + 52.0f, 26.0f, SDL_GetTicks(), 0.85f);
        gv_label(TXT_ILHA_TITULO, i18n("Carregando…"), heroR.x + 88.0f, heroR.y + 38.0f, heroW - 140.0f, 0);
      } else {
        int failed = st < 0;
        gfx_icone((GfxRect){heroR.x + 42.0f, heroR.y + 44.0f, 44.0f, 44.0f},
                  failed ? "aj_wifi-off" : "aj_calendar", 0.72f, 0.74f, 0.78f, 1.0f);
        gv_label(TXT_ILHA_TITULO,
                 i18n(failed ? "Não foi possível atualizar os eventos" : "Nenhum resultado"),
                 heroR.x + 102.0f, heroR.y + 46.0f, heroW - 150.0f, 0);
        gv_label(TXT_ILHA_CORPO,
                 i18n(failed ? "Não foi possível carregar. Use Atualizar para tentar novamente."
                             : "Ajuste a busca ou restaure todas as ligas e esportes."),
                 heroR.x + 102.0f, heroR.y + 104.0f, heroW - 150.0f, 1);
        gv_button(failed ? 2034 : 2062, i18n(failed ? "Atualizar" : "Limpar filtros"),
                  failed ? "aj_rotate-cw" : "aj_rotate-cw",
                  heroR.x + 102.0f, heroR.y + 170.0f, 240.0f, 0, 0);
      }
    }

    /* Agenda $glass-island (584x524) */
    plrui_cartao(agR, 28.0f, 1.0f);
    {
      float ax = agR.x + 26.0f, aw = agR.w - 52.0f;
      gv_label(TXT_ILHA_NOME, i18n("Agenda"), ax, agR.y + 22.0f, aw * 0.65f, 0);
      const char *rightTag = gs_hub_league_name[0] ? gs_hub_league_name : i18n("Hoje");
      TxtLinha hl = txt_linha_corta_bruta(TXT_ILHA_SUB, rightTag, 187, 182, 196, 255, aw * 0.45f);
      txt_desenhar(hl, agR.x + agR.w - 26.0f - (float)hl.w, agR.y + 24.0f);

      if (gs_agenda_n > 0) {
        GfxRecorteAnt ant = gfx_recorte_dentro(agR.x + 12.0f, agR.y + 62.0f, agR.w - 24.0f, agR.h - 76.0f);
        float fy = agR.y + 68.0f;
        for (int i = 0; i < gs_agenda_n && i < 4; i++) {
          const EspEvento *fx = &gs_games[gs_agenda_ids[i]];
          float exp = gs_fixture_expand[i];
          float rowH = 92.0f + 56.0f * exp;
          int id = 3000 + i;
          int foc = gv_btn_foc(id);
          GfxRect rr = {ax, fy, aw, rowH};
          if (foc) plrui_pilula_foco(gv_foco_folha(rr), 1.0f);
          else if (i == gs_hero_idx) gfx_cor(rr, 18.0f / rowH, 1, 1, 1, 0.10f);
          else gfx_cor(rr, 18.0f / rowH, 1, 1, 1, 0.04f);

          float cr, cg, cb;
          gv_tinta(foc, 0, &cr, &cg, &cb);
          char topMeta[96] = "", kick[24] = "";
          struct tm tm;
          if (localtime_r(&fx->inicio, &tm)) hora_tela(kick, sizeof kick, &tm);
          snprintf(topMeta, sizeof topMeta, "%s%s%s", fx->liga,
                   (fx->detalhe[0] || kick[0]) ? " · " : "",
                   fx->detalhe[0] ? fx->detalhe : kick);
          TxtLinha ml = txt_linha_corta_bruta(TXT_ILHA_SUB, topMeta,
                                              (int)(cr * 200), (int)(cg * 200), (int)(cb * 200), 255, aw - 36.0f);
          txt_desenhar(ml, rr.x + 18.0f, rr.y + 12.0f);

          char vsTxt[280];
          if (fx->nParticipantes == 2) {
            const char *s0 = (fx->estado == 0 || spoiler) ? "" : fx->participantes[0].pontos;
            const char *s1 = (fx->estado == 0 || spoiler) ? "" : fx->participantes[1].pontos;
            if (s0[0] && s1[0])
              snprintf(vsTxt, sizeof vsTxt, "%s %s × %s %s", fx->participantes[0].curto[0] ? fx->participantes[0].curto : fx->participantes[0].nome,
                       s0, s1, fx->participantes[1].curto[0] ? fx->participantes[1].curto : fx->participantes[1].nome);
            else
              snprintf(vsTxt, sizeof vsTxt, "%s × %s",
                       fx->participantes[0].curto[0] ? fx->participantes[0].curto : fx->participantes[0].nome,
                       fx->participantes[1].curto[0] ? fx->participantes[1].curto : fx->participantes[1].nome);
          } else snprintf(vsTxt, sizeof vsTxt, "%s", fx->nome);
          TxtLinha vl = txt_linha_corta_bruta(TXT_ILHA_NOME, vsTxt, (int)(cr * 255), (int)(cg * 255), (int)(cb * 255), 255, aw - 36.0f);
          txt_desenhar(vl, rr.x + 18.0f, rr.y + 40.0f);

          if (exp > 0.08f) {
            char exLine[180];
            snprintf(exLine, sizeof exLine, "%s ›",
                     fx->nEmissoras ? fx->emissoras[0] : (fx->local[0] ? fx->local : i18n("Detalhes da partida")));
            TxtLinha el = txt_linha_corta_bruta(TXT_ILHA_SUB, exLine,
                                                (int)(ar * 255), (int)(ag * 255), (int)(ab * 255), 255, aw - 36.0f);
            txt_desenhar_alpha(el, rr.x + 18.0f, rr.y + 92.0f, exp);
          }
          ponteiro_alvo(rr.x, rr.y, rr.w, rr.h, point_focus, point_activate, id, 0);
          gv_registra(id, rr.x, rr.y, rr.w, rr.h);
          fy += rowH + 10.0f;
        }
        gfx_recorte_voltar(ant);
      } else {
        gv_label(TXT_ILHA_CORPO, i18n("Nenhum resultado"), ax, agR.y + 96.0f, aw, 1);
        if (gs_empty_state("esportes-ligas") == 0) {
          gv_button(2063, i18n("Limpar filtros"), "aj_rotate-cw", ax, agR.y + 150.0f, 220.0f, 0, 1);
        }
      }
    }
  }

  /* 3. yMREu 4-card Explore Sports shelf (441x201, r24) */
  {
    int slots[4];
    int ns = gs_hub_sport_slots(slots);
    static const float tones[4][3] = {
      {0.129f, 0.239f, 0.227f},
      {0.318f, 0.200f, 0.271f},
      {0.157f, 0.224f, 0.318f},
      {0.271f, 0.267f, 0.153f}
    };
    gv_label(TXT_ILHA_NOME, i18n("Explorar modalidades"), GV_MX, 752.0f, 600.0f, 0);
    float cw = (GV_MW - 60.0f * sx) / 4.0f;
    float ch = 201.0f;
    float cy = 788.0f;
    for (int i = 0; i < ns && i < 4; i++) {
      int m = slots[i];
      int id = 2070 + i;
      int foc = gv_btn_foc(id);
      const EspModalidade *mod = esportes_modalidade(m);
      GfxRect r = {GV_MX + (float)i * (cw + 20.0f * sx), cy, cw, ch};
      float rad = 24.0f / ch;
      const float *t = tones[m % 4];
      gfx_cor(r, rad, t[0], t[1], t[2], 1.0f);
      if (foc) plrui_linha_foco(r, 24.0f, 1.0f);
      else gfx_vidro_aro(r, rad, 1.2f, 1, 1, 1, 0.16f);

      {
        GfxRecorteAnt ca = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
        char icon[64];
        snprintf(icon, sizeof icon, "esp_%s", mod->id);
        gfx_icone((GfxRect){r.x + cw - 154.0f * sx, r.y - 10.0f, 168.0f * sx, 168.0f}, icon, 1, 1, 1, 0.34f);
        gfx_recorte_voltar(ca);
      }

      int cnt = 0, liveC = 0;
      for (int g = 0; g < gs_n; g++) {
        if (!strcmp(gs_games[g].modalidade, mod->id)) {
          cnt++;
          if (gs_games[g].estado == 1) liveC++;
        }
      }
      char sub[64];
      if (liveC > 0) snprintf(sub, sizeof sub, "%d %s", liveC, i18n("ao vivo"));
      else if (cnt > 0) snprintf(sub, sizeof sub, "%d %s", cnt, i18n("eventos"));
      else snprintf(sub, sizeof sub, "%s", i18n("Ligas"));

      gv_label(TXT_ILHA_NOME, i18n(mod->nome), r.x + 26.0f, r.y + ch - 82.0f, cw - 52.0f, 0);
      gv_label(TXT_ILHA_SUB, sub, r.x + 26.0f, r.y + ch - 44.0f, cw - 52.0f, 1);
      ponteiro_alvo(r.x, r.y, r.w, r.h, point_focus, point_activate, id, 0);
      gv_registra(id, r.x, r.y, r.w, r.h);
    }
  }

  /* 4. u5p8tO Key hints bar */
  {
    float fy = 1004.0f;
    gfx_cor((GfxRect){GV_MX, fy, GV_MW, 1.0f}, 0.0f, 1, 1, 1, 0.12f);
    float hx = GV_MX;
    const char *keys[3] = {"↑ ↓ ← →", "OK", "Esc"};
    const char *lbls[3] = {"Navegar", "Selecionar", "Voltar"};
    for (int i = 0; i < 3; i++) {
      TxtLinha kl = txt_linha_bruta(TXT_G16B, keys[i], 245, 243, 246, 255);
      txt_desenhar(kl, hx, fy + 16.0f);
      hx += (float)kl.w + 10.0f;
      TxtLinha ll = txt_linha_bruta(TXT_ILHA_SUB, i18n(lbls[i]), 187, 182, 196, 255);
      txt_desenhar(ll, hx, fy + 16.0f);
      hx += (float)ll.w + 28.0f;
    }
    char status[200];
    if (gs_hub_league_name[0]) snprintf(status, sizeof status, "%s · %s", gs_hub_league_name, spoiler ? i18n("Sem spoilers") : i18n("Horário local"));
    else if (spoiler) snprintf(status, sizeof status, "%s · %s", i18n("Sem spoilers"), i18n("Horário local"));
    else snprintf(status, sizeof status, "%s", i18n("Horário local"));
    TxtLinha sl = txt_linha_corta_bruta(TXT_ILHA_SUB, status, 187, 182, 196, 255, 500.0f);
    txt_desenhar(sl, GV_MX + GV_MW - (float)sl.w, fy + 16.0f);
  }
}

static int gs_hub_activate(void) {
  if (strcmp(screen, "esportes-ligas")) return 0;
  if (focus == 2010) {
    gs_picker_open = 1;
    gs_picker_opener_focus = focus;
    gs_picker_col = 0;
    gs_picker_sport = gs_sport >= 0 ? gs_sport : 0;
    gs_picker_league = 0;
    focus = 3200;
    return 1;
  }
  if (focus == 2060) {
    gs_hub_agenda_sync();
    if (gs_agenda_n > 0) gs_event_open(&gs_games[gs_agenda_ids[gs_hero_idx]]);
    return 1;
  }
  if (focus == 2061) {
    gs_hub_agenda_sync();
    if (gs_agenda_n > 0) {
      gs_selected = gs_games[gs_agenda_ids[gs_hero_idx]];
      gs_watch_n = gs_watch_cursor = 0;
      gs_open("esportes-onde-assistir");
      gs_watch_sheet_mode = 1;
    }
    return 1;
  }
  if (focus == 2062 || focus == 2063) {
    query[0] = 0;
    gs_sport = -1;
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
      gs_picker_open = 1;
      gs_picker_opener_focus = focus;
      gs_picker_col = 1;
      gs_picker_sport = slots[at];
      gs_picker_league = 0;
      esportes_catalogo_iniciar(slots[at], 0);
      focus = 3240;
    }
    return 1;
  }
  if (focus >= 3000 && focus < 3004) {
    int at = focus - 3000;
    gs_hub_agenda_sync();
    if (at < gs_agenda_n) gs_event_open_mode(&gs_games[gs_agenda_ids[at]], 1, 0);
    return 1;
  }
  return 0;
}
