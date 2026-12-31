/* Fluxo 05 · Match Center em tela cheia (C-01 a C-08, E-22, 22/12): o jogo ocupa a
 * tela, o placar fica embaixo a esquerda e sobe para virar a coluna de detalhes.
 * Estados, tempos e reversao continuam em guiav5_evento.inc. Incluido por ele. */
#define GJ_X ANC(96.0f)
#define GJ_W 820.0f
#define GJ_MAIS ((int)((GS_PE(869.0f) - 869.0f) / 76.0f))   /* linhas a mais acima dos botoes: 1 a 90% */

static float gj_btn(int id, const char *t, const char *ic, float x, float y) {
  float ant = gs_pilula_ico;
  gs_pilula_ico = 19.0f;
  float w = ceilf(gd_larg(GD_BODYL, t)) + 32.0f + 27.0f;
  gs_pilula_fx(id, t, ic, 0, x, y, w, 16.0f, 8.0f, ajustes_vidro() ? NV_C_GLASS_KEY : NV_C_SOLID_KEY, 0, 0);
  gs_pilula_ico = ant;
  return x + w + 12.0f;
}
static const char *gj_curto(const EspParticipante *p) { return p->curto[0] ? p->curto : p->nome; }

/* --- conteudo das abas (y 361 a 800) ----------------------------------------- */
static float gj_fato(const char *tempo, const char *icone, const char *fato, const char *apoio, float y) {
  float aw = apoio && *apoio ? gs_tx_dir(GD_PAPEL(20, 500), apoio, NV_C_GLASS_FG_88, GJ_X + GJ_W, y + 2.0f, GJ_W * 0.42f) + 16.0f : 0.0f;
  gd_tx(GD_PAPEL(22, 700), tempo, NV_C_TEXT_PRIMARY, GJ_X, y + 1.0f, 76.0f);
  gd_icone(icone, GJ_X + 84.0f, y + 2.0f, 24.0f, NV_C_GLASS_FG_88);
  gd_tx(GD_PAPEL(24, 600), fato, NV_C_TEXT_PRIMARY, GJ_X + 128.0f, y, GJ_W - 128.0f - aw);
  return y + 84.0f;
}
static void gj_resumo(const EspEvento *e, int spoiler) {
  float y = 379.0f + GS_DY;
  char min[16], fato[200], ap[320] = "";
  const char *resto = gs_mc_minuto(e->detalhe, min, sizeof min);
  if (e->estado != 0 && spoiler) y = gj_fato("–", "aj_eye-off", i18n("Placar oculto (Sem spoilers)"), "", y);
  else if (e->estado != 0) {
    const char *st = e->estado == 1 ? i18n("Ao vivo") : i18n("Encerrado");
    const char *per = resto ? resto : (e->estado == 1 ? e->detalhe : "");
    int a, b;
    snprintf(fato, sizeof fato, "%s%s%s", st, per[0] && strcmp(per, st) ? " · " : "", strcmp(per, st) ? per : "");
    if (gs_mc_placar(e, &a, &b)) snprintf(ap, sizeof ap, "%d – %d", a, b);
    y = gj_fato(min[0] ? min : "–", e->estado == 1 ? "aj_radio" : "aj_check", fato, ap, y);
  }
  y = gj_fato(gs_hora(e->inicio), "aj_play", i18n("Início"), gs_data(e->inicio), y);
  if (e->local[0] || e->cidade[0])
    y = gj_fato("", "aj_map-pin", e->local[0] ? e->local : e->cidade, e->local[0] ? e->cidade : "", y);
  ap[0] = 0;
  for (int i = 1; i < e->nEmissoras; i++) {
    size_t n = strlen(ap);
    snprintf(ap + n, sizeof ap - n, "%s%s", i > 1 ? " · " : "", e->emissoras[i]);
  }
  const char *em = e->nEmissoras ? e->emissoras[0] : gs_watch_n ? gs_watch[0].name : "";
  if (em[0]) gj_fato("", "aj_tv", em, ap, y);
}
static void gj_estatisticas(const EspEvento *e, int spoiler) {
  int ns = esportes_estatisticas_n(), hide = spoiler && e->estado != 0;
  for (int i = 0; i < ns && i < 6 + GJ_MAIS; i++) {
    const EspEstatistica *st = esportes_estatistica_item(i);
    float y = 365.0f + GS_DY + 74.0f * (float)i;
    const char *va = hide || !st->casa[0] ? "–" : st->casa, *vb = hide || !st->fora[0] ? "–" : st->fora;
    float lw = fminf(gd_larg(GD_PAPEL(22, 500), st->rotulo), 520.0f);
    double a = 0.0, b = 0.0;
    int ok = !hide && gs_stat_parse_num(st->casa, &a) && gs_stat_parse_num(st->fora, &b) && a >= 0.0 && b >= 0.0 && a + b > 0.0;
    gd_tx(GD_PAPEL(28, 700), va, NV_C_TEXT_PRIMARY, GJ_X, y, 140.0f);
    gd_tx(GD_PAPEL(22, 500), st->rotulo, NV_C_GLASS_FG_88, GJ_X + (GJ_W - lw) * 0.5f, y + 4.0f, lw + 4.0f);
    gs_tx_dir(GD_PAPEL(28, 700), vb, NV_C_TEXT_PRIMARY, GJ_X + GJ_W, y, 140.0f);
    if (ok) {
      float wa = (GJ_W - 8.0f) * (float)(a / (a + b));
      if (wa > 1.0f) gs_cor((GfxRect){GJ_X, y + 44.0f, wa, 8.0f}, 4.0f, NV_C_HOME21_C_5C80F2, 1.0f);
      if (GJ_W - 8.0f - wa > 1.0f) gs_cor((GfxRect){GJ_X + wa + 8.0f, y + 44.0f, GJ_W - 8.0f - wa, 8.0f}, 4.0f, NV_C_HOME21_C_E5484D, 1.0f);
    } else gs_cor((GfxRect){GJ_X, y + 44.0f, GJ_W, 8.0f}, 4.0f, NV_C_GLASS_SEG, 1.0f);
  }
  if (!ns) {
    gd_tx(GD_PAPEL(24, 600), i18n(e->estado == 0 ? "As estatísticas aparecem quando o jogo começar" : "Estatísticas ainda não chegaram"), NV_C_TEXT_PRIMARY, GJ_X, 379.0f + GS_DY, GJ_W);
    gd_tx(GD_PAPEL(20, 500), gs_kickoff, NV_C_GLASS_FG_88, GJ_X, 419.0f + GS_DY, GJ_W);
  }
}
static void gj_tabela(const EspEvento *e, int spoiler) {
  int nc = esportes_classificacao_n(), start = 0, i0 = 0, fim = nc, lin = 5 + GJ_MAIS;
  const char *grp = "";
  for (int i = 0; i < nc && e->nParticipantes > 0; i++) {
    const EspClassif *it = esportes_classificacao_item(i);
    if ((e->participantes[0].id[0] && !strcmp(it->id, e->participantes[0].id)) || !strcmp(it->nome, e->participantes[0].nome)) { start = i; break; }
  }
  if (nc > 0) grp = esportes_classificacao_item(start)->grupo;
  if (grp[0]) {
    i0 = start;
    while (i0 > 0 && !strcmp(esportes_classificacao_item(i0 - 1)->grupo, grp)) i0--;
    for (fim = i0; fim < nc && !strcmp(esportes_classificacao_item(fim)->grupo, grp); ) fim++;
  }
  start = start > i0 + 1 ? start - 1 : i0;
  if (start + lin > fim) start = fim - lin > i0 ? fim - lin : i0;
  const TxtEstilo c = GD_PAPEL(18, 600), l = GD_PAPEL(24, 600), p7 = GD_PAPEL(24, 700);
  const float col[3] = {GJ_X + 640.0f, GJ_X + 730.0f, GJ_X + 820.0f};   /* bordas direitas: J, SG, Pts */
  gd_tx(c, grp[0] ? grp : i18n("Classificação"), NV_C_GLASS_FG_66, GJ_X + 60.0f, 364.0f + GS_DY, 480.0f);
  if (nc <= 0) {
    gd_tx(l, i18n(esportes_classificacao_carregando() ? "Carregando…" : "Esta competição não tem tabela"), NV_C_TEXT_PRIMARY, GJ_X, 420.0f + GS_DY, GJ_W);
    return;
  }
  if (!spoiler) {
    gs_tx_dir(c, i18n("J"), NV_C_GLASS_FG_66, col[0], 364.0f + GS_DY, 70.0f);
    gs_tx_dir(c, i18n("SG"), NV_C_GLASS_FG_66, col[1], 364.0f + GS_DY, 70.0f);
    gs_tx_dir(c, i18n("Pts"), NV_C_GLASS_FG_66, col[2], 364.0f + GS_DY, 70.0f);
  }
  for (int i = start, n = 0; i < fim && n < lin; i++, n++) {
    const EspClassif *it = esportes_classificacao_item(i);
    float y = 411.0f + GS_DY + 76.0f * (float)n;
    char d[48];
    int joga = 0;
    for (int q = 0; q < e->nParticipantes && q < 2; q++)
      joga |= (e->participantes[q].id[0] && !strcmp(it->id, e->participantes[q].id)) || !strcmp(it->nome, e->participantes[q].nome);
    if (joga) gs_cor((GfxRect){GJ_X - 20.0f, y - 16.0f, GJ_W + 40.0f, 61.0f}, 14.0f, ajustes_vidro() ? NV_C_CARD_SOFT : NV_C_SOLID_KEY, 1.0f);
    snprintf(d, sizeof d, "%d", it->pos > 0 ? it->pos : i + 1);
    gd_tx(l, d, NV_C_TEXT_PRIMARY, GJ_X, y, 50.0f);
    gd_tx(l, it->nome, joga ? NV_C_TEXT_PRIMARY : NV_C_GLASS_FG_88, GJ_X + 60.0f, y, 480.0f);
    if (spoiler) continue;
    snprintf(d, sizeof d, "%d", it->jogos); gs_tx_dir(GD_PAPEL(24, 500), d, NV_C_TEXT_PRIMARY, col[0], y, 80.0f);
    if (it->saldo < 0) snprintf(d, sizeof d, "−%d", -it->saldo); else snprintf(d, sizeof d, "%s%d", it->saldo ? "+" : "", it->saldo);
    gs_tx_dir(GD_PAPEL(24, 500), d, NV_C_TEXT_PRIMARY, col[1], y, 80.0f);
    if (it->pontos > 0 || it->jogos > 0) snprintf(d, sizeof d, "%d", it->pontos); else snprintf(d, sizeof d, "–");
    gs_tx_dir(p7, d, NV_C_TEXT_PRIMARY, col[2], y, 80.0f);
  }
}
/* Canal numa linha de 84: marca, nome, numero e «No ar» (C-05 e C-08). */
static void gj_canal(int id, int j, float x, float y, float w, int interativo) {
  GfxRect r = {x, y, w, 84.0f};
  float f = gv_ff_de(gv_ff_dono(id), id, interativo && gv_btn_foc(id));
  int ativo = gs_watch_active_id[0] && gs_watch_id_match(gs_watch[j].id, gs_watch_active_id);
  int pend = gs_watch_pending_id[0] && gs_watch_id_match(gs_watch[j].id, gs_watch_pending_id);
  char d[160];
  int canal = gs_canal_info(gs_watch[j].id, NULL, 0);
  r = gv_ff_ceder(r, f);
  gs_cor(r, 18.0f, ajustes_vidro() ? NV_C_CARD_SOFT : NV_C_SOLID_KEY, 1.0f - f);
  gd_papel_foco(r, 18.0f, f);
  unsigned t1 = gd_mistura(NV_C_GLASS_FG, NV_C_HOME21_C_0B0D10, gv_ff_tinta(f)), t2 = gd_mistura(NV_C_GLASS_FG_66, NV_C_HOME21_C_393D47, gv_ff_tinta(f));
  GfxRect lb = {r.x + 14.0f, r.y + 14.0f, 96.0f, 56.0f};
  guia_logo_placa(gs_watch[j].logo, gs_watch[j].name, lb, 12.0f, 0.0f, f, 1.0f);
  if (canal > 0) snprintf(d, sizeof d, i18n("Canal %d"), canal); else snprintf(d, sizeof d, "%s", i18n("Na sua lista"));
  if (gs_canal_quali[0]) { size_t n = strlen(d); snprintf(d + n, sizeof d - n, " · %s", gs_canal_quali); }
  const char *st = pend ? i18n("Abrindo…") : ativo ? i18n("No ar") : "";
  float sw = st[0] ? gs_tx_dir(GD_PAPEL(18, 700), st, t1, r.x + r.w - 24.0f, r.y + 31.0f, 160.0f) + 20.0f : 0.0f;
  gd_tx(GD_PAPEL(24, 600), gs_watch[j].name, t1, r.x + 130.0f, r.y + 15.0f, r.w - 154.0f - sw);
  gd_tx(GD_PAPEL(18, 500), d, t2, r.x + 130.0f, r.y + 48.0f, r.w - 154.0f - sw);
  if (interativo) {
    ponteiro_alvo(x, y, w, 84.0f, point_focus, point_activate, id, 0);
    gv_registra(id, x, y, w, 84.0f);
  }
}
static void gj_transmissao(const EspEvento *e, int interativo) {
  int n = gs_watch_n > 3 ? 3 : gs_watch_n;
  for (int j = 0; j < n; j++) gj_canal(GS_MC_CANAL + j, j, GJ_X, 361.0f + GS_DY + 92.0f * (float)j, GJ_W, interativo);
  if (n) { gd_tx(GD_PAPEL(20, 500), i18n("Trocar de canal mantém o jogo aberto."), NV_C_GLASS_FG_88, GJ_X, 361.0f + GS_DY + 92.0f * (float)n, GJ_W); return; }
  gd_tx(GD_PAPEL(24, 600), i18n("Nenhum canal seu transmite este jogo"), NV_C_TEXT_PRIMARY, GJ_X, 379.0f + GS_DY, GJ_W);
  if (e->nEmissoras) {
    char d[240];
    snprintf(d, sizeof d, i18n("A transmissão oficial é de %s."), e->emissoras[0]);
    gd_tx(GD_PAPEL(20, 500), d, NV_C_GLASS_FG_88, GJ_X, 419.0f + GS_DY, GJ_W);
  }
}

