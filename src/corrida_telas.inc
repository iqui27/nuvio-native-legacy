// PROGRESSO, SOBRE e a SAGA da pagina corrida (29/12, fluxo-detalhes.pen:
// "Progresso · metricas e amigos", "Sobre" e "Quando falta algo"). Incluido por
// corrida.inc.

static void cbCorVeu(GfxRect r, float raio, float a) {
  const float ph[3] = { 0.0f, 0.42f, 0.68f }, pv[2] = { 0.45f, 1.0f };
  const unsigned ch[3] = { NV_C_CORRIDA_C_08090B_00 | (unsigned)(230 * a), NV_C_CORRIDA_C_08090B_00 | (unsigned)(128 * a), NV_C_CORRIDA_C_08090B_00 };
  const unsigned cv[2] = { NV_C_CORRIDA_C_08090B_00, NV_C_CORRIDA_C_08090B_00 | (unsigned)(217 * a) };
  gfx_degrade(r, raio, 1, 3, ph, ch);
  gfx_degrade(r, raio, 0, 2, pv, cv);
}
static void cbCorMeio(TxtEstilo est, const char *s, unsigned cor, float cx, float y, float a) {
  cbTexto(est, s, cor, cx - cbTextoLarg(est, s) * 0.5f, y, a);
}
static void cbCorAnel(float cx, float cy, float frac, const char *grande, const char *apoio, float a) {
  GfxRect r = { cx - 84.0f, cy - 84.0f, 168.0f, 168.0f };
  float cr, cg, cb;
  ajustes_acento(&cr, &cg, &cb);
  gfx_cor((GfxRect){ r.x - 14.0f, r.y - 14.0f, 196.0f, 196.0f }, 0.5f, GFX_TOK_RGB(NV_C_CORRIDA_C_08090A), 0.6f * a);
  gfx_arco(r, 9.0f, 0.0f, 1.0f, 1, 1, 1, 0.15f * a);
  if (frac > 0.001f) gfx_arco(r, 9.0f, 0.0f, anim_clamp(frac, 0.0f, 1.0f), cr, cg, cb, a);
  cbCorMeio(TXT_CB_40B, grande, NV_C_GLASS_FG, cx, cy - 30.0f, a);
  cbCorMeio(TXT_CB_19M, apoio, NV_C_GLASS_FG_62, cx, cy + 20.0f, a);
}
// Um amigo: a inicial num circulo, sempre da mesma cor.
static void cbCorAmigo(const char *nome, float cx, float cy, float d, float a) {
  static const float COR[5][3] = { { 0.18f, 0.55f, 0.41f }, { 0.54f, 0.33f, 0.79f }, { 0.71f, 0.34f, 0.18f }, { 0.17f, 0.44f, 0.72f }, { 0.70f, 0.20f, 0.45f } };
  unsigned h = 0;
  int i, n = 1;
  char ini[8];
  for (i = 0; nome[i]; i++) h = h * 31u + (unsigned char)nome[i];
  while (n < 4 && ((unsigned char)nome[n] & 0xC0) == 0x80) n++;
  snprintf(ini, sizeof ini, "%.*s", n, nome);
  gfx_cor((GfxRect){ cx - d * 0.5f - 3.0f, cy - d * 0.5f - 3.0f, d + 6.0f, d + 6.0f }, 0.5f, GFX_TOK_RGB(NV_C_CORRIDA_C_0A0A0D), a);
  gfx_cor((GfxRect){ cx - d * 0.5f, cy - d * 0.5f, d, d }, 0.5f, COR[h % 5][0], COR[h % 5][1], COR[h % 5][2], a);
  cbCorMeio(TXT_CB_18S, ini, NV_C_GLASS_FG, cx, cy - 11.0f, a);
}
// Quem terminou (ou esta vendo): uma pilula no canto do cartao. So o que o amigo publicou.
static void cbCorPilulaAmigo(const AmigosTitulo *am, float a) {
  const AmigoTit *q = NULL;
  char nome[48], l[128];
  float w;
  int i;
  for (i = 0; i < am->n && !q; i++) if (am->a[i].terminou) q = &am->a[i];
  for (i = 0; i < am->n && !q; i++) if (am->a[i].viu || am->a[i].agora) q = &am->a[i];
  if (!q) return;
  amigostitulo_primeiro_nome(q->nome, nome, sizeof nome);
  snprintf(l, sizeof l, i18n(q->agora ? "%s está assistindo" : q->terminou && q->gostou ? "%s terminou e gostou" : q->terminou ? "%s terminou" : "%s assistiu"), nome);
  w = cbTextoLarg(TXT_CB_19M, l) + 80.0f;
  gfx_cor((GfxRect){ CR_XD(1792.0f) - w, CR_TP(220.0f), w, 52.0f }, 0.5f, GFX_TOK_RGB(NV_C_CORRIDA_C_08090A), 0.65f * a);
  cbCorAmigo(nome, CR_XD(1792.0f) - w + 28.0f, CR_TP(246.0f), 34.0f, a);
  cbTexto(TXT_CB_19M, l, NV_C_GLASS_FG, CR_XD(1792.0f) - w + 56.0f, CR_TP(234.0f), a);
}

