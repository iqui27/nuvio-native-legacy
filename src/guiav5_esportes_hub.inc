/* Fluxo 05 · E-01 Sports Hub (dOd93):
 * - Subheader (Esportes + Ao vivo e a seguir + Buscar 2021, Ligas e esportes 2010,
 *   Meus times 2001, Filtros 2002, Agenda completa 2003)
 * - Hero (48, 208, 1196, 496) with Assistir ao vivo (2060, default focus) & Detalhes (2061)
 * - Agenda right column (3000..3003) opening Match Center directly expanded (T0b)
 * - Modalities shelf starting at y=728 (2070..2073) opening E-02 on that sport (T6)
 * - 100% NV_* tokens, spoiler-free masking, and long-OK Where to Watch (C-08) */

static float gs_hero_t = 1.0f;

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

/* Primeira linha da agenda: o destaque (indice 0) ja esta no palco e nao se
 * repete na coluna. Com um evento so, a coluna mostra ele mesmo. */
static int gs_hub_agenda_ini(void) { return gs_agenda_n > 1 ? 1 : 0; }

/* «Por modalidade»: a ordem da prancha primeiro, depois as demais ligadas. */
static int gs_hub_sport_slots(int slots[4]) {
  static const char *const ORDEM[] = {"soccer", "basketball", "racing", "tennis"};
  int n = 0;
  for (int passo = 0; passo < 3 && n < 4; passo++) {
    int total = passo == 0 ? 4 : esportes_modalidades_n();
    for (int i = 0; i < total && n < 4; i++) {
      int m = passo == 0 ? gs_sport_id(ORDEM[i]) : i, dup = 0;
      if (m < 0 || (passo < 2 && !esportes_habilitado(m))) continue;
      for (int j = 0; j < n; j++) if (slots[j] == m) dup = 1;
      if (!dup) slots[n++] = m;
    }
  }
  return n;
}
/* «Premier League · LALIGA · FA Cup»: as tres primeiras ligas visiveis. O texto
 * so se refaz quando o catalogo muda. */