/* --- estado, placar, abas e acoes: t = 0 recolhido, 1 aberto ------------------ */
static void gj_copia(const EspEvento *e, int sport, int spoiler, float t, float alfaDet, int abas, int saindo) {
  int fut = gs_mc_ramo_futuro;
  float k = t * t * (3.0f - 2.0f * t), og = gfx_opacidade_grupo;
  float y0 = fut ? 690.0f : 712.0f, x = GJ_X;
  y0 = GS_PE(y0 + 259.0f) - 259.0f;   /* os botoes, 259 abaixo, ficam presos a base */
  char b[320], min[16], did[128], dnome[160];
  const char *canal = NULL;
  if (gs_watch_active_id[0])
    for (int j = 0; j < gs_watch_n; j++)
      if (gs_watch_id_match(gs_watch[j].id, gs_watch_active_id)) { canal = gs_watch[j].name; break; }
  if (!canal) canal = gs_evento_canal(e, did, sizeof did, dnome, sizeof dnome);
  if (!canal[0] && gs_watch_n) canal = gs_watch[0].name;

  /* Estado e competicao numa linha. */
  float ey = anim_mistura(y0, 140.0f + GS_DY, k);
  gs_mc_minuto(e->detalhe, min, sizeof min);
  if (e->estado == 1) {
    const char *rel = spoiler ? "" : min[0] ? min : e->detalhe;
    snprintf(b, sizeof b, "%s%s%s", i18n("Ao vivo"), rel[0] ? " · " : "", rel);
    gs_cor((GfxRect){x, ey + 9.0f, 12.0f, 12.0f}, 6.0f, NV_C_PRESSURE_CRIT, gv_reduzir_movimento() ? 1.0f : 0.75f + 0.25f * sinf(SDL_GetTicks() * 0.004f));
    x += 24.0f;
  } else if (e->estado == 0) snprintf(b, sizeof b, "%s, %s", gs_dia(e->inicio), gs_hora(e->inicio));
  else snprintf(b, sizeof b, "%s", i18n("Encerrado"));
  x += gd_tx(GD_PAPEL(24, 700), b, NV_C_TEXT_PRIMARY, x, ey, 420.0f) + 12.0f;
  snprintf(b, sizeof b, "%s%s%s", e->liga, canal[0] ? " · " : "", canal);
  gd_tx(GD_PAPEL(22, 500), b, NV_C_GLASS_FG_88, x, ey + 1.0f, GJ_X + GJ_W + 200.0f - x);

  /* Placar: escudo, nome, placar, escudo, nome. */
  float lado = anim_mistura(84.0f, 64.0f, k), py = anim_mistura(y0 + 51.0f, 189.0f + GS_DY, k), cy = py + lado * 0.5f;
  TxtEstilo en = k > 0.5f ? GD_PAPEL(28, 700) : GD_PAPEL(34, 700), es = k > 0.5f ? TXT_VOD_52B : GD_PAPEL(66, 700);
  if (e->nParticipantes == 2) {
    const EspParticipante *a = &e->participantes[0], *c = &e->participantes[1];
    if (e->estado == 0) snprintf(b, sizeof b, "×");
    else if (spoiler) snprintf(b, sizeof b, "– × –");
    else snprintf(b, sizeof b, "%s – %s", a->pontos[0] ? a->pontos : "0", c->pontos[0] ? c->pontos : "0");
    float sw = gd_larg(es, b), livre = (GJ_W + 260.0f * (1.0f - k) - 2.0f * lado - 32.0f - sw - 56.0f) * 0.5f;
    const char *na = gd_larg(en, a->nome) > livre ? gj_curto(a) : a->nome, *nc = gd_larg(en, c->nome) > livre ? gj_curto(c) : c->nome;
    x = GJ_X;
    gs_team(a, sport, x, py, lado); x += lado + 16.0f;
    x += gd_tx(en, na, NV_C_TEXT_PRIMARY, x, cy - gd_caixa(en) * 0.5f, livre) + 28.0f;
    x += gd_tx(es, b, NV_C_TEXT_PRIMARY, x, cy - gd_caixa(es) * 0.5f, sw + 8.0f) + 28.0f;
    gs_team(c, sport, x, py, lado); x += lado + 16.0f;
    gd_tx(en, nc, NV_C_TEXT_PRIMARY, x, cy - gd_caixa(en) * 0.5f, livre);
  } else gd_tx(en, e->nome, NV_C_TEXT_PRIMARY, GJ_X, cy - gd_caixa(en) * 0.5f, GJ_W);

  float fechado = anim_clamp(1.0f - t * 2.5f, 0.0f, 1.0f);
  if (fechado > 0.01f) {
    gfx_opacidade_grupo = og * fechado;
    if (e->estado == 0) {
      long m = (long)(e->inicio - time(NULL)) / 60;
      if (m > 0 && m < 60) snprintf(b, sizeof b, i18n("Começa em %d min"), (int)m);
      else if (m > 0 && m < 24 * 60) snprintf(b, sizeof b, i18n("Começa em %d h %d min"), (int)(m / 60), (int)(m % 60));
      else snprintf(b, sizeof b, "%s", gs_data(e->inicio));
      if (gs_venue[0]) { size_t n = strlen(b); snprintf(b + n, sizeof b - n, " · %s", gs_venue); }
    } else gs_mc_nota(e, spoiler, b, sizeof b);
    gd_tx(GD_PAPEL(22, 500), b, NV_C_GLASS_FG_88, GJ_X, y0 + 156.0f, 1000.0f);
    /* Forma recente dos dois, a direita (C-06). */
    if (fut && !spoiler && e->nParticipantes == 2) {
      char fm[2][5];
      int n[2], tem = 0;
      for (int p = 0; p < 2; p++) { n[p] = gs_team_recent_form(e->participantes[p].nome, fm[p]); tem |= n[p] > 0; }
      if (tem) {
        gd_tx(GD_PAPEL(20, 600), i18n("Últimos jogos"), NV_C_GLASS_FG_88, 1300.0f + GS_DX, y0 + 100.0f, 400.0f);
        for (int p = 0; p < 2; p++) {
          float fy = y0 + 140.0f + 64.0f * (float)p;
          gs_team(&e->participantes[p], sport, 1300.0f + GS_DX, fy + 2.0f, 44.0f);
          if (n[p] > 0) gs_draw_form_badges(fm[p], n[p], 1356.0f + GS_DX, fy, 48.0f, 12.0f, 24.0f);
          else gd_tx(GD_PAPEL(20, 500), i18n("Sem resultados recentes"), NV_C_GLASS_FG_66, 1360.0f + GS_DX, fy + 12.0f, 400.0f);
        }
      }
    }
    gfx_opacidade_grupo = og;
  }

  if (alfaDet > 0.02f && t > 0.13f) {
    static const char *const nomes[4] = {"Resumo", "Estatísticas", "Tabela", "Transmissão"};
    gfx_opacidade_grupo = og * alfaDet;
    int reg = gv_reg, sp = gd_sem_ponteiro;
    if (!abas || saindo) { gv_reg = 0; gd_sem_ponteiro = 1; }
    x = GJ_X;
    for (int i = 0; i < 4; i++) {
      float w = ceilf(gd_larg(GD_BODYL, i18n(nomes[i]))) + 48.0f;
      gs_pilula_fx(2090 + i, i18n(nomes[i]), NULL, 0, x, 277.0f + GS_DY, w, 24.0f, 0.0f, 0, gs_tab == i, 0);
      x += w + 12.0f;
    }
    if (gs_tab == 0) gj_resumo(e, spoiler);
    else if (gs_tab == 1) gj_estatisticas(e, spoiler);
    else if (gs_tab == 2) gj_tabela(e, spoiler);
    else gj_transmissao(e, !saindo && abas);
    gv_reg = reg; gd_sem_ponteiro = sp;
    gfx_opacidade_grupo = og;
  }

  /* Acoes: baixam no meio do caminho, quando trocam de rotulo. */
  int aberto = gs_mc_fase == GS_MC_T0B || (gs_mc_fase == GS_MC_T12 && gs_morph_rampa.alvo == 1);
  float ay = anim_mistura(y0 + 203.0f, GS_PE(869.0f) - 56.0f, k);
  x = GJ_X;
  gfx_opacidade_grupo = og * fmaxf(alfaDet, 1.0f - fminf(1.0f, t * 2.0f));
  if (e->estado == 0 && e->inicio > time(NULL)) x = gj_btn(2088, i18n(gs_event_reminder_idx(e) >= 0 ? "Lembrete ativo" : "Lembrar"), "aj_bell", x, ay);
  else if (e->estado != 2) {
    int tem = gs_watch_n > 0;
    x = gj_btn(tem ? 2080 : 2095, i18n(tem ? "Assistir" : "Onde assistir"), tem ? "aj_play" : "aj_tv", x, ay);
  }
  x = gj_btn(2094, i18n(aberto ? "Recolher" : "Detalhes"), aberto ? "aj_chevron-down" : "aj_list", x, ay);
  if (aberto && gs_watch_n > 3) x = gj_btn(2095, i18n("Ver canais"), "aj_tv", x, ay);
  if ((aberto || e->estado == 2) && gs_follow_action) {
    int segue = gs_follow_state && gs_follow_state(e);
    if (segue) snprintf(b, sizeof b, "%s", i18n("Seguindo"));
    else if (e->nParticipantes) snprintf(b, sizeof b, i18n("Seguir %s"), gj_curto(&e->participantes[0]));
    else snprintf(b, sizeof b, "%s", i18n("Seguir"));
    x = gj_btn(2089, b, "aj_star", x, ay);
  }
  if (aberto && gs_dvr_tem_api() && e->estado <= 1) {
    int ag = gs_dvr_canal(did, sizeof did, dnome, sizeof dnome) && gs_dvr_esta_agendado(did, e->inicio);
    gj_btn(2096, i18n(ag ? "Gravação agendada" : "Gravar jogo"), "aj_circle-dot", x, ay);
  }
  gfx_opacidade_grupo = og;
}