// ---- Progresso ---------------------------------------------------------------
// `fora` and `foraMin`: of `n` and `min`, what has not aired (cbProgFora).
typedef struct { int temp, n, vistos, min, minVisto, parcial, fora, foraMin; } CrLinha;
static int cbCorLinhas(CrLinha *l, int max, int *atualT) {
  const CatItem *ci = cat_item(idx);
  int i, k, q = 0, n = cat_n_episodios(idx);
  long long agora = (long long)time(NULL) * 1000LL;
  const CatEp *futuro = cbProgFuturo(agora);
  *atualT = 0;
  for (i = 0; i < n; i++) {
    const CatEp *e = cat_episodio(idx, i);
    int m, pct;
    if (!e || e->temporada <= 0) continue;
    for (k = 0; k < q && l[k].temp != e->temporada; k++) {}
    if (k == q) { if (q >= max) continue; memset(&l[q], 0, sizeof l[q]); l[q++].temp = e->temporada; }
    m = minutosDe(e->duracao);
    pct = cbEpPct(e);
    l[k].n++; l[k].min += m;
    if (cbProgFora(e, futuro, agora)) { l[k].fora++; l[k].foraMin += m; }
    if (cbEpVisto(e)) { l[k].vistos++; l[k].minVisto += m; }
    else if (pct > 0) { l[k].minVisto += m * pct / 100; l[k].parcial = pct; }
    if (ci && ci->temporada == e->temporada && ci->episodio == e->episodio) *atualT = k;
  }
  return q;
}
// The whole show, from its seasons: only what counts (without `fora`).
static CrLinha cbCorSoma(const CrLinha *l, int nl) {
  CrLinha s = {0};
  for (int k = 0; k < nl; k++) {
    s.n += l[k].n - l[k].fora; s.min += l[k].min - l[k].foraMin;
    s.vistos += l[k].vistos; s.minVisto += l[k].minVisto;
    if (l[k].parcial) s.parcial = l[k].parcial;
  }
  return s;
}
static int cbCorPct(const CrLinha *s) {
  int falta = s->n - s->vistos, comecou = s->vistos > 0 || s->parcial > 0;
  return s->min > 0 ? cbProgPct(s->minVisto, s->min, falta, comecou) : cbProgPct(s->vistos, s->n, falta, comecou);
}
static void cbCorHoras(int min, char *dst, size_t n) {
  if (min >= 60) snprintf(dst, n, "%d h %02d", min / 60, min % 60);
  else snprintf(dst, n, i18n("%d min"), min);
}

