/* Fluxo 05 · Agenda de Esportes (E-09, E-10, E-12 a E-20, 22/12): abas, a lista em
 * uma coluna e, a direita, a previa do item em foco. Incluido por
 * guiav5_esportes.inc depois do cabecalho das listas. */
#define GA_W 1064.0f
#define GA_X2 1152.0f
static const char *const ga_paginas[5] = {"esportes-hoje", "esportes-proximos", "esportes-resultados", "esportes-noticias", "esportes-canais"};
static int ga_aba(void) { for (int i = 0; i < 5; i++) if (!strcmp(screen, ga_paginas[i])) return i; return -1; }
/* Trocar de aba nao empilha: Voltar sai da Agenda, e nao aba por aba. */
static void ga_ir(int i) {
  if (i < 0 || i > 4 || i == ga_aba()) return;
  gs_open(ga_paginas[i]);
  if (gs_depth > 0) gs_depth--;
  if (i == 3) esportes_noticias_pedir(0);
  focus = GA_ABA + i;
}
static float ga_alt(int base) { return base == 2600 ? 126.0f : 92.0f; }
/* Titulo do grupo que comeca no item i ("" = segue no mesmo). */
static const char *ga_grupo(int base, int i) {
  static char b[96];
  int a = ga_aba();
  if (base != 2200) return "";
  const EspEvento *e = &gs_games[i], *p = i ? &gs_games[i - 1] : NULL;
  if (a == 0 || a < 0) {
    if (p && p->estado == e->estado) return "";
    return i18n(e->estado == 1 ? "Ao vivo" : e->estado == 0 ? (a ? "A seguir" : "Ainda hoje") : "Encerrados");
  }
  if (p) {   /* mesmo dia no relogio da pessoa, nao a cada 24 h */
    struct tm x, y; time_t tx = p->inicio, ty = e->inicio;
    localtime_r(&tx, &x); localtime_r(&ty, &y);
    if (x.tm_yday == y.tm_yday && x.tm_year == y.tm_year) return "";
  }
  snprintf(b, sizeof b, "%s", gs_dias_ate(e->inicio) == -1 ? i18n("Ontem") : gs_dia(e->inicio));
  return b;
}
static float ga_topo(int base, int i) {   /* distancia do comeco da lista ao topo do item, com os titulos antes dele */
  float y = 0.0f;
  for (int k = 0; k < i; k++) y += ga_alt(base) + (ga_grupo(base, k)[0] ? 30.0f : 0.0f);
  return y;
}
static float ga_rola(int base, int n) {
  float r = gs_lista_rola();
  int i = (int)floorf(fmaxf(0.0f, r));
  if (i >= n) return ga_topo(base, n);
  return ga_topo(base, i) + (r - (float)i) * (ga_alt(base) + (ga_grupo(base, i)[0] ? 30.0f : 0.0f));
}
static void ga_cabecalho(void) {
  int a = ga_aba(), fav = !strcmp(screen, "esportes-favoritos"), times = !strcmp(screen, "esportes-times");
  char sub[160] = "";
  const char *t = i18n(a >= 0 ? "Agenda" : fav ? "Meus times" : times ? "Escolher times" : !strcmp(screen, "esportes-visibilidade") ? "Ligas visíveis" : "Ligas");
  if (a == 0) {
    static const char *const D[7] = {"Domingo", "Segunda", "Terça", "Quarta", "Quinta", "Sexta", "Sábado"};
    time_t now = time(NULL); struct tm tm; localtime_r(&now, &tm);
    snprintf(sub, sizeof sub, "%s · %02d/%02d", i18n(D[tm.tm_wday % 7]), tm.tm_mday, tm.tm_mon + 1);
  } else if (a == 1) snprintf(sub, sizeof sub, "%s", i18n("Próximos dias"));
  else if (a == 2) snprintf(sub, sizeof sub, "%s", i18n("Últimos dias"));
  else if (a == 3) snprintf(sub, sizeof sub, "%s", i18n("Dos esportes que você acompanha"));
  else if (a == 4) snprintf(sub, sizeof sub, "%s", i18n("Canais de esportes da sua lista"));
  else if (times) { const EspLiga *l = esportes_catalogo_liga(gs_league); snprintf(sub, sizeof sub, "%s", l ? l->nome : ""); }
  else if (!fav) snprintf(sub, sizeof sub, "%s", gs_sport >= 0 ? i18n(esportes_modalidade(gs_sport)->nome) : i18n("Todos"));
  if (gs_so_meus_times && a >= 0 && a < 3) snprintf(sub, sizeof sub, "%s", i18n("Só meus times"));
  float x = 48.0f + gd_tx(GD_PAPEL(40, 700), t, NV_C_TEXT_PRIMARY, 48.0f, 128.0f, 700.0f) + 24.0f;
  gd_tx(GD_PAPEL(22, 400), sub, NV_C_GLASS_FG_88, x, 139.0f, 600.0f);
  struct { int id, lit, tem; const char *t, *ico; } p[3] = {
    {2021, query[0] != 0, 1, query[0] ? query : i18n("Buscar"), "aj_search"},
    {2022, 0, fav, i18n("Escolher times"), "aj_plus"},
    {2002, gs_sem_spoiler() || gs_so_meus_times, 1, i18n("Filtros"), "aj_sliders-horizontal"}};
  float ant = gs_pilula_ico; gs_pilula_ico = 19.0f;
  x = GV_MX + GV_MW;
  for (int i = 2; i >= 0; i--) {
    if (!p[i].tem) continue;
    float w = fminf(ceilf(gd_larg(GD_BODYL, p[i].t)) + 59.0f, 300.0f);
    x -= w;
    gs_pilula_fx(p[i].id, p[i].t, p[i].ico, 0, x, 124.0f, w, 16.0f, 8.0f, ajustes_vidro() ? NV_C_GLASS_KEY : NV_C_SOLID_KEY, p[i].lit, 0);
    x -= 24.0f;
  }
  if (a >= 0) {
    static const char *const n[5] = {"Hoje", "Próximos", "Resultados", "Notícias", "Canais"};
    x = 48.0f;
    for (int i = 0; i < 5; i++) {
      float w = ceilf(gd_larg(GD_BODYL, i18n(n[i]))) + 48.0f;
      gs_pilula_fx(GA_ABA + i, i18n(n[i]), NULL, 0, x, 204.0f, w, 24.0f, 0.0f, 0, i == a, 0);
      x += w + 12.0f;
    }
  }
  gs_pilula_ico = ant;
}
/* Placa da linha: papel no foco, vidro claro no repouso. Devolve a cor forte. */
static unsigned ga_placa(int id, GfxRect *r, float *v) {
  float f = gs_ff(id);
  *v = gv_ff_tinta(f);
  *r = gv_ff_ceder(*r, f);
  gs_cor(*r, 18.0f, ajustes_vidro() ? 0xFFFFFF0Du : NV_C_SOLID_KEY, 1.0f - f);
  gd_papel_foco(*r, 18.0f, f);
  return gd_mistura(NV_C_GLASS_FG, NV_C_HOME21_C_0B0D10, *v);
}
static const char *ga_modal_icone(const char *m) {
  return !strcmp(m, "basketball") ? "aj_dribbble" : !strcmp(m, "racing") ? "aj_flag" : !strcmp(m, "tennis") ? "aj_circle-dot" : "aj_trophy";
}
static void ga_jogo(const EspEvento *e, int id, GfxRect r, int spoiler) {
  float v;
  unsigned c1 = ga_placa(id, &r, &v), c2 = gd_mistura(NV_C_GLASS_FG_66, NV_C_HOME21_C_393D47, v);
  char b[220], min[16], did[128], dn[160];
  int sport = gs_sport_id(e->modalidade);
  gs_mc_minuto(e->detalhe, min, sizeof min);
  if (e->estado == 1) {
    gs_cor((GfxRect){r.x + 24.0f, r.y + 37.0f, 10.0f, 10.0f}, 5.0f, NV_C_STATUS_RED, 1.0f);
    gd_tx(GD_PAPEL(min[0] && !spoiler ? 24 : 18, 700), min[0] && !spoiler ? min : i18n("Ao vivo"), c1, r.x + 42.0f, r.y + (min[0] && !spoiler ? 28.0f : 31.0f), 90.0f);
  } else gd_tx(GD_PAPEL(24, 700), e->estado == 2 ? i18n("Fim") : gs_hora(e->inicio), c1, r.x + 24.0f, r.y + 28.0f, 110.0f);
  if (e->nParticipantes == 2) {
    /* Escudo branco ou sigla sumiriam no papel do foco: o disco escuro os segura. */
    for (int p = 0; p < 2; p++) gs_cor((GfxRect){r.x + 135.0f + 58.0f * (float)p, r.y + 16.0f, 52.0f, 52.0f}, 26.0f, NV_C_HOME21_C_292E38, v);
    gs_team(&e->participantes[0], sport < 0 ? 0 : sport, r.x + 138.0f, r.y + 19.0f, 46.0f);
    gs_team(&e->participantes[1], sport < 0 ? 0 : sport, r.x + 196.0f, r.y + 19.0f, 46.0f);
    snprintf(b, sizeof b, "%s × %s", e->participantes[0].nome, e->participantes[1].nome);
  } else { gd_icone(ga_modal_icone(e->modalidade), r.x + 138.0f, r.y + 23.0f, 38.0f, c1); snprintf(b, sizeof b, "%s", e->nome); }
  float dir = r.x + r.w - 24.0f;
  if (e->estado != 0 && e->nParticipantes == 2) {
    char pl[64];
    if (spoiler) snprintf(pl, sizeof pl, "– × –");
    else snprintf(pl, sizeof pl, "%s – %s", e->participantes[0].pontos[0] ? e->participantes[0].pontos : "0", e->participantes[1].pontos[0] ? e->participantes[1].pontos : "0");
    dir -= gs_tx_dir(GD_PAPEL(29, 700), pl, c1, dir, r.y + 24.0f, 240.0f) + 24.0f;
  }
  if (gs_event_reminder_idx(e) >= 0 || esportes_segue_evento(e)) {
    gd_icone(gs_event_reminder_idx(e) >= 0 || esportes_segue_jogo(e) ? "aj_bell" : "aj_star", dir - 24.0f, r.y + 30.0f, 24.0f, c1); dir -= 48.0f;
  }
  gd_tx(GD_PAPEL(24, 600), b, c1, r.x + 264.0f, r.y + 15.0f, dir - r.x - 264.0f);
  const char *canal = gs_evento_canal(e, did, sizeof did, dn, sizeof dn);
  if (!canal[0] && e->nEmissoras) canal = e->emissoras[0];
  if (e->estado == 2) snprintf(b, sizeof b, "%s", e->liga);
  else snprintf(b, sizeof b, "%s · %s", e->liga, canal[0] ? canal : i18n("canal a confirmar"));
  gd_tx(GD_PAPEL(18, 500), b, c2, r.x + 264.0f, r.y + 48.0f, dir - r.x - 264.0f);
}
static void ga_logo_caixa(const char *logo, const char *nome, GfxRect r) {
  gs_cor(r, 12.0f, NV_C_HOME21_C_292E38, 1.0f);
  guia_logo_desenhar(logo, nome, r, r.w - 24.0f, r.h - 20.0f, 0.965f, 1.0f);
}
static void ga_canal(int nth, int id, GfxRect r) {
  const char *cid = NULL, *nome = NULL, *grupo = NULL;
  float v;
  char nb[160], t[64], h[16];
  EpgProg p;
  gs_live(nth, &cid, &nome, &grupo);
  if (!cid) return;
  time_t now = time(NULL);
  unsigned c1 = ga_placa(id, &r, &v), c2 = gd_mistura(NV_C_GLASS_FG_66, NV_C_HOME21_C_393D47, v);
  char logo[512] = "";
  guia_canal_logo_url(cid, logo, sizeof logo);
  ga_logo_caixa(logo, nome, (GfxRect){r.x + 16.0f, r.y + 14.0f, 96.0f, 56.0f});
  int tem = guia_programa_agora(cid, now, &p) && p.titulo;
  if (tem && p.fim > p.ini) {
    float x = r.x + r.w - 174.0f;
    hora_tela_t(h, sizeof h, p.fim);
    snprintf(t, sizeof t, i18n("até %s"), h);
    gs_tx_dir(GD_PAPEL(18, 600), t, c2, r.x + r.w - 24.0f, r.y + 24.0f, 150.0f);
    gs_cor((GfxRect){x, r.y + 56.0f, 150.0f, 4.0f}, 2.0f, c1, 0.18f);
    gs_cor((GfxRect){x, r.y + 56.0f, 150.0f * anim_clamp((float)(now - p.ini) / (float)(p.fim - p.ini), 0.0f, 1.0f), 4.0f}, 2.0f, c1, 1.0f);
  }
  gd_tx(GD_PAPEL(24, 600), guia_nome_tela(nome, nb, sizeof nb), c1, r.x + 134.0f, r.y + 15.0f, r.w - 340.0f);
  gd_tx(GD_PAPEL(18, 500), tem ? p.titulo : i18n("Sem programação"), c2, r.x + 134.0f, r.y + 48.0f, r.w - 340.0f);
}
static void ga_foto(const char *url, GfxRect r, float raio) {
  GLuint t = url[0] ? tex_obter_larg(url, r.w) : 0;
  float asp = url[0] ? tex_aspecto(url) : 0.0f;
  if (t && asp > 0.0f) gfx_arte_cover(r, t, asp, raio, 0, 1.0f);
  else { gs_cor(r, raio, NV_C_HOME21_C_292E38, 1.0f); float l = fminf(48.0f, r.h * 0.4f); gd_icone("aj_scroll-text", r.x + (r.w - l) * 0.5f, r.y + (r.h - l) * 0.5f, l, NV_C_GLASS_FG_45); }
}
static void ga_noticia(int i, int id, GfxRect r) {
  const EspNoticia *a = esportes_noticia(i);
  float v;
  if (!a) return;
  unsigned c1 = ga_placa(id, &r, &v);
  ga_foto(a->imagem, (GfxRect){r.x + 14.0f, r.y + 14.0f, 160.0f, 90.0f}, 12.0f);
  gd_tx(GD_PAPEL(24, 600), a->titulo, c1, r.x + 196.0f, r.y + 31.0f, r.w - 220.0f);
  gd_tx(GD_PAPEL(18, 500), a->origem[0] ? a->origem : "ESPN", gd_mistura(NV_C_GLASS_FG_66, NV_C_HOME21_C_393D47, v), r.x + 196.0f, r.y + 66.0f, r.w - 220.0f);
}
/* Time ou liga: marca, nome e interruptor (ou seta). */
static void ga_marca(int id, const char *logo, int m, const char *nome, const char *apoio, int chave, int on, GfxRect r) {
  float v;
  unsigned c1 = ga_placa(id, &r, &v);
  if (m >= 0) esportesui_logo(logo, m, (GfxRect){r.x + 22.0f, r.y + 16.0f, 52.0f, 52.0f});
  else if (logo[0]) gs_marca_papel(logo, (GfxRect){r.x + 22.0f, r.y + 16.0f, 52.0f, 52.0f}, 12.0f, 6.0f, NV_C_QR_PAPER);
  else gd_icone("aj_trophy", r.x + 30.0f, r.y + 24.0f, 36.0f, c1);
  gd_tx(GD_PAPEL(24, 600), nome, c1, r.x + 98.0f, r.y + (apoio ? 15.0f : 28.0f), r.w - 220.0f);
  if (apoio) gd_tx(GD_PAPEL(18, 500), apoio, gd_mistura(NV_C_GLASS_FG_66, NV_C_HOME21_C_393D47, v), r.x + 98.0f, r.y + 48.0f, r.w - 220.0f);
  if (chave) gf_interruptor(id, on, r.x + r.w - 84.0f, r.y + 25.0f, v);
  else gd_icone("aj_chevron-right", r.x + r.w - 48.0f, r.y + 32.0f, 20.0f, c1);
}