/* O jogo na tela, com os veus que dao leitura: embaixo recolhido, a esquerda aberto. */
static void gj_cena(const EspEvento *e, int sport, GfxRect film, float t, float a) {
  float cheia = anim_clamp((film.w - 720.0f) / 1200.0f, 0.0f, 1.0f), og = gfx_opacidade_grupo;
  gs_preview_veu = 0;
  gs_preview_desenhar(film, e, sport, 1.0f, 28.0f * (1.0f - cheia), 0, 0, 0);
  GfxRecorteAnt r = gfx_recorte_dentro(film.x, film.y, film.w, film.h);
  gfx_opacidade_grupo = og * a;
  { static const float p[2] = {0.0f, 1.0f};
    const unsigned topo[2] = {0x080B12B8u, 0x080B1200u}, baixo[2] = {0x080B1200u, GD_COM_ALFA(0x080B12FFu, 236.0f - 90.0f * t)};
    static const float pe[3] = {0.0f, 0.44f, 0.62f};
    const unsigned esq[3] = {GD_COM_ALFA(0x080B12FFu, 247.0f * t), GD_COM_ALFA(0x080B12FFu, 240.0f * t), 0x080B1200u};
    gfx_degrade((GfxRect){0.0f, 0.0f, NV_TELA_W, ANC(220.0f)}, 0.0f, 0, 2, p, topo);
    gfx_degrade((GfxRect){0.0f, ANC(440.0f), NV_TELA_W, ANC(640.0f)}, 0.0f, 0, 2, p, baixo);
    if (t > 0.004f) gfx_degrade((GfxRect){0.0f, 0.0f, NV_TELA_W, NV_TELA_H}, 0.0f, 1, 3, pe, esq); }
  gs_cor((GfxRect){1817.0f + GS_DX, GS_PE(1039.0f) - 54.0f, 54.0f, 54.0f}, 27.0f, NV_C_HOME21_C_00000066, 1.0f);
  gd_icone(ajustes_guia_previa_sem_som() ? "aj_volume-x" : "aj_volume-2", 1832.0f + GS_DX, GS_PE(1039.0f) - 39.0f, 24.0f, NV_C_GLASS_FG_88);
  gfx_recorte_voltar(r);
  gfx_opacidade_grupo = og;
}
static void gj_cabecalho(float a) {
  int reg = gv_reg, sp = gd_sem_ponteiro;
  float og = gfx_opacidade_grupo;
  gv_reg = 0; gd_sem_ponteiro = 1; gfx_opacidade_grupo = og * a;
  gd_cabecalho();
  gv_reg = reg; gd_sem_ponteiro = sp; gfx_opacidade_grupo = og;
}