static void cbCorProg(float a) {
  static char donoB;
  static CrLinha ln[CAT_TEMP_MAX];
  const CatItem *ci = cat_item(idx);
  AmigosTitulo am;
  int temAm, sel, i, k, botoes = cbZona == CR_BOTOES, falta = 0, nl = 0, atualT = 0, neps = 0, nvis = 0, total = 0, visto = 0;
  float ar, ag, ab, frac;
  CrLinha soma = {0};
  char l[220], d1[32], num[16];
  if (!ci || crN < 1) return;
  memset(&am, 0, sizeof am);
  temAm = ci->imdb[0] && amigostitulo_obter(ci->imdb, &am);
  if (cbCorSel >= crN) cbCorSel = -1;
  sel = cbCorSel < 0 ? crAtual : cbCorSel;
  if (cbRelogio < 0.02f) { cbCorPos = (float)sel; cbCorPosV = 0.0f; }
  ajustes_acento(&ar, &ag, &ab);
  cbCorTitulo(i18n("Progresso"), CR_TP(128.0f), a);

  if (crSerie) {
    nl = cbCorLinhas(ln, CAT_TEMP_MAX, &atualT);
    soma = cbCorSoma(ln, nl);
    total = soma.min; visto = soma.minVisto; neps = soma.n; nvis = soma.vistos;
    falta = total - visto;
    frac = total > 0 ? (float)visto / (float)total : neps ? (float)nvis / (float)neps : 0.0f;
  } else {
    falta = (int)((crDur - crPos) / 60.0 + 0.5);
    frac = crDur > 0 ? (float)(crPos / crDur) : 0.0f;
  }

  // Com mais temporadas do que as tres linhas, a altura que sobra vira linhas; senao
  // a cena mantem a proporcao dela (a largura e a mesma em pixels da tela).
  const int filas = 3 + (crSerie && nl > 3 ? (int)(CR_FOLGA / 96.0f) : 0);
  const GfxRect H = { CR_X, CR_TP(188.0f), CR_LARG, fminf(520.0f + CR_FOLGA - 96.0f * (float)(filas - 3), ANC(520.0f)) };
  const float yB = CB_Y(748.0f) - 96.0f * (float)(filas - 3), dH = H.y + H.h - 708.0f;   // o que esta no pe do cartao desce com ele
  // O cartao: a cena em foco, o que falta e o anel.
  // Mesma chegada de cbRetrato. A sombra precisa saber se a arte ja cobre o miolo.
  const char *url = crCena[sel].img;
  GLuint tex = url[0] && !tex_falhou(url) ? tex_obter(url) : 0;
  float chega = url[0] ? arteChega(url, tex != 0) : 0.0f;
  gfx_sombra_sob_arte(H, 32.0f, 0, 16, 36, movfoco_cor(0, 0, 0, 0.45f * a), tex ? a * chega : 0);
  if (!tex || chega < 1.0f) cbPlaca(H, 32.0f, tex ? a * focoPassoA(0, chega) : a);
  if (tex) gfx_arte_cover_pb(H, tex, tex_aspecto(url), 32.0f, 0, 0.0f, a * chega);
  cbCorVeu(H, 32.0f, a);
  if (crSerie) snprintf(l, sizeof l, i18n("T%d:E%d"), crCena[sel].t, crCena[sel].e);
  else if (crPartes) snprintf(l, sizeof l, "%s", sel == crAtual ? i18n("Você parou aqui") : "");
  else snprintf(l, sizeof l, i18n("Capítulo %d de %d"), sel + 1, crN);
  { double resto = sel == crAtual ? (crSerie ? crCena[sel].fim : crPartes ? crDur : crCena[sel].fim) - crPos : crCena[sel].fim - crCena[sel].ini;
    if (crPartes) l[0] = 0, snprintf(l, sizeof l, "%s", sel == crAtual ? i18n("Você parou aqui") : "");
    if (crPartes && sel == crAtual) resto = -1;   // o que falta ja esta ao lado do anel
    if (resto >= 0) {
    cbDuracao((int)(resto / 60.0 + 0.5), d1, sizeof d1);
    if (sel == crAtual) { char f[64]; snprintf(f, sizeof f, i18n("faltam %s"), d1);
      snprintf(l + strlen(l), sizeof l - strlen(l), "%s%s", l[0] ? " \xc2\xb7 " : "", f); }
    else snprintf(l + strlen(l), sizeof l - strlen(l), "%s%s", l[0] ? " \xc2\xb7 " : "", d1); } }
  cbCorCorta(TXT_CB_22B, l, cbCorTomCor(0), CR_XE(152.0f), 492.0f + dH, 800.0f, a);
  cbCorCorta(TXT_CB_52B, crCena[sel].nome, NV_C_GLASS_FG, CR_XE(150.0f), 524.0f + dH, 900.0f, a);
  { const char *r0 = sel == crAtual ? i18n("Continuar") : i18n("Assistir daqui"), *r1 = i18n("Do início");
    float x = CR_XE(152.0f);
    x += bt(x, 616.0f + dH, BT_ACAO, "aj_play", r0, NULL, 0, NULL, foco_vivo(&donoB, 0, botoes && cbCorBot == 0), BT_PAGINA, a) + 12.0f;
    bt(x, 616.0f + dH, BT_ACAO, NULL, r1, NULL, 0, NULL, foco_vivo(&donoB, 1, botoes && cbCorBot == 1), BT_PAGINA, a); }
  snprintf(num, sizeof num, "%d%%", crSerie ? cbCorPct(&soma) : (int)(frac * 100.0f + 0.5f));
  cbCorAnel(CR_XD(1688.0f), 584.0f + dH, frac, num, i18n("visto"), a);
  if (!crSerie || total > 0) {
    time_t fim = time(NULL) + (time_t)falta * 60;
    struct tm tmf;
    cbCorHoras(falta, d1, sizeof d1);
    cbCorDir(TXT_CB_40B, d1, NV_C_GLASS_FG, CR_XD(1572.0f), 538.0f + dH, a);
    cbCorDir(TXT_CB_19M, i18n(crSerie ? "para acabar a série" : "para acabar"), NV_C_GLASS_FG_66, CR_XD(1572.0f), 590.0f + dH, a);
    if (crSerie) snprintf(l, sizeof l, i18n("%d episódios"), neps - nvis);
    else { char h[16]; localtime_r(&fim, &tmf); strftime(h, sizeof h, "%H:%M", &tmf); snprintf(l, sizeof l, i18n("termina às %s"), h); }
    cbCorDir(TXT_CB_19M, l, NV_C_GLASS_FG_62, CR_XD(1572.0f), 620.0f + dH, a);
  }
  if (temAm) cbCorPilulaAmigo(&am, a);

  if (crSerie) {
    // Uma linha por temporada, um traco por episodio; `filas` linhas em volta da atual.
    int ini = atualT > 1 ? atualT - 1 : 0, maxn = 10, fila;
    float sw, gap = 8.0f, larg = 1340.0f + CR_LARG - 1728.0f;
    if (ini > nl - filas) ini = nl > filas ? nl - filas : 0;
    for (k = ini; k < nl && k < ini + filas; k++) if (ln[k].n > maxn) maxn = ln[k].n;
    if (maxn > 1) {
      gap = (larg - (float)maxn) / (float)(maxn - 1);
      if (gap > 8.0f) gap = 8.0f;
      if (gap < 0.0f) gap = 0.0f;
    }
    sw = (larg - (float)(maxn - 1) * gap) / (float)maxn;
    for (fila = 0, k = ini; k < nl && fila < filas; k++, fila++) {
      float y = yB + (float)fila * 96.0f, cy = y + 36.0f;
      int q = 0, f, neT = cat_n_episodios(idx);
      snprintf(l, sizeof l, i18n("Temporada %d"), ln[k].temp);
      cbTexto(TXT_CB_24B, l, NV_C_GLASS_FG, CR_X, y + 10.0f, a);
      if (ln[k].vistos >= ln[k].n) snprintf(l, sizeof l, "%s", i18n("completa"));
      else snprintf(l, sizeof l, i18n("%d de %d"), ln[k].vistos, ln[k].n);
      cbTexto(TXT_CB_19M, l, NV_C_GLASS_FG_62, CR_X, y + 46.0f, a);
      for (i = 0; i < neT; i++) {
        const CatEp *e = cat_episodio(idx, i);
        float x, pct;
        int marcado;
        if (!e || e->temporada != ln[k].temp) continue;
        x = CR_XE(330.0f) + (float)q * (sw + gap);
        marcado = sel < crN && crCena[sel].t == e->temporada && crCena[sel].e == e->episodio;
        pct = cbEpVisto(e) ? 1.0f : (float)cbEpPct(e) / 100.0f;
        gfx_cor((GfxRect){ x, cy - 6.0f, sw, 12.0f }, 0.5f, 1, 1, 1, 0.14f * a);
        if (pct > 0.0f) gfx_cor((GfxRect){ x, cy - 6.0f, fmaxf(12.0f, sw * pct), 12.0f }, 0.5f, ar, ag, ab, a);
        if (marcado) gfx_cor((GfxRect){ x + sw * (pct < 1.0f ? pct : 0.5f) - 12.0f, cy - 12.0f, 24.0f, 24.0f }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), a);
        if (maxn <= 24) { snprintf(num, sizeof num, "%d", e->episodio);
          cbCorMeio(TXT_CB_18S, num, marcado ? NV_C_GLASS_FG : NV_C_GLASS_FG_62, x + sw * 0.5f, cy + 16.0f, a); }
        for (f = 0; temAm && f < am.n; f++)
          if (am.a[f].temporada == e->temporada && am.a[f].episodio == e->episodio && !am.a[f].terminou) {
            char nome[48];
            amigostitulo_primeiro_nome(am.a[f].nome, nome, sizeof nome);
            cbCorAmigo(nome, x + sw * 0.7f, cy, 30.0f, a);
            cbTexto(TXT_CB_18S, nome, NV_C_GLASS_FG, x + sw * 0.7f + 22.0f, cy - 36.0f, a);
            break;
          }
        q++;
      }
      if (ln[k].min > 0) { cbCorHoras(ln[k].min, d1, sizeof d1); cbCorDir(TXT_CB_19M, d1, NV_C_GLASS_FG_62, CR_DIR, cy - 12.0f, a); }
    }
  } else if (!crPartes) {
    // Capitulos do mesmo tamanho, quatro por vez.
    float pos = cbCorMola(&cbCorPos, &cbCorPosV, (float)sel), desl;
    float alvo = anim_clamp(pos - 1.0f, 0.0f, crN > 4 ? (float)(crN - 4) : 0.0f);
    desl = alvo * 438.0f;
    for (i = 0; i < crN; i++) {
      float x = CR_X + (float)i * 438.0f - desl, f = i == sel && !botoes ? 1.0f : 0.0f, av = a, cheio;
      GfxRect r = { x, CB_Y(748.0f), 414.0f, 176.0f };
      int cur = i == sel;
      if (x > NV_TELA_W || x + r.w < 0.0f) continue;
      if (x < CR_X) av *= anim_clamp(1.0f - (CR_X - x) / 200.0f, 0.0f, 1.0f);
      if (cur) r = (GfxRect){ x - 8.0f, CB_Y(740.0f), 430.0f, 192.0f };
      if (f > 0) { gfx_sombra_caixa(r, 22.0f, 0, 16, 36, movfoco_cor(0, 0, 0, 0.55f * av)); }
      cbRetrato(crCena[i].img, r, 22.0f, av);
      if (!cur && i > crAtual) gfx_cor(r, 22.0f / r.h, 0, 0, 0, 0.45f * av);
      if (f > 0) gfx_anel(r, 22.0f / r.h, 3.0f, GFX_TOK_RGB(NV_C_GLASS_FG), av);
      cheio = i < crAtual ? 1.0f : i == crAtual && crCena[i].fim > crCena[i].ini
            ? anim_clamp((float)((crPos - crCena[i].ini) / (crCena[i].fim - crCena[i].ini)), 0.0f, 1.0f) : 0.0f;
      gfx_cor((GfxRect){ x, CB_Y(952.0f), 414.0f, 4.0f }, 0.5f, 1, 1, 1, 0.16f * av);
      if (cheio > 0.0f) gfx_cor((GfxRect){ x, CB_Y(952.0f), 414.0f * cheio, 4.0f }, 0.5f, ar, ag, ab, av);
      cbCorCorta(cur ? TXT_CB_22B : TXT_CB_22M, crCena[i].nome, cur ? NV_C_GLASS_FG : NV_C_GLASS_FG_62, x, CB_Y(972.0f), 250.0f, av);
      snprintf(l, sizeof l, "%d \xe2\x80\x93 %d min", (int)(crCena[i].ini / 60.0), (int)(crCena[i].fim / 60.0));
      cbCorDir(TXT_CB_18S, l, NV_C_GLASS_FG_62, x + 414.0f, CB_Y(976.0f), av);
    }
  } else {
    // Sem capitulos: a fita do filme, o ponto onde parou e a barra do tempo.
    const GfxRect F = { CR_X, CB_Y(740.0f), CR_LARG, 212.0f };
    const float x0 = CR_XE(112.0f);
    const int furos = 48 + (int)((CR_LARG - 1728.0f) / 36.0f);
    float W = CR_LARG - 32.0f, px = x0 + W * frac;
    gfx_sombra_caixa(F, 22.0f, 0, 16, 36, movfoco_cor(0, 0, 0, 0.45f * a));
    gfx_cor(F, 22.0f / F.h, GFX_TOK_RGB(NV_C_CORRIDA_C_07080A), 0.95f * a);
    for (i = 0; i < furos; i++) {
      gfx_cor((GfxRect){ x0 + (float)i * 36.0f, CB_Y(752.0f), 18.0f, 12.0f }, 0.25f, 1, 1, 1, 0.15f * a);
      gfx_cor((GfxRect){ x0 + (float)i * 36.0f, CB_Y(928.0f), 18.0f, 12.0f }, 0.25f, 1, 1, 1, 0.15f * a);
    }
    for (i = 0; i < crN; i++) {
      float x = x0 + W * (float)(crCena[i].ini / crDur), w = W * (float)((crCena[i].fim - crCena[i].ini) / crDur) - 6.0f;
      GfxRect r = { x, CB_Y(776.0f), w, 140.0f };
      cbRetrato(crCena[i].img, r, 8.0f, a);
      if (i != sel) gfx_cor(r, 8.0f / r.h, 0, 0, 0, (i < crAtual ? 0.22f : 0.66f) * a);
      else if (!botoes) gfx_anel(r, 8.0f / r.h, 3.0f, GFX_TOK_RGB(NV_C_GLASS_FG), a);
    }
    gfx_cor((GfxRect){ px - 1.5f, CB_Y(768.0f), 3.0f, 156.0f }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), a);
    gfx_cor((GfxRect){ x0, CB_Y(972.0f), W, 4.0f }, 0.5f, 1, 1, 1, 0.16f * a);
    gfx_cor((GfxRect){ x0, CB_Y(972.0f), W * frac, 4.0f }, 0.5f, ar, ag, ab, a);
    gfx_cor((GfxRect){ px - 9.0f, CB_Y(965.0f), 18.0f, 18.0f }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), a);
    cbTexto(TXT_CB_18S, i18n("Início"), NV_C_GLASS_FG_62, x0, CB_Y(992.0f), a);
    cbDuracao((int)(crDur / 60.0 + 0.5), d1, sizeof d1);
    cbCorDir(TXT_CB_18S, d1, NV_C_GLASS_FG_62, CR_XD(1808.0f), CB_Y(992.0f), a);
  }
}