/* --- previa a direita --------------------------------------------------------- */
static void ga_aviso(const char *t, const char *icone, int vivo) {
  float w = gd_larg(GD_PAPEL(18, 600), t) + 32.0f + (icone ? 30.0f : vivo ? 19.0f : 0.0f), x = GA_X2 + 38.0f;
  gs_cor((GfxRect){GA_X2 + 22.0f, 314.0f, w, 40.0f}, 20.0f, 0x0B0C0ECCu, 1.0f);
  if (icone) { gd_icone(icone, x, 324.0f, 20.0f, NV_C_TEXT_PRIMARY); x += 30.0f; }
  else if (vivo) { gs_cor((GfxRect){x, 330.0f, 9.0f, 9.0f}, 4.5f, NV_C_STATUS_RED, 1.0f); x += 19.0f; }
  gd_tx(GD_PAPEL(18, 600), t, NV_C_TEXT_PRIMARY, x, 323.0f, 300.0f);
}
static void ga_textos(const char *t, const char *d, const char *dica) {
  float y = 725.0f + txt_bloco(GD_PAPEL(34, 700), t, 255, 255, 255, GA_X2, 725.0f, 720.0f, 41.0f, 1.0f, 2) + 8.0f;
  if (d && d[0]) y += txt_bloco(GD_PAPEL(22, 400), d, GFX_TOK_BYTES(NV_C_GLASS_FG_88), GA_X2, y, 720.0f, 31.0f, 0.88f, 3) + 10.0f;
  gd_tx(GD_PAPEL(18, 500), dica, NV_C_GLASS_FG_66, GA_X2, y, 720.0f);
}
static void ga_previa(int base, int i, int spoiler) {
  const GfxRect q = {GA_X2, 292.0f, 720.0f, 405.0f};
  char t[300], d[600] = "", did[128], dn[160], min[16], h[16];
  if (base == 2200) {
    const EspEvento *e = &gs_games[i];
    int sport = gs_sport_id(e->modalidade);
    gs_preview_veu = 0;
    gs_preview_desenhar(q, e, sport < 0 ? 0 : sport, 1.0f, 24.0f, 0, 0, 0);
    if (e->estado != 1 && e->nParticipantes == 2) {
      gs_cor(q, 24.0f, 0x080B1299u, 1.0f);
      for (int p = 0; p < 2; p++) {
        float cx = GA_X2 + (p ? 559.0f : 161.0f);
        gs_team(&e->participantes[p], sport < 0 ? 0 : sport, cx - 62.0f, 411.0f, 124.0f);
        const char *n = gj_curto(&e->participantes[p]);
        gd_tx(GD_PAPEL(22, 700), n, NV_C_TEXT_PRIMARY, cx - fminf(gd_larg(GD_PAPEL(22, 700), n), 260.0f) * 0.5f, 551.0f, 260.0f);
      }
      if (e->estado == 2 && !spoiler) snprintf(t, sizeof t, "%s–%s", e->participantes[0].pontos, e->participantes[1].pontos);
      else snprintf(t, sizeof t, "%s", e->estado == 0 ? gs_hora(e->inicio) : "×");
      gd_tx(GD_PAPEL(56, 700), t, NV_C_TEXT_PRIMARY, GA_X2 + 360.0f - gd_larg(GD_PAPEL(56, 700), t) * 0.5f, 440.0f, 260.0f);
    }
    gs_mc_minuto(e->detalhe, min, sizeof min);
    if (e->estado == 1) snprintf(t, sizeof t, "%s%s%s", i18n("Ao vivo"), min[0] && !spoiler ? " · " : "", spoiler ? "" : min);
    else snprintf(t, sizeof t, "%s", i18n(e->estado == 2 ? "Encerrado" : "Em breve"));
    ga_aviso(t, NULL, e->estado == 1);
    if (e->nParticipantes != 2) snprintf(t, sizeof t, "%s", e->nome);
    else if (e->estado == 0 || spoiler) snprintf(t, sizeof t, "%s × %s", e->participantes[0].nome, e->participantes[1].nome);
    else snprintf(t, sizeof t, "%s %s – %s %s", e->participantes[0].nome, e->participantes[0].pontos, e->participantes[1].pontos, e->participantes[1].nome);
    const char *c = gs_evento_canal(e, did, sizeof did, dn, sizeof dn);
    int nc = did[0] ? gs_canal_info(did, NULL, 0) : 0;
    if (e->estado == 1 && c[0] && nc > 0) snprintf(d, sizeof d, i18n("Ao vivo em %s, canal %d."), c, nc);
    else if (e->estado == 1 && c[0]) snprintf(d, sizeof d, i18n("Ao vivo em %s."), c);
    else if (e->estado == 1 && e->nEmissoras) snprintf(d, sizeof d, i18n("Passa em %s. Esse canal não está na sua lista."), e->emissoras[0]);
    else snprintf(d, sizeof d, "%s · %s%s%s", e->liga, e->estado == 2 ? gs_dia(e->inicio) : gs_data(e->inicio), c[0] && !e->estado ? " · " : "", e->estado ? "" : c);
    ga_textos(t, d, i18n(e->estado == 2 ? "OK abre os detalhes." : "OK abre os detalhes. Segure OK para ver onde assistir."));
  } else if (base == 2700) {
    const char *cid = NULL, *nome = NULL, *grupo = NULL;
    EpgProg p, n;
    gs_live(i, &cid, &nome, &grupo);
    if (!cid) return;
    char nb[160], logo[512] = "";
    guia_canal_logo_url(cid, logo, sizeof logo);
    int vivo = player_mini_no_guia_ativo() && guia_preview_no_ar() && player_id_canal() && gs_watch_id_match(player_id_canal(), cid);
    if (vivo) { player_mini_guia_preencher(1); player_mini_no_guia(q.x, q.y, q.w, q.h); gfx_furo_raio(q, 24.0f / q.h); ga_aviso(i18n("Ao vivo"), NULL, 1); }
    else { gs_cor(q, 24.0f, NV_C_HOME21_C_131417, 1.0f); guia_logo_desenhar(logo, nome, q, 260.0f, 150.0f, 0.965f, 1.0f); }
    const char *nm = guia_nome_tela(nome, nb, sizeof nb);
    time_t now = time(NULL);
    int tem = guia_programa_agora(cid, now, &p) && p.titulo, nc = gs_canal_info(cid, NULL, 0);
    if (nc > 0) snprintf(d, sizeof d, i18n("%s, canal %d."), nm, nc); else snprintf(d, sizeof d, "%s.", nm);
    if (guia_programa_proximo(cid, now, 0, &n) && n.titulo) {
      size_t k = strlen(d);
      hora_tela_t(h, sizeof h, n.ini);
      d[k++] = ' ';
      snprintf(d + k, sizeof d - k, i18n("A seguir às %s: %s."), h, n.titulo);
    }
    ga_textos(tem ? p.titulo : nm, d, i18n("OK assiste ao canal."));
  } else if (base == 2600) {
    const EspNoticia *a = esportes_noticia(i);
    if (!a) return;
    ga_foto(a->imagem, q, 24.0f);
    ga_aviso(a->origem[0] ? a->origem : "ESPN", NULL, 0);
    ga_textos(a->titulo, a->resumo, i18n("OK abre a notícia."));
  } else {
    gs_cor(q, 24.0f, NV_C_HOME21_C_131417, 1.0f);
    if (base == 2800) {
      const EspParticipante *p = esportes_time(gs_team_ids[i]);
      int n = esportes_favoritos_times();
      esportesui_logo(p->logo, gs_sport, (GfxRect){GA_X2 + 260.0f, 394.0f, 200.0f, 200.0f});
      if (n == 1) snprintf(d, sizeof d, "%s", i18n("Você segue 1 time. Os jogos dele aparecem primeiro."));
      else if (n) snprintf(d, sizeof d, i18n("Você segue %d times. Os jogos deles aparecem primeiro."), n);
      else snprintf(d, sizeof d, "%s", i18n("Os jogos dos times que você segue aparecem primeiro."));
      ga_textos(p->nome, d, i18n("OK segue ou deixa de seguir."));
    } else {
      int k = gs_indices[i], m = esportes_catalogo_modalidade(k), cfg = !strcmp(screen, "esportes-visibilidade");
      const EspLiga *l = esportes_catalogo_liga(k);
      if (l->logo[0]) gs_marca_papel(l->logo, (GfxRect){GA_X2 + 260.0f, 394.0f, 200.0f, 200.0f}, 40.0f, 24.0f, NV_C_QR_PAPER);
      else gd_icone("aj_trophy", GA_X2 + 300.0f, 434.0f, 120.0f, NV_C_GLASS_FG_66);
      ga_textos(l->nome, i18n(esportes_modalidade(m)->nome), i18n(cfg ? "OK mostra ou esconde a liga." : "OK abre a liga."));
    }
  }
}