static void gs_event_draw(void) {
  const EspEvento *e = &gs_selected;
  int sport = gs_sport_id(e->modalidade);
  if (sport < 0) sport = 0;
  gs_morph_avancar(gv_dt);
  if (strcmp(screen, "esportes-evento")) return;
  int saindo = gs_evento_em_saida(), reg = gv_reg, sp = gd_sem_ponteiro;
  if (saindo) { gv_reg = 0; gd_sem_ponteiro = 1; num_focus = 0; }
  float og = gfx_opacidade_grupo, hub = gs_evento_hub_alfa_atual(), a = gs_evento_vidro_alfa_atual(), det = gs_evento_detalhe_alfa_atual();
  int abas = !saindo && gs_evento_abas_ativas();
  if (hub > 0.01f && gs_mc_origin_kind != GS_ORIGEM_COMP && gs_mc_origin_kind != GS_ORIGEM_OUTRO) {
    int r = gv_reg, p = gd_sem_ponteiro;
    gv_reg = 0; gd_sem_ponteiro = 1; gfx_opacidade_grupo = og * hub;
    gs_hub_draw_backdrop_only();
    gfx_opacidade_grupo = og; gv_reg = r; gd_sem_ponteiro = p;
  }
  float ty, by, bw, wb, dh;
  gs_mc_vidro_geo_atual(&ty, &by, &bw, &wb, &dh);
  float t = anim_clamp(dh / 300.0f, 0.0f, 1.0f);
  gj_cena(e, sport, gs_evento_video_rect_atual(), t, a);
  gj_cabecalho(1.0f);
  gfx_opacidade_grupo = og * a;
  gj_copia(e, sport, gs_sem_spoiler(), t, det, abas, saindo);
  gfx_opacidade_grupo = og;
  gv_reg = reg;
  gd_sem_ponteiro = sp;
}