// ---- Sobre + Elenco ------------------------------------------------------------
#define CB_COR_ROSTO    208.0f
#define CB_COR_PASSO    253.0f
#define CB_COR_VISIVEIS 7
typedef struct { char nome[80], foto[160], funcao[48]; const char *ico; long id; } CrCredito;
static int cbCorCreditoDe(CrCredito *c, int n, int grupo, const char *funcao, const char *ico) {
  EquipePessoa p;
  int i, k;
  for (i = 0; i < equipe_n(grupo) && n < 3; i++) {
    if (!equipe_pessoa(grupo, i, &p)) continue;
    for (k = 0; k < n && c[k].id != p.id; k++) {}
    if (k < n) {
      if (grupo == EQ_ROTEIRO && !strcmp(c[k].ico, "aj_clapperboard")) snprintf(c[k].funcao, sizeof c[k].funcao, "%s", i18n("Direção e roteiro"));
      continue;
    }
    snprintf(c[n].nome, sizeof c[n].nome, "%s", p.nome);
    snprintf(c[n].foto, sizeof c[n].foto, "%s", p.foto);
    snprintf(c[n].funcao, sizeof c[n].funcao, "%s", i18n(funcao));
    c[n].ico = ico; c[n].id = p.id;
    return n + 1;
  }
  return n;
}
static int cbCorCreditos(CrCredito *c) {
  int n = 0, i;
  memset(c, 0, 3 * sizeof *c);
  if (ehSerie()) {
    const CatItem *ci = cat_item(idx);
    static char criador[192], periodo[24];
    if (ci) extras_ficha_creditos(ci->imdb, criador, sizeof criador, periodo, sizeof periodo);
    if (criador[0]) { snprintf(c[0].nome, sizeof c[0].nome, "%s", criador); snprintf(c[0].funcao, sizeof c[0].funcao, "%s", i18n("Criação")); c[0].ico = "aj_pencil-line"; c[0].id = -1; n = 1; }
  }
  n = cbCorCreditoDe(c, n, EQ_DIRECAO, "Direção", "aj_clapperboard");
  // Quem dirige e escreve aparece uma vez so; o proximo roteirista ocupa a vaga.
  n = cbCorCreditoDe(c, n, EQ_ROTEIRO, "Roteiro", "aj_pencil-line");
  n = cbCorCreditoDe(c, n, EQ_MUSICA, "Música", "aj_music");
  if (!n) {   // a equipe ainda nao chegou: os nomes da ficha, sem foto
    const char *v[3] = { extras_ficha_direcao(), extras_ficha_roteiro(), extras_ficha_musica() };
    static const char *R[3] = { "Direção", "Roteiro", "Música" }, *I[3] = { "aj_clapperboard", "aj_pencil-line", "aj_music" };
    for (i = 0; i < 3; i++) if (v[i] && v[i][0]) { snprintf(c[n].nome, sizeof c[n].nome, "%s", v[i]); snprintf(c[n].funcao, sizeof c[n].funcao, "%s", i18n(R[i])); c[n].ico = I[i]; n++; }
  }
  return n;
}
static void cbCorDado(float *x, float y, const char *ico, const char *txt, float a) {
  float cr, cg, cb;
  if (!txt[0]) return;
  cbCorTom(0, &cr, &cg, &cb);
  gfx_icone((GfxRect){ *x, y + 6.0f, 20.0f, 20.0f }, ico, cr, cg, cb, a);
  *x += 28.0f;
  *x += cbTexto(TXT_CB_20M, txt, NV_C_GLASS_FG_88, *x, y + 3.0f, a) + 24.0f;
}
static void cbCorSobre(float a) {
  static char donoElenco;
  const CatItem *ci = cat_item(idx);
  const char *sin = sinopseDe(idx), *frase = extras_ficha_frase();
  CrCredito cred[3];
  int n, i, nc;
  float desl, x = CR_X, yD = CR_TP(428.0f);
  if (!ci) return;
  n = ci->nElenco;
  equipe_pedir(ci);
  cbCorTitulo(i18n("Sobre"), CR_TP(128.0f), a);
  if (frase && frase[0]) txt_cabe_bruta(TXT_CB_52B, frase, GFX_TOK_BYTES(NV_C_GLASS_FG), CR_X - 2.0f, CR_TP(194.0f), 1150.0f, 0.6f, a);
  if (sin && sin[0]) {
    // Mais linhas quando a altura deixa; os dados descem com o texto que passar de tres.
    float h = txt_bloco_corta_bruto(TXT_CB_24R, sin, GFX_TOK_BYTES(NV_C_GLASS_FG_88), CR_X, CR_TP(frase && frase[0] ? 284.0f : 196.0f),
                          936.0f, 39.0f, a * GFX_TOK_A(NV_C_GLASS_FG_88), 3 + (int)(CR_FOLGA / 39.0f));
    if (CR_FOLGA >= 39.0f) yD += fmaxf(0.0f, h - 117.0f);
  }
  // Classificacao, ano, duracao e generos numa linha.
  { const char *cert = classificacaoDe(ci), *g = generoDe(idx), *pt;
    char ano[32], dur[64], d[32] = "", gen[160];
    if (cert[0]) {
      float w = fmaxf(32.0f, cbTextoLarg(TXT_CB_18S, cert) + 14.0f);
      gfx_cor((GfxRect){ x, yD, w, 32.0f }, 0.22f, GFX_TOK_RGB(NV_C_CORRIDA_C_F58221), a);
      cbCorMeio(TXT_CB_18S, cert, NV_C_GLASS_FG, x + w * 0.5f, yD + 5.0f, a);
      x += w + 24.0f;
    }
    partirMeta(fichaDe(idx), ano, sizeof ano, dur, sizeof dur);
    cbCorDado(&x, yD, "aj_calendar", ano, a);
    if (!ehSerie() && filmeMinTotal() > 0) duracaoEspacada(filmeMinTotal(), d, sizeof d);
    cbCorDado(&x, yD, "aj_timer", d, a);
    snprintf(gen, sizeof gen, "%s", g ? g : "");
    { char *p = gen;
      int q = 0;
      if ((!strncmp(p, "Filme", 5) || !strncmp(p, "Movie", 5) || !strncmp(p, "Programa de TV", 14) ||
           !strncmp(p, i18n("Filme"), strlen(i18n("Filme"))) || !strncmp(p, i18n("Programa de TV"), strlen(i18n("Programa de TV")))) && (pt = strstr(p, "\xc2\xb7")))
        p = (char *)pt + 2;
      while (*p && q < 3) {
        char *f = strstr(p, "\xc2\xb7"), *v = strchr(p, ','), *fim;
        fim = f && (!v || f < v) ? f : v;
        if (fim) { *fim = 0; fim += fim == f ? 2 : 1; }
        while (*p == ' ') p++;
        { size_t len = strlen(p); while (len && p[len - 1] == ' ') p[--len] = 0; }
        if (*p) { float w = cbTextoLarg(TXT_CB_18S, p) + 28.0f;
          if (x + w > CR_XE(1180.0f)) break;
          gfx_cor((GfxRect){ x, yD, w, 32.0f }, 0.5f, 1, 1, 1, 0.09f * a);
          cbTexto(TXT_CB_18S, p, NV_C_GLASS_FG, x + 14.0f, yD + 5.0f, a);
          x += w + 8.0f; q++; }
        if (!fim) break;
        p = fim;
      } } }
  // Os creditos com foto, a direita.
  nc = cbCorCreditos(cred);
  for (i = 0; i < nc; i++) {
    GfxRect r = { CR_XD(1365.0f), CR_TP(204.0f) + (float)i * 92.0f, 72.0f, 72.0f };
    float cr, cg, cb;
    cbCorTom(0, &cr, &cg, &cb);
    cbRetrato(cred[i].foto, r, 36.0f, a);
    if (!cred[i].foto[0]) gfx_icone((GfxRect){ r.x + 20.0f, r.y + 20.0f, 32.0f, 32.0f }, "aj_user", GFX_TOK_RGB(NV_C_GLASS_FG), 0.5f * a);
    gfx_cor((GfxRect){ r.x + 45.0f, r.y + 43.0f, 36.0f, 36.0f }, 0.5f, GFX_TOK_RGB(NV_C_CORRIDA_C_1A0D0A), a);
    gfx_cor((GfxRect){ r.x + 48.0f, r.y + 46.0f, 30.0f, 30.0f }, 0.5f, cr, cg, cb, a);
    gfx_icone((GfxRect){ r.x + 55.0f, r.y + 53.0f, 16.0f, 16.0f }, cred[i].ico, GFX_TOK_RGB(NV_C_CORRIDA_C_1A0D0A), a);
    cbCorCorta(TXT_CB_26B, cred[i].nome, NV_C_GLASS_FG, CR_XD(1461.0f), r.y + 10.0f, 363.0f, a);
    cbCorCorta(TXT_CB_19M, cred[i].funcao, NV_C_GLASS_FG_62, CR_XD(1461.0f), r.y + 44.0f, 363.0f, a);
  }
  if (n < 1) return;
  if (cbElFoco >= n) cbElFoco = n - 1;
  cbCorMola(&cbElPos, &cbElPosV, (float)cbElFoco);
  desl = fmaxf(0.0f, cbElPos - cbCorCabe(CB_COR_VISIVEIS - 1, CB_COR_ROSTO, CB_COR_PASSO)) * CB_COR_PASSO;
  gfx_cor((GfxRect){ CR_X, CB_Y(516.0f), CR_LARG, 1.0f }, 0.0f, 1, 1, 1, 0.08f * a);
  cbCorTitulo(i18n("Elenco"), CB_Y(564.0f), a);
  for (i = 0; i < n; i++) {
    GfxRect r = { CR_X + (float)i * CB_COR_PASSO - desl, CB_Y(640.0f), CB_COR_ROSTO, CB_COR_ROSTO };
    float cx = r.x + r.w * 0.5f, f = foco_vivo(&donoElenco, i, i == cbElFoco && cbZona != CR_VERFILMO), av = a;
    char p[64];
    BtAntes ant;
    if (r.x > NV_TELA_W || r.x + r.w < 0.0f) continue;
    if (r.x < CR_X) av *= anim_clamp(1.0f - (CR_X - r.x) / 120.0f, 0.0f, 1.0f);
    ant = bt_ergue(r, r.w * 0.5f, f, MOVF_FOCO_ROSTO, av);
    cbRetrato(ci->elenco[i].foto, r, r.w * 0.5f, av);
    if (!ci->elenco[i].foto[0]) gfx_icone((GfxRect){ cx - 40.0f, r.y + 64.0f, 80.0f, 80.0f }, "aj_user", GFX_TOK_RGB(NV_C_GLASS_FG), 0.5f * av);
    bt_fim(ant);
    cbLiMeio(TXT_CB_24B, ci->elenco[i].nome, cx, CB_Y(852.0f), CB_COR_PASSO - 14.0f, 0.9f + 0.1f * f, av);
    cbPapel(ci->elenco[i].papel, p, sizeof p);
    cbLiMeio(TXT_CB_20M, p, cx, CB_Y(893.0f), CB_COR_PASSO - 14.0f, 0.6f + 0.22f * f, av);
  }
  { static char dono;
    cbCorBotao(CR_X, CB_Y(952.0f), NULL, i18n("Ver filmografia"), foco_vivo(&dono, 0, cbZona == CR_VERFILMO), a); }
}