/* --- vazio, carregando e falha (E-18 e E-20) ---------------------------------- */
static void ga_meio(TxtEstilo e, const char *t, unsigned cor, float y, float maxw) {
  gd_tx(e, t, cor, 960.0f - fminf(gd_larg(e, t), maxw) * 0.5f, y, maxw + 2.0f);
}
static void ga_vazio(int base) {
  int est = gs_empty_state(screen), canais = base == 2700, fav = !strcmp(screen, "esportes-favoritos");
  const char *t, *d = NULL;
  struct { int id; const char *t, *i; } b[2] = {{0}};
  if (est > 0) { plrui_anel_solto(960.0f, 540.0f, 34.0f, SDL_GetTicks(), 0.85f); ga_meio(GD_PAPEL(40, 700), i18n("Carregando…"), NV_C_TEXT_PRIMARY, 610.0f, 1200.0f); return; }
  if (est < 0) { t = "Não foi possível atualizar"; d = "Confira a internet e tente de novo."; b[0].id = 2034; b[0].t = "Tentar novamente"; b[0].i = "aj_rotate-cw"; }
  else if (canais) { t = "Nenhum canal de esportes na sua lista"; d = "Procuramos pelo nome e pela categoria dos canais."; b[0].id = 3410; b[0].t = "Gerenciar fontes"; b[0].i = "aj_settings-2"; b[1].id = 3411; b[1].t = "Ver todos os canais"; b[1].i = "aj_layout-grid"; }
  else if (fav && !esportes_favoritos_times()) { t = "Escolha os times que você segue"; d = "Os jogos deles aparecem aqui e abrem a Agenda."; b[0].id = 2022; b[0].t = "Escolher times"; b[0].i = "aj_star"; }
  else if (gs_so_meus_times && base == 2200) { t = "Nenhum jogo para seus times"; d = "O filtro «Só meus times» está ligado."; b[0].id = 3412; b[0].t = "Mostrar todos os jogos"; b[0].i = "aj_rotate-ccw"; }
  else { t = base == 2600 ? "Nenhuma notícia agora" : base == 2200 ? "Nenhum jogo por aqui" : "Nenhum resultado"; if (query[0]) { b[0].id = 3413; b[0].t = "Limpar busca"; b[0].i = "aj_x"; } }
  gd_icone(est < 0 ? "aj_wifi-off" : canais ? "aj_tv" : base == 2600 ? "aj_scroll-text" : "aj_calendar", 924.0f, 498.0f, 72.0f, NV_C_GLASS_FG_66);
  ga_meio(GD_PAPEL(40, 700), i18n(t), NV_C_TEXT_PRIMARY, 586.0f, 1600.0f);
  if (d) ga_meio(GD_PAPEL(24, 400), i18n(d), NV_C_GLASS_FG_88, 650.0f, 1700.0f);
  float w = 0.0f;
  for (int i = 0; i < 2; i++) if (b[i].id) w += ceilf(gd_larg(GD_BODYL, i18n(b[i].t))) + 59.0f + 12.0f;
  float x = 960.0f - (w - 12.0f) * 0.5f;
  for (int i = 0; i < 2; i++) if (b[i].id) x = gj_btn(b[i].id, i18n(b[i].t), b[i].i, x, 707.0f);
}