static const char *gs_hub_sport_ligas(int m) {
  static char txt[16][200];
  static unsigned rev[16];
  static char ok[16];
  int slot = m;
  if (m < 0 || m > 15) return "";
  if (ok[m] && rev[m] == esportes_revisao() && txt[m][0]) return txt[m];
  ok[m] = 1;
  rev[m] = esportes_revisao();
  txt[slot][0] = 0;
  size_t u = 0;
  for (int k = 0, n = 0; k < esportes_catalogo_n() && n < 3; k++) {
    const EspLiga *l = esportes_catalogo_liga(k);
    if (!l || esportes_catalogo_modalidade(k) != m || !esportes_liga_habilitada(m, l->id)) continue;
    int w = snprintf(txt[slot] + u, sizeof txt[slot] - u, "%s%s", n ? " · " : "", l->nome);
    if (w < 0 || (size_t)w >= sizeof txt[slot] - u) break;
    u += (size_t)w;
    n++;
  }
  return txt[slot];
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

/* Na troca o cartao antigo segura a arte inteira por baixo e so o texto dele
 * sai: a imagem nao escurece no meio do caminho. gs_hub_hero_dy e o quanto o
 * texto novo ainda sobe. */
static float gs_hub_hero_txt = 1.0f, gs_hub_hero_dy;
#define GS_HERO_MS 400.0f   /* a troca inteira: arte em 160 ms, texto velho em 80, novo na mola do texto */
static void gs_hub_draw_hero_card(const EspEvento *e, GfxRect heroR, float alpha, int spoiler, int interactive) {
  if (!e || alpha <= 0.01f) return;
  float og = gfx_opacidade_grupo;
  gfx_opacidade_grupo = og * alpha;
  int sport = gs_sport_id(e->modalidade);
  if (sport < 0) sport = 0;
  float radPx = (float)NV_R_CONTAINER;

  gs_preview_desenhar(heroR, e, sport, 1.0f, radPx, 0, 0, 0);
  {
    /* Veu de leitura do placar: esquerda fechada, arte limpa a direita. */
    static const float pos[4] = {0.0f, 0.32f, 0.62f, 1.0f};
    const unsigned base = NV_C_HOME21_C_080B12;
    const unsigned cor[4] = {GD_COM_ALFA(base, 250), GD_COM_ALFA(base, 237), GD_COM_ALFA(base, 102), GD_COM_ALFA(base, 0)};
    gfx_degrade(heroR, radPx, 1, 4, pos, cor);
  }
  gs_disco((GfxRect){heroR.x + heroR.w - 76.0f, heroR.y + 24.0f, 48.0f, 48.0f}, "aj_volume-x", 22.0f);
  gfx_opacidade_grupo = og * alpha * gs_hub_hero_txt;
  GfxTransforma pose = gfx_transforma_ler();
  if (gs_hub_hero_dy != 0.0f) gfx_transformar_sobre(0.0f, 0.0f, 1.0f, 0.0f, gs_hub_hero_dy);

  float cx = heroR.x + 32.0f, dir = cx + 520.0f;
  float cy = heroR.y + 97.0f;
  const char *stBadge = e->estado == 1 ? i18n("Ao vivo")
                      : e->estado == 2 ? i18n("Encerrado")
                      : i18n("Em breve");
  float bw = gd_larg(GD_MIN, stBadge) + 40.0f;
  gs_cor((GfxRect){cx, cy, bw, 31.0f}, 15.5f, e->estado == 1 ? NV_C_STATUS_RED_TINT : NV_C_GLASS_CHIP, 1.0f);
  gs_cor((GfxRect){cx + 12.0f, cy + 11.5f, 8.0f, 8.0f}, 4.0f, e->estado == 1 ? NV_C_STATUS_RED : NV_C_GLASS_FG_66, 1.0f);
  gd_tx(GD_MIN, stBadge, NV_C_GLASS_FG, cx + 28.0f, cy + 7.0f, 300.0f);

  /* Relogio do jogo (oculto com «Ocultar placares») ou dia e hora do inicio. */
  if (e->estado != 0 && e->detalhe[0] && (!spoiler || e->estado == 1))
    gd_tx(GD_BODYL, gs_detalhe(e), NV_C_GLASS_FG, cx + bw + 12.0f, cy + 2.0f, 400.0f);
  else if (e->estado == 0) {
    char q[96];
    snprintf(q, sizeof q, "%s · %s", gs_dia(e->inicio), gs_hora(e->inicio));
    gd_tx(GD_BODYL, q, NV_C_GLASS_FG, cx + bw + 12.0f, cy + 2.0f, 400.0f);
  }
  gd_tx(GD_BODYL, e->liga, NV_C_GLASS_FG_88, cx, heroR.y + 146.0f, 520.0f);

  float ty = heroR.y + 191.0f;
  if (e->nParticipantes == 2) {
    for (int p = 0; p < 2; p++) {
      float y = ty + (float)p * 74.0f;
      gs_team(&e->participantes[p], sport, cx, y + 8.0f, 44.0f);
      const char *pts = (e->estado == 0) ? ""
                      : (spoiler ? "–"
                      : (e->participantes[p].pontos[0] ? e->participantes[p].pontos : "0"));
      float pw = pts[0] ? gs_tx_dir(TXT_VOD_40B, pts, NV_C_GLASS_FG, dir, y + 6.0f, 160.0f) + 16.0f : 0.0f;
      gd_tx(TXT_VOD_40B, e->participantes[p].nome, NV_C_GLASS_FG, cx + 60.0f, y + 6.0f, 460.0f - pw);
    }
  } else {
    gd_tx(TXT_VOD_40B, e->nome, NV_C_GLASS_FG, cx, ty + 20.0f, 620.0f);
  }
  gfx_transforma_por(pose);

  if (interactive) {   /* os mesmos botoes nos dois cartoes: nao piscam */
    gfx_opacidade_grupo = og;
    float by = heroR.y + 343.0f;
    const char *tPlay = i18n("Assistir"), *tDet = i18n("Detalhes");
    float bwPlay = gs_pilula_w(tPlay, "aj_play", 24.0f, 14.0f, 1);
    float bwDet = gs_pilula_w(tDet, "aj_arrow-up-right", 22.0f, 10.0f, 0);
    gs_pilula_fx(2060, tPlay, "aj_play", 0, cx, by, bwPlay, 24.0f, 14.0f, NV_C_GLASS_HIGHLIGHT, !gv_reg ? 2 : 0, 0);
    ponteiro_alvo_segurar(gs_hub_hold);
    gs_pilula_fx(2061, tDet, "aj_arrow-up-right", 1, cx + bwPlay + 12.0f, by, bwDet, 22.0f, 10.0f, NV_C_GLASS_HIGHLIGHT, 0, 0);
    ponteiro_alvo_segurar(gs_hub_hold);
  }
  gfx_opacidade_grupo = og;
}

/* Linha da agenda (600x128): horario a esquerda, liga, confronto e canal. Sem
 * placa em repouso; o foco e a folha clara do Guia. */
static void gs_agenda_linha(const EspEvento *fx, int id, float x, float y, float w, int spoiler, void (*segurar)(int, int)) {
  float f = gs_ff(id), v = gv_ff_tinta(f);
  GfxRect rr = {x - 16.0f, y + 4.0f, w + 16.0f, 120.0f};
  GfxTransforma pose = gs_afunda(id, rr);
  gd_papel_foco(gv_ff_ceder(rr, f), (float)NV_R_TILE, f);
  x += gv_edge_x * f; y += gv_edge_y * f;
  unsigned forte = gd_mistura(NV_C_GLASS_FG, GD_PAPEL_TINTA, v);
  unsigned fraco = gd_mistura(NV_C_GLASS_MUT, GD_COM_ALFA(GD_PAPEL_TINTA, 178), v);
  unsigned canal = gd_mistura(NV_C_GLASS_FG_88, GD_COM_ALFA(GD_PAPEL_TINTA, 215), v);

  if (fx->estado == 1) gd_tx(GD_BODYL_SEL, i18n("Ao vivo"), forte, x, y + 39.0f, 100.0f);
  else gd_tx(GD_TITLE, gs_hora(fx->inicio)[0] ? gs_hora(fx->inicio) : "–", forte, x, y + 35.0f, 100.0f);
  gd_tx(GD_MIN, fx->estado == 2 ? i18n("Encerrado") : gs_dia(fx->inicio), fraco, x, y + 77.0f, 100.0f);

  float tx = x + 108.0f, tw = w - 108.0f - 16.0f;
  char liga[160];
  const EspModalidade *mod = esportes_modalidade(gs_sport_id(fx->modalidade));
  snprintf(liga, sizeof liga, "%s%s%s", fx->liga, mod && fx->liga[0] ? " · " : "", mod ? i18n(mod->nome) : "");
  gd_tx(GD_CAP, liga, fraco, tx, y + 24.0f, tw);

  char vs[280];
  if (fx->nParticipantes == 2) {
    const char *s0 = (fx->estado == 0 || spoiler) ? "" : fx->participantes[0].pontos;
    const char *s1 = (fx->estado == 0 || spoiler) ? "" : fx->participantes[1].pontos;
    const char *n0 = fx->participantes[0].nome, *n1 = fx->participantes[1].nome;
    if (s0[0] && s1[0]) snprintf(vs, sizeof vs, "%s %s × %s %s", n0, s0, s1, n1);
    else snprintf(vs, sizeof vs, "%s × %s", n0, n1);
  } else snprintf(vs, sizeof vs, "%s", fx->nome);
  gd_tx(GD_BODYL, vs, forte, tx, y + 51.0f, tw);

  char cid[128], cnome[160];
  gd_tx(GD_CAP, gs_canal_pref(fx, cid, sizeof cid, cnome, sizeof cnome)
                  ? cnome : (fx->nEmissoras ? fx->emissoras[0] : i18n("Ver transmissão")), canal, tx, y + 85.0f, tw);
  gfx_transforma_por(pose);

  ponteiro_alvo(rr.x, rr.y, rr.w, rr.h, point_focus, point_activate, id, 0);
  ponteiro_alvo_segurar(segurar);
  gv_registra(id, rr.x, rr.y, rr.w, rr.h);
}

/* Cartao de modalidade (438x218) do Hub, tambem na escolha de esportes. */
static void gs_modalidade_cartao(int id, int m, GfxRect r, const char *apoio) {
  const EspModalidade *mod = esportes_modalidade(m);
  float cw = r.w, radPx = 18.0f, luz = gv_ff(id);
  GfxTransforma pose = gs_foto_ini(id, gv_btn_foc(id), r, 12.0f);
  gs_cor(r, radPx, NV_C_SOLID_INFO, 1.0f);
  esportesui_fundo_limpo(r, m, radPx);
  {
    static const float pos[3] = {0.0f, 0.42f, 1.0f};
    const unsigned cor[3] = {GD_COM_ALFA(NV_C_EO_BG, 0), GD_COM_ALFA(NV_C_EO_BG, 38), GD_COM_ALFA(NV_C_EO_BG, 230)};
    gfx_degrade(r, radPx, 0, 3, pos, cor);
  }
  gs_foco_foto(r, radPx, luz);

  char icon[64];
  snprintf(icon, sizeof icon, "esp_%s", mod->id);
  gd_icone(icon, r.x + 24.0f, r.y + 136.0f, 24.0f, NV_C_TEXT_PRIMARY);
  gd_tx(GD_TITLE, i18n(mod->nome), NV_C_TEXT_PRIMARY, r.x + 58.0f, r.y + 131.0f, cw - 82.0f);
  gd_tx(GD_CAP, apoio, NV_C_TEXT_SECONDARY, r.x + 24.0f, r.y + 174.0f, cw - 48.0f);
  gfx_transforma_por(pose);
  ponteiro_alvo(r.x, r.y, r.w, r.h, point_focus, point_activate, id, 0);
  gv_registra(id, r.x, r.y, r.w, r.h);
}

static void gs_hub_draw_inner(int draw_hero) {
  int spoiler = gs_sem_spoiler();

  /* Hero crossfade: art in 160 ms and text by the recipe; one 120 ms fade when reduced.
   * Reduced motion removes the agenda spring, but keeps the card replacement
   * observable and interruptible from its displayed pose. */
  if (gv_dt > 0.0f) {
    if (gs_hero_t < 1.0f) {
      float dur = gv_reduzir_movimento() ? (float)F05_DUR_REDUZIDO_MS / 1000.0f :
                                          GS_HERO_MS / 1000.0f;
      gs_hero_t = fminf(1.0f, gs_hero_t + gv_dt / dur);
      if (gs_hero_t >= 1.0f) gs_hero_prev = -1;
    }
  }

  /* Sync Hero preview smoothly when Agenda row (3000..3003) is focused */
  if (focus >= 3000 && focus < 3000 + gs_agenda_n) {
    gs_hub_hero_select(focus - 3000);
  } else if ((focus >= 2001 && focus < 2022) || (focus >= 2070 && focus < 2074)) {
    /* Fora do palco e da agenda, o destaque volta a ser o primeiro evento. */
    gs_hub_hero_select(0);
  }

  /* 1. Titulo e atalhos (y 116..188). */
  {
    const char *tit = i18n("Esportes");
    gd_tx(TXT_VOD_40B, tit, NV_C_GLASS_FG, GV_MX, 128.0f, 500.0f);
    struct { int id, lit; const char *t, *ico; } p[5] = {
      {2021, query[0] != 0, query[0] ? query : i18n("Buscar"), "aj_search"},
      {2010, gs_hub_league[0] != 0 || gs_sport >= 0, i18n("Ligas e esportes"), "aj_rows-3"},
      {2001, gs_so_meus_times, i18n("Meus times"), "aj_star"},
      {2002, spoiler || gs_so_meus_times, i18n("Filtros"), "aj_sliders-horizontal"},
      {2003, 0, i18n("Agenda completa"), "aj_calendar-days"}};
    float w[5], x = GV_MX + GV_MW;
    for (int i = 0; i < 5; i++) { w[i] = gs_pilula_w(p[i].t, p[i].ico, 20.0f, 10.0f, 0); if (!i) w[i] = fminf(w[i], 260.0f); x -= w[i]; }
    x -= 24.0f * 4.0f;
    float tw = gd_larg(TXT_VOD_40B, tit);
    gd_tx(GD_BODYL, i18n("Ao vivo e a seguir"), NV_C_GLASS_MUT, GV_MX + tw + 24.0f, 139.0f, x - (GV_MX + tw + 48.0f));
    for (int i = 0; i < 5; i++) { gs_pilula(p[i].id, p[i].t, p[i].ico, x, 124.0f, w[i], NV_C_GLASS_CHIP, p[i].lit); x += w[i] + 24.0f; }
  }

  /* 2. Hero (48, 208, 1196, 496) + Agenda column (1268, 208, 604, 496) */
  gs_hub_agenda_sync();
  if (draw_hero && gv_reg && focus < 0 && gs_agenda_n > 0) focus = 2060;
  {
    float heroW = GV_MW * 1196.0f / 1824.0f, midGap = 28.0f;
    GfxRect heroR = {GV_MX, 208.0f, heroW, 496.0f};
    GfxRect agR = {GV_MX + heroW + midGap, 208.0f, GV_MW - heroW - midGap, 496.0f};
    int est = gs_agenda_n > 0 ? 1 : gs_empty_state("esportes-ligas");

    if (draw_hero) {
      if (gs_agenda_n > 0) {
        if (gs_hero_prev >= 0 && gs_hero_prev < gs_agenda_n && gs_hero_t < 1.0f) {
          float ms = gs_hero_t * GS_HERO_MS, arte = fminf(1.0f, ms / (float)F05_DUR_VEU_MS);
          float entra = anim_curva_mola(ms * 0.001f, (float)NV_MOTION_TEXT_W);
          if (gv_reduzir_movimento()) arte = entra = gs_hero_t;
          gs_hub_hero_txt = gv_reduzir_movimento() ? 1.0f - gs_hero_t : fmaxf(0.0f, 1.0f - ms / 80.0f);
          gs_hub_draw_hero_card(&gs_games[gs_agenda_ids[gs_hero_prev]], heroR, 1.0f, spoiler, 0);
          gs_hub_hero_txt = arte > 0.0f ? fminf(1.0f, entra / arte) : 0.0f;   /* o cartao ja leva a opacidade da arte */
          gs_hub_hero_dy = plrTrocaDy(entra);
          gs_hub_draw_hero_card(&gs_games[gs_agenda_ids[gs_hero_idx]], heroR, arte, spoiler, 1);
          gs_hub_hero_txt = 1.0f;
          gs_hub_hero_dy = 0.0f;
        } else {
          gs_hub_draw_hero_card(&gs_games[gs_agenda_ids[gs_hero_idx]], heroR, 1.0f, spoiler, 1);
        }
      } else {
        float cx = heroR.x + 32.0f, y = heroR.y + 146.0f;
        gs_cor(heroR, (float)NV_R_CONTAINER, NV_C_GLASS_INFO, 1.0f);
        if (est > 0) {
          plrui_anel_solto(cx + 22.0f, y + 24.0f, 22.0f, SDL_GetTicks(), 0.85f);
          gd_tx(TXT_VOD_40B, i18n("Carregando…"), NV_C_GLASS_FG, cx + 68.0f, y, heroW - 140.0f);
        } else {
          int falhou = est < 0;
          const char *bt = i18n(falhou ? "Atualizar" : "Limpar filtros");
          gd_icone(falhou ? "aj_wifi-off" : "aj_calendar", cx, y + 2.0f, 44.0f, NV_C_GLASS_FG_66);
          gd_tx(TXT_VOD_40B, i18n(falhou ? "Não foi possível atualizar os eventos" : "Nenhum resultado"),
                NV_C_GLASS_FG, cx + 60.0f, y, heroW - 124.0f);
          gd_tx(GD_BODYL, i18n(falhou ? "Não foi possível carregar. Use Atualizar para tentar novamente."
                                      : "Ajuste a busca ou restaure todas as ligas e esportes."),
                NV_C_GLASS_FG_88, cx + 60.0f, y + 60.0f, heroW - 124.0f);
          gs_pilula(falhou ? 2034 : 2062, bt, "aj_rotate-cw", cx + 60.0f, y + 112.0f,
                    gs_pilula_w(bt, "aj_rotate-cw", 20.0f, 10.0f, 1), NV_C_GLASS_CHIP, 0);
        }
      }
    }

    gd_tx(GD_TITLE, i18n("Hoje"), NV_C_GLASS_FG, agR.x, 211.0f, agR.w * 0.55f);
    gs_tx_dir(GD_CAP, gs_hub_league_name[0] ? gs_hub_league_name : gs_data(time(NULL)), NV_C_GLASS_MUT,
              agR.x + agR.w, 219.0f, agR.w * 0.45f);
    if (gs_agenda_n > 0) {
      for (int i = gs_hub_agenda_ini(), l = 0; i < gs_agenda_n; i++, l++)
        gs_agenda_linha(&gs_games[gs_agenda_ids[i]], 3000 + i, agR.x, 264.0f + 128.0f * (float)l, agR.w, spoiler, gs_hub_hold);
    } else if (est <= 0) {
      gd_tx(GD_BODYL, i18n("Nenhum resultado"), NV_C_GLASS_MUT, agR.x, 288.0f, agR.w);
    }
  }

  /* 3. «Por modalidade»: 4 cartoes 438x218 a cada 462. */
  {
    int slots[4], ns = gs_hub_sport_slots(slots);
    gd_tx(GD_TITLE, i18n("Por modalidade"), NV_C_GLASS_FG, GV_MX, 728.0f, 600.0f);
    float cw = (GV_MW - 72.0f) / 4.0f, ch = 218.0f, cy = 778.0f;
    for (int i = 0; i < ns; i++) {
      int m = slots[i], id = 2070 + i;
      gs_modalidade_cartao(id, m, (GfxRect){GV_MX + (float)i * (cw + 24.0f), cy, cw, ch}, gs_hub_sport_ligas(m));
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