// ---- Colecao sem trailers: a saga -----------------------------------------------
static void cbCorSaga(float a) {
  static char dono, donoV;
  int n = extras_n_colecao(), atual = parteAtualColecao(), i, min = 0, soma = 0, q = 0, a0 = 9999, a1 = 0;
  const GfxRect H = { CR_X, CR_TP(188.0f), CR_LARG, ANC(396.0f) };   // a imagem mantem a proporcao
  const float dH = H.y + H.h - 584.0f;
  const char *fundo = extras_colecao_fundo(), *sin = extras_colecao_sinopse();
  char v[4][32];
  static const char *ROT[4] = { "filmes", "no cinema", "de saga", "média TMDB" };
  float desl, passo, x0, cr, cg, cb;
  if (!cbCorColIni) { cbCorColIni = 1; if (atual >= 0 && !cbColFoco) cbColFoco = atual; cbColPos = (float)cbColFoco; }
  if (cbColFoco > n) cbColFoco = n;
  cbCorMola(&cbColPos, &cbColPosV, (float)cbColFoco);
  cbCorTom(0, &cr, &cg, &cb);
  for (i = 0; i < n; i++) {
    int ano = extras_colecao_ano(i) ? atoi(extras_colecao_ano(i)) : 0;
    if (ano > 0) { if (ano < a0) a0 = ano; if (ano > a1) a1 = ano; }
    min += extras_colecao_min(i);
    if (extras_colecao_nota(i) > 0) { soma += extras_colecao_nota(i); q++; }
  }
  cbCorTitulo(i18n("Coleção"), CR_TP(128.0f), a);
  gfx_sombra_caixa(H, 32.0f, 0, 16, 36, movfoco_cor(0, 0, 0, 0.45f * a));
  cbRetrato(fundo && fundo[0] ? fundo : arteDe(idx), H, 32.0f, a);
  cbCorVeu(H, 32.0f, a);
  cbCorCorta(TXT_CB_52B, extras_colecao_nome(), NV_C_GLASS_FG, CR_XE(150.0f), 232.0f + dH, 1000.0f, a);
  if (sin && sin[0]) txt_bloco_corta_bruto(TXT_CB_22R, sin, GFX_TOK_BYTES(NV_C_GLASS_FG_88), CR_XE(152.0f), 316.0f + dH, 760.0f, 32.0f, a * GFX_TOK_A(NV_C_GLASS_FG_88), 2);
  snprintf(v[0], sizeof v[0], "%d", n);
  if (a1 > 0) snprintf(v[1], sizeof v[1], a0 == a1 ? "%d" : "%d\xe2\x80\x93%d", a0, a1); else v[1][0] = 0;
  if (min > 0) cbCorHoras(min, v[2], sizeof v[2]); else v[2][0] = 0;
  if (q) badge_nota_texto(v[3], sizeof v[3], soma / q); else v[3][0] = 0;
  { float x = CR_XE(152.0f);
    for (i = 0; i < 4; i++) {
      float w;
      if (!v[i][0]) continue;
      cbTexto(TXT_CB_32B, v[i], NV_C_GLASS_FG, x, 416.0f + dH, a);
      cbTexto(TXT_CB_19M, i18n(ROT[i]), NV_C_GLASS_FG_62, x, 460.0f + dH, a);
      w = fmaxf(cbTextoLarg(TXT_CB_32B, v[i]), cbTextoLarg(TXT_CB_19M, i18n(ROT[i])));
      x += w + 64.0f;
    } }
  cbCorBotao(CR_XE(152.0f), 506.0f + dH, "aj_layout-grid", i18n("Ver coleção"), foco_vivo(&donoV, 0, cbZona == CR_POSTERS && cbColFoco == n), a);
  if (atual >= 0 && n > 0) {
    char t[24];
    snprintf(t, sizeof t, i18n("%d de %d"), atual + 1, n);
    cbCorAnel(CR_XD(1680.0f), 470.0f + dH, (float)(atual + 1) / (float)n, t, i18n("Parte"), a);
  }
  // Todos em ordem; ate oito na tela, depois a fileira anda.
  passo = n <= 3 ? 584.0f : n <= 8 ? (CR_LARG - 198.0f) / (float)(n - 1) : 219.0f;
  x0 = CR_X;
  desl = n > 8 ? anim_clamp(cbColPos - 3.0f, 0.0f, (float)(n - 8)) * passo : 0.0f;
  for (i = 0; i < n; i++) {
    float x = x0 + (float)i * passo - desl, f = foco_vivo(&dono, i, cbZona == CR_POSTERS && i == cbColFoco), av = a;
    GfxRect r = { x, CB_Y(630.0f), 198.0f, 297.0f };
    const char *ano = extras_colecao_ano(i);
    char l[96], nt[16];
    if (x > NV_TELA_W || x + r.w < 0.0f) continue;
    if (x < CR_X) av *= anim_clamp(1.0f - (CR_X - x) / 120.0f, 0.0f, 1.0f);
    cbCorFoto(extras_colecao_poster(i), r, 16.0f, f, av);
    if (i == atual) gfx_anel_fora(r, 16.0f / r.h, 4.0f, 3.0f, cr, cg, cb, av);
    if (n <= 3) {
      cbTexto(TXT_CB_19M, i == atual ? i18n("Você está aqui") : "", cbRgb((float[]){ cr, cg, cb }, 1.0f), x + 230.0f, CB_Y(714.0f), av);
      txt_bloco_corta_bruto(TXT_CB_26B, extras_colecao_titulo(i), GFX_TOK_BYTES(NV_C_GLASS_FG), x + 230.0f, CB_Y(744.0f), 320.0f, 32.0f, av, 2);
      if (extras_colecao_min(i) > 0) { char d[32]; cbDuracao(extras_colecao_min(i), d, sizeof d); snprintf(l, sizeof l, "%s \xc2\xb7 %s", ano ? ano : "", d); }
      else snprintf(l, sizeof l, "%s", ano ? ano : "");
      cbTexto(TXT_CB_20M, l, NV_C_GLASS_FG_62, x + 230.0f, CB_Y(816.0f), av);
      if (extras_colecao_nota(i) > 0) { badge_nota_texto(nt, sizeof nt, extras_colecao_nota(i)); snprintf(l, sizeof l, "TMDB %s", nt); cbTexto(TXT_CB_20M, l, NV_C_GLASS_FG_62, x + 230.0f, CB_Y(848.0f), av); }
    } else {
      nt[0] = 0;
      if (extras_colecao_nota(i) > 0) badge_nota_texto(nt, sizeof nt, extras_colecao_nota(i));
      snprintf(l, sizeof l, "%s%s%s", ano ? ano : "", nt[0] ? " \xc2\xb7 " : "", nt);
      cbCorMeio(TXT_CB_20M, l, i == atual ? NV_C_GLASS_FG : NV_C_GLASS_FG_62, x + 99.0f, CB_Y(946.0f), av);
      if (i == atual) cbCorMeio(TXT_CB_19M, i18n("Você está aqui"), cbRgb((float[]){ cr, cg, cb }, 1.0f), x + 99.0f, CB_Y(984.0f), av);
    }
  }
}