/* --- E-17 · noticia aberta ---------------------------------------------------- */
static void ga_artigo(void) {
  const EspNoticia *a = esportes_noticia(gs_article);
  if (!a) return;
  GfxRect f = {760.0f, 0.0f, 1160.0f, NV_TELA_H};
  if (a->imagem[0] && tex_obter_larg(a->imagem, 1160.0f)) {
    static const float p[3] = {0.0f, 0.18f, 0.62f};
    const unsigned c[3] = {NV_C_GLASS_BG, GD_COM_ALFA(NV_C_GLASS_BG, 215), GD_COM_ALFA(NV_C_GLASS_BG, 0)}, tp[2] = {GD_COM_ALFA(NV_C_GLASS_BG, 200), GD_COM_ALFA(NV_C_GLASS_BG, 0)};
    static const float p2[2] = {0.0f, 1.0f};
    ga_foto(a->imagem, f, 0.0f);
    gfx_degrade(f, 0.0f, 1, 3, p, c);
    gfx_degrade((GfxRect){f.x, 0.0f, f.w, 200.0f}, 0.0f, 0, 2, p2, tp);
    gj_cabecalho(1.0f);
  }
  gd_tx(GD_PAPEL(20, 600), a->origem[0] ? a->origem : "ESPN", NV_C_GLASS_FG_88, 96.0f, 176.0f, 800.0f);
  float y = 222.0f + txt_bloco_bruto(TXT_VOD_52B, a->titulo, 255, 255, 255, 96.0f, 222.0f, 860.0f, 63.0f, 1, 3) + 16.0f;
  y += txt_bloco_bruto(GD_PAPEL(26, 400), a->resumo, GFX_TOK_BYTES(NV_C_GLASS_FG_88), 96.0f, y, 860.0f, 38.0f, 0.92f, 12) + 32.0f;
  gj_btn(2020, i18n("Voltar às notícias"), "aj_arrow-left", 96.0f, fminf(y, 960.0f));
}

/* --- a pagina ------------------------------------------------------------------ */
static void ga_pagina(void) {
  static int visto;
  static char pagina[48];
  if (!strcmp(screen, "esportes-artigo")) { ga_artigo(); return; }
  int n = 0, base = gs_lista_base(&n), spoiler = gs_sem_spoiler(), vis = gs_lista_lin();
  gs_pager(n, vis);
  if (strcmp(pagina, screen)) { snprintf(pagina, sizeof pagina, "%s", screen); visto = gs_page; }
  if (!n) { ga_vazio(base); ga_cabecalho(); return; }
  if (focus >= base && focus < base + GS_LISTA_VIS) visto = gs_page + focus - base;
  if (visto >= n) visto = n - 1;
  float rola = ga_rola(base, n), y0 = ga_aba() >= 0 ? 292.0f : 216.0f, alt = ga_alt(base), fim = y0;
  /* Muitos titulos de grupo empurram o fim da pagina: a lista sobe o que falta para o foco caber. */
  static float sobe;
  float falta = ga_topo(base, visto) + alt + (ga_grupo(base, visto)[0] ? 30.0f : 0.0f) - ga_topo(base, gs_page) - (1030.0f - y0);
  if (focus < base || focus >= base + GS_LISTA_VIS || falta < 0.0f) falta = 0.0f;
  sobe = gv_reduzir_movimento() ? falta : sobe + (falta - sobe) * (1.0f - expf(-gv_dt * 14.0f));
  rola += sobe;
  int ini = (int)floorf(fmaxf(0.0f, gs_grid_row));
  GfxRecorteAnt clip = gfx_recorte_dentro(16.0f, y0 - 10.0f, GA_W + 64.0f, NV_TELA_H - y0 - 40.0f);
  for (int i = ini; i < n; i++) {
    float y = y0 + ga_topo(base, i) - rola;
    const char *g = ga_grupo(base, i);   /* depois do ga_topo: os dois usam o mesmo texto */
    int j = i - gs_page, id = base + j, reg = gv_reg;
    if (y > NV_TELA_H - 60.0f || j > vis) break;
    float og = gfx_opacidade_grupo, a = anim_clamp((NV_TELA_H - 6.0f - y - alt) / 40.0f, 0.0f, 1.0f);
    if (j < 0 || j >= vis) { gv_reg = 0; id = -9; a *= gs_grid_row != (float)gs_page ? 1.0f : 0.0f; }
    gfx_opacidade_grupo = og * a;
    if (g[0]) { gd_tx(GD_PAPEL(18, 600), g, NV_C_GLASS_FG_88, 48.0f, y, 600.0f); y += 30.0f; }
    GfxRect r = {48.0f, y, GA_W, alt - 8.0f};
    gs_chave = 0x4000000 + base * 4096 + i;
    if (a > 0.004f) {
      if (base == 2200) ga_jogo(&gs_games[i], id, r, spoiler);
      else if (base == 2700) ga_canal(i, id, r);
      else if (base == 2600) ga_noticia(i, id, r);
      else if (base == 2800) {
        const EspParticipante *t = esportes_time(gs_team_ids[i]);
        EspEvento e = gs_team_event(gs_team_ids[i]);
        ga_marca(id, t->logo, gs_sport < 0 ? 0 : gs_sport, t->nome, NULL, 1, esportes_segue_time(&e, 0), r);
      } else {
        int k = gs_indices[i], m = esportes_catalogo_modalidade(k), cfg = !strcmp(screen, "esportes-visibilidade");
        const EspLiga *l = esportes_catalogo_liga(k);
        ga_marca(id, l->logo, -1, l->nome, i18n(esportes_modalidade(m)->nome), cfg, cfg && esportes_liga_habilitada(m, l->id), r);
      }
      if (id >= 0) gs_lista_alvo(id, r, base == 2200 ? gs_hold : NULL);
      fim = fmaxf(fim, y + alt);
    }
    gfx_opacidade_grupo = og;
    gv_reg = reg;
  }
  gs_chave = 0;
  gfx_recorte_voltar(clip);
  if (fim < NV_TELA_H - 34.0f) {
    char b[96];
    if (n <= vis) snprintf(b, sizeof b, i18n(base == 2200 ? "%d jogos" : base == 2700 ? "%d canais" : base == 2600 ? "%d notícias" : "%d itens"), n);
    else snprintf(b, sizeof b, i18n("%d–%d de %d"), gs_page + 1, gs_page + vis > n ? n : gs_page + vis, n);
    gd_tx(GD_PAPEL(18, 500), base == 2200 && esportes_erro() ? i18n("Não foi possível atualizar. Mostrando o que já estava salvo.") : b, NV_C_GLASS_FG_66, 48.0f, fim, GA_W);
  }
  ga_previa(base, visto, spoiler);
  ga_cabecalho();
}
static int ga_ativar(void) {
  if (focus >= GA_ABA && focus < GA_ABA + 5) { ga_ir(focus - GA_ABA); return 1; }
  if (focus == 3410) { g5ui_open("fontes-gerenciar"); return 1; }
  if (focus == 3411) { gv_filtrar("", "grade"); return 1; }
  if (focus == 3412) { gs_so_meus_times = 0; gs_revision = ~0u; return 1; }
  if (focus == 3413) { query[0] = 0; gs_revision = ~0u; return 1; }
  return 0;
}
/* Abas trocam na hora com ESQUERDA e DIREITA; BAIXO entra na lista. */
static int ga_seta(SDL_Keycode k) {
  int a = ga_aba();
  if (a < 0) return 0;
  /* Entrar nas abas cai sempre na aberta, nao na mais proxima. */
  if ((k == SDLK_DOWN && (focus == 2002 || focus == 2021)) || (k == SDLK_UP && (focus == 2034 || (focus >= 3410 && focus <= 3413)))) { focus = GA_ABA + a; return 1; }
  if (focus < GA_ABA || focus >= GA_ABA + 5) return 0;
  if (k == SDLK_LEFT) { ga_ir(a - 1); return 1; }
  if (k == SDLK_RIGHT) { ga_ir(a + 1); return 1; }
  int n = 0, base = gs_lista_base(&n);
  if (k == SDLK_DOWN && n) { focus = base; return 1; }
  return 0;
}
