// PR 13b · Biblioteca TV: fundo em 3 modos (Preto / Arte do foco / Cor de destaque),
// Coleções em Pilha (prancha 4b42f095) e Listas em linha + prévia (prancha 55d26942).

static unsigned bibFundo(void);

static void bibGradeFundoTv(Uint32 agora) {
  (void)agora;
  if (ajustes_bib_fundo() == 1) {
    fundo_ajustes();
    return;
  }
  gfx_cor((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.0f, GFX_TOK_RGB(bibFundo()), 1.0f);
}

// Cristal compacto usando o mesmo shader GFX_CRISTAL da Home (home.c:9646):
// 536x204, canto 24, gfx_cristal tingido pela arte principal + gfx_vidro_elevacao no foco,
// leque de até 3 capas 88x132 (-34px) à esquerda, título 24/700 + apoio 18 à direita.
static void bibCristalCartaoTv(GfxRect base, const char *titulo, const char *sub,
                               const char *fundoUrl, const char *const *urls, int nUrls, float f, float a) {
  float v = anim_clamp(f, 0.0f, 1.0f);
  float esc = bibReduzido() ? 1.0f : (1.0f + 0.04f * v);
  float rw = base.w * esc, rh = base.h * esc;
  GfxRect r = { base.x - (rw - base.w) * 0.5f, base.y - (rh - base.h) * 0.5f, rw, rh };
  float rp = 24.0f * esc;

  const char *paF = (fundoUrl && fundoUrl[0]) ? fundoUrl : (nUrls > 0 && urls[0] && urls[0][0] ? urls[0] : NULL);
  GLuint txF = paF ? tex_obter_larg(paF, 640.0f) : 0;
  if (v > 0.01f) gfx_vidro_elevacao(r, v, a);
  if (txF) {
    gfx_cristal(r, txF, tex_aspecto(paF), rp / r.h, v, 0.0f, 2.0f, 0.3f, 0.0f, a);
  } else {
    gfx_cor(r, rp / r.h, GFX_TOK_RGB(NV_C_HOME21_C_121316), 0.94f * a);
    gfx_anel(r, rp / r.h, 1.0f, 1.0f, 1.0f, 1.0f, (0.06f + 0.14f * v) * a);
  }

  float cw = 88.0f * esc, ch = 132.0f * esc, cy = r.y + (r.h - ch) * 0.5f;
  int n = nUrls > 3 ? 3 : nUrls;
  for (int j = n - 1; j >= 0; j--) {
    GfxRect cr = { r.x + (24.0f + (float)j * 54.0f) * esc, cy, cw, ch };
    if (!gfx_efeitos_minimos())
      gfx_sombra_caixa(cr, 8.0f * esc, 0.0f, 6.0f, 16.0f, (unsigned)(0.45f * a * 255.0f));
    GLuint tex = urls[j] && urls[j][0] ? tex_obter_larg(urls[j], 160.0f) : 0;
    if (tex) gfx_arte_cover(cr, tex, tex_aspecto(urls[j]), 8.0f * esc, 0, a);
    else bibCapaVazia(cr, 8.0f * esc, a);
  }
  if (n == 0) {
    GfxRect cr = { r.x + 24.0f * esc, cy, cw, ch };
    bibCapaVazia(cr, 8.0f * esc, a);
  }

  float fanW = n > 0 ? cw + (float)(n - 1) * 54.0f * esc : cw;
  float tx = r.x + 24.0f * esc + fanW + 24.0f * esc;
  float tw = fmaxf(120.0f, r.x + r.w - 24.0f * esc - tx);
  float ty = r.y + (r.h - (sub && sub[0] ? 64.0f : 32.0f)) * 0.5f;
  float used = txt_bloco_corta(TXT_VOD_24B, titulo ? titulo : "", GFX_TOK_BYTES(NV_C_GLASS_FG), tx, ty, tw, 30.0f, a, 2);
  if (sub && sub[0]) {
    TxtLinha sl = txt_linha_corta_bruta(TXT_VOD_18R, sub, GFX_TOK_BYTES(NV_C_GLASS_FG_88), 255, tw);
    txt_desenhar_alpha(sl, tx, ty + used + 6.0f, anim_mistura(0.72f, 0.94f, v) * a);
  }
}

static void bibColecaoCristalTv(int i, GfxRect r, float f, float a) {
  if (i < 0 || i >= nSagas) return;
  const BibSaga *s = &sagas[i];
  char capas[3][NV_ARTE_URL_MAX] = {{0}};
  char fundo[NV_ARTE_URL_MAX] = "";
  const char *urls[3] = { NULL, NULL, NULL };
  int n = 0;
  for (int j = 0; j < s->nCapas && n < 3; j++) {
    CatItem tmp;
    const CatItem *ci = itemFiltro(s->capa[j], &tmp);
    if (j == 0 && ci && ci->backdrop[0]) snprintf(fundo, sizeof fundo, "%s", ci->backdrop);
    const char *url = ci ? posterprov_card_addon(ci->origem, ci->imdb, ci->tmdb, ci->tipo, ci->poster) : NULL;
    if (url && url[0]) { snprintf(capas[n], sizeof capas[0], "%s", url); urls[n] = capas[n]; n++; }
  }
  char sub[64] = "";
  if (s->n > 0) snprintf(sub, sizeof sub, i18n(s->n == 1 ? "%d filme" : "%d filmes"), s->n);
  bibCristalCartaoTv(r, s->nome, sub, fundo[0] ? fundo : NULL, urls, n, f, a);
}

static void bibListaPilhaTv(const LstLista *l, GfxRect base, float f, float a) {
  if (!l) return;
  float esc = bibReduzido() ? 1.0f : (1.0f + FOCO_ZOOM * f);
  float cw = base.w * esc, ch = base.h * esc;
  GfxRect card = { base.x - (cw - base.w) * 0.5f, base.y - (ch - base.h) * 0.5f, cw, ch };
  float rp = ajustes_raio_poster_px() * esc;
  LstPrevia pv = { 0 };
  int temPv = lst_previa(l, &pv);
  const char *urls[3] = { NULL, NULL, NULL };
  int n = 0;
  for (int j = 0; j < 3; j++) {
    if (temPv && j < pv.n && pv.poster[j][0]) urls[n++] = pv.poster[j];
    else if (l->capas[j][0]) urls[n++] = l->capas[j];
  }
  if (n >= 3) {
    GfxRect c1 = { card.x + 14.0f * esc, card.y - 10.0f * esc, card.w, card.h };
    GLuint t1 = tex_obter_larg(urls[2], card.w);
    if (t1) gfx_arte_cover(c1, t1, tex_aspecto(urls[2]), rp, 0, a * 0.55f);
    else bibCapaVazia(c1, rp, a * 0.55f);
  }
  if (n >= 2) {
    GfxRect c2 = { card.x + 7.0f * esc, card.y - 5.0f * esc, card.w, card.h };
    GLuint t2 = tex_obter_larg(urls[1], card.w);
    if (t2) gfx_arte_cover(c2, t2, tex_aspecto(urls[1]), rp, 0, a * 0.75f);
    else bibCapaVazia(c2, rp, a * 0.75f);
  }
  if (f > 0.01f && !gfx_efeitos_minimos())
    gfx_sombra_caixa(card, rp, 0.0f, 24.0f, 50.0f, (unsigned)(0.70f * f * a * 255.0f));
  else if (!gfx_efeitos_minimos())
    gfx_sombra_caixa(card, rp, 0.0f, 10.0f, 24.0f, (unsigned)(0.55f * a * 255.0f));
  if (n >= 1) {
    GLuint t0 = tex_obter_larg(urls[0], card.w * 1.1f);
    if (t0) gfx_arte_cover(card, t0, tex_aspecto(urls[0]), rp, 0, a);
    else bibCapaVazia(card, rp, a);
  } else bibCapaVazia(card, rp, a);

  float ty = card.y + card.h + 12.0f;
  TxtEstilo te = f > 0.5f ? TXT_VOD_20B : TXT_VOD_20M;
  TxtLinha tl = txt_linha_corta_bruta(te, l->titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, card.w);
  txt_desenhar_alpha(tl, card.x, ty, a);
  if (l->itens >= 0) {
    char sub[64];
    snprintf(sub, sizeof sub, i18n(l->itens == 1 ? "%d título" : "%d títulos"), l->itens);
    TxtLinha sl = txt_linha_corta_bruta(TXT_VOD_18R, sub, GFX_TOK_BYTES(NV_C_GLASS_FG_66), 255, card.w);
    txt_desenhar_alpha(sl, card.x, ty + (float)tl.h + 4.0f, 0.72f * a);
  }
}

static void bibListaCristalTv(const LstLista *l, GfxRect r, float f, float a) {
  if (!l) return;
  LstPrevia pv = { 0 };
  int temPv = lst_previa(l, &pv);
  const char *urls[3] = { NULL, NULL, NULL };
  int n = 0;
  for (int j = 0; j < 3; j++) {
    if (temPv && j < pv.n && pv.poster[j][0]) urls[n++] = pv.poster[j];
    else if (l->capas[j][0]) urls[n++] = l->capas[j];
  }
  char sub[128] = "";
  const char *orig = rotuloOrigem(l->fonte == LST_SIMKL ? FONTE_SIMKL
                                  : l->fonte == LST_MDB ? FONTE_MDBLIST
                                  : l->fonte == LST_NUVIO ? FONTE_NUVIO : FONTE_TRAKT, 1);
  if (l->itens >= 0) {
    char cnt[48];
    snprintf(cnt, sizeof cnt, i18n(l->itens == 1 ? "%d título" : "%d títulos"), l->itens);
    snprintf(sub, sizeof sub, "%s · %s", orig, cnt);
  } else snprintf(sub, sizeof sub, "%s", orig);
  bibCristalCartaoTv(r, l->titulo, sub, NULL, urls, n, f, a);
}

// Coleções em Pilha (prancha 4b42f095): cartaz 208x312 com dois atrás (+7/-5 brilho 75% e +14/-10 brilho 55%).
// Nome 20 embaixo e contagem 17 embaixo do nome, sem placa sobre o cartaz. Foco 1,08.
static void bibColecaoPilhaTv(int i, GfxRect base, float f, float a) {
  if (i < 0 || i >= nSagas) return;
  const BibSaga *s = &sagas[i];
  float esc = bibReduzido() ? 1.0f : (1.0f + FOCO_ZOOM * f);
  float cw = base.w * esc, ch = base.h * esc;
  GfxRect card = { base.x - (cw - base.w) * 0.5f, base.y - (ch - base.h) * 0.5f, cw, ch };
  float rp = ajustes_raio_poster_px() * esc;
  char capas[3][NV_ARTE_URL_MAX] = {{0}};
  int n = 0;
  for (int j = 0; j < s->nCapas && n < 3; j++) {
    CatItem tmp;
    const CatItem *ci = itemFiltro(s->capa[j], &tmp);
    const char *url = ci ? posterprov_card_addon(ci->origem, ci->imdb, ci->tmdb, ci->tipo, ci->poster) : NULL;
    if (url && url[0]) snprintf(capas[n++], sizeof capas[0], "%s", url);
  }
  // Cartas de trás (pilha)
  if (s->id && n >= 3) {
    GfxRect c1 = { card.x + 14.0f * esc, card.y - 10.0f * esc, card.w, card.h };
    GLuint t1 = tex_obter_larg(capas[2], card.w);
    if (t1) gfx_arte_cover(c1, t1, tex_aspecto(capas[2]), rp, 0, a * 0.55f);
    else bibCapaVazia(c1, rp, a * 0.55f);
  }
  if (s->id && n >= 2) {
    GfxRect c2 = { card.x + 7.0f * esc, card.y - 5.0f * esc, card.w, card.h };
    GLuint t2 = tex_obter_larg(capas[1], card.w);
    if (t2) gfx_arte_cover(c2, t2, tex_aspecto(capas[1]), rp, 0, a * 0.75f);
    else bibCapaVazia(c2, rp, a * 0.75f);
  }
  // Carta da frente
  if (f > 0.01f && !gfx_efeitos_minimos())
    gfx_sombra_caixa(card, rp, 0.0f, 24.0f, 50.0f, (unsigned)(0.70f * f * a * 255.0f));
  else if (!gfx_efeitos_minimos())
    gfx_sombra_caixa(card, rp, 0.0f, 10.0f, 24.0f, (unsigned)(0.55f * a * 255.0f));
  if (n >= 1) {
    GLuint t0 = tex_obter_larg(capas[0], card.w * 1.1f);
    if (t0) gfx_arte_cover(card, t0, tex_aspecto(capas[0]), rp, 0, a);
    else bibCapaVazia(card, rp, a);
  } else bibCapaVazia(card, rp, a);

  // Nome 20 embaixo + contagem 17 embaixo do nome (sem placa sobre o cartaz)
  float ty = card.y + card.h + 12.0f;
  TxtEstilo te = f > 0.5f ? TXT_VOD_20B : TXT_VOD_20M;
  TxtLinha tl = txt_linha_corta_bruta(te, s->nome, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, card.w);
  txt_desenhar_alpha(tl, card.x, ty, a);
  if (s->n > 0) {
    char sub[64];
    snprintf(sub, sizeof sub, i18n(s->n == 1 ? "%d filme" : "%d filmes"), s->n);
    TxtLinha sl = txt_linha_corta_bruta(TXT_VOD_18R, sub, GFX_TOK_BYTES(NV_C_GLASS_FG_66), 255, card.w);
    txt_desenhar_alpha(sl, card.x, ty + (float)tl.h + 4.0f, 0.72f * a);
  }
}

// Listas em linha (84px, canto 24, leque de 3 capas 40x60) + prévia à direita (prancha 55d26942).
static void bibListaLinhaPilhaTv(const LstLista *l, float y, float f, float a) {
  if (!l) return;
  float K = bibTlK(), v = anim_clamp(f, 0.0f, 1.0f);
  int claro = ajustes_foco_branco();
  float tInk = claro ? pn_luz(v) : 0.0f;
  GfxRect r = { bibX() + bibDesloc, y, bibW(), 84.0f * K };
  if (v > 0.004f) pn_foco(r, 24.0f * K, v * a);

  // Leque de até 3 capas 40x60 sobrepostas (-20px)
  LstPrevia pv = { 0 };
  int temPv = lst_previa(l, &pv);
  int nCap = 0;
  const char *urls[3] = { NULL, NULL, NULL };
  for (int j = 0; j < 3; j++) {
    if (temPv && j < pv.n && pv.poster[j][0]) urls[nCap++] = pv.poster[j];
    else if (l->capas[j][0]) urls[nCap++] = l->capas[j];
  }
  for (int j = nCap - 1; j >= 0; j--) {
    GfxRect cr = { r.x + (16.0f + (float)j * 20.0f) * K, y + 12.0f * K, 40.0f * K, 60.0f * K };
    GLuint tex = tex_obter_larg(urls[j], 80.0f);
    if (tex) gfx_arte_cover(cr, tex, tex_aspecto(urls[j]), 6.0f * K, 0, a);
    else bibCapaVazia(cr, 6.0f * K, a);
  }
  if (nCap == 0) {
    GfxRect ic = { r.x + 22.0f * K, y + 24.0f * K, 36.0f * K, 36.0f * K };
    gfx_icone(ic, "aj_list-video", GFX_TOK_RGB(pn_mistura(NV_C_GLASS_FG_66, NV_C_GLASS_BG, tInk)), a);
  }

  unsigned cPri = pn_mistura(NV_C_GLASS_FG, NV_C_GLASS_BG, tInk);
  unsigned cMut = pn_mistura(NV_C_GLASS_FG_66, bibCorAlpha(NV_C_GLASS_BG, 0.62f), tInk);

  // Contagem à direita
  char cnt[48] = "";
  if (l->itens >= 0) snprintf(cnt, sizeof cnt, i18n(l->itens == 1 ? "%d título" : "%d títulos"), l->itens);
  TxtLinha cl = cnt[0] ? txt_linha_bruta(TXT_VOD_18M, cnt, GFX_TOK_BYTES(cMut), 255) : (TxtLinha){ 0 };
  if (cl.w > 0) txt_desenhar_alpha(cl, r.x + r.w - 24.0f * K - (float)cl.w, y + (r.h - (float)cl.h) * 0.5f, GFX_TOK_A(cMut) * a);

  float tx = r.x + 112.0f * K, maxW = fmaxf(120.0f * K, r.x + r.w - 36.0f * K - (float)cl.w - tx);
  TxtEstilo te = v > 0.5f ? TXT_VOD_24B : TXT_VOD_24M;
  TxtLinha tl = txt_linha_corta_bruta(te, l->titulo, GFX_TOK_BYTES(cPri), 255, maxW);
  txt_desenhar_alpha(tl, tx, y + 14.0f * K, a);

  // Meta: "origem · atualizada" (só campos reais)
  char meta[160] = "";
  const char *orig = rotuloOrigem(l->fonte == LST_SIMKL ? FONTE_SIMKL
                                  : l->fonte == LST_MDB ? FONTE_MDBLIST
                                  : l->fonte == LST_NUVIO ? FONTE_NUVIO : FONTE_TRAKT, 1);
  if (l->atualizada[0]) snprintf(meta, sizeof meta, "%s · %.10s", orig, l->atualizada);
  else snprintf(meta, sizeof meta, "%s", orig);
  if (meta[0]) {
    TxtLinha ml = txt_linha_corta_bruta(TXT_VOD_18R, meta, GFX_TOK_BYTES(cMut), 255, maxW);
    txt_desenhar_alpha(ml, tx, y + 48.0f * K, GFX_TOK_A(cMut) * a);
  }
}

static void bibListaPreviaListaTv(Uint32 agora) {
  (void)agora;
  int idx = celulaEmFoco();
  if (idx < 0 || idx >= nCelulas) idx = 0;
  const LstLista *l = lst_lista(idx);
  if (!l) return;

  const float px = 936.0f, py = 186.0f, pw = 880.0f;
  float cy = py;

  // Nome 44/700
  cy += txt_bloco_corta(TXT_VOD_40B, l->titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), px, cy, pw, 48.0f, 1.0f, 2) + 10.0f;

  // "origem · por dono · privacidade" (campo sem dado some)
  { char me[220] = "";
    const char *orig = rotuloOrigem(l->fonte == LST_SIMKL ? FONTE_SIMKL
                                    : l->fonte == LST_MDB ? FONTE_MDBLIST
                                    : l->fonte == LST_NUVIO ? FONTE_NUVIO : FONTE_TRAKT, 1);
    const char *dono = l->autorNome[0] ? l->autorNome : l->autor;
    snprintf(me, sizeof me, "%s", orig);
    if (dono && dono[0]) {
      size_t k = strlen(me);
      snprintf(me + k, sizeof me - k, " · %s %s", i18n("por"), dono);
    }
    if (l->fonte == LST_TRAKT) {
      size_t k = strlen(me);
      snprintf(me + k, sizeof me - k, " · %s", i18n(l->privada ? "Privada" : "Pública"));
    }
    TxtLinha ml = txt_linha_corta_bruta(TXT_VOD_21R, me, GFX_TOK_BYTES(NV_C_GLASS_FG_66), 255, pw);
    txt_desenhar_alpha(ml, px, cy, 0.72f);
    cy += (float)ml.h + 14.0f; }

  // Descrição (some se vazia)
  if (l->descricao[0])
    cy += txt_bloco_corta(TXT_VOD_21R, l->descricao, GFX_TOK_BYTES(NV_C_GLASS_FG), px, cy, pw, 31.0f, 0.86f, 3) + 22.0f;

  // Números reais (itens, curtidas, comentários — campos sem dado somem)
  LstPrevia pv = { 0 };
  int temPv = lst_previa(l, &pv);
  { const char *k[4]; char val[4][48]; int ns = 0;
    if (l->itens >= 0) { k[ns] = i18n("Títulos"); snprintf(val[ns], sizeof val[ns], "%d", l->itens); ns++; }
    if (temPv && pv.vistos >= 0) { k[ns] = i18n("Assistidos"); snprintf(val[ns], sizeof val[ns], "%d", pv.vistos); ns++; }
    if (l->curtidas > 0) { k[ns] = i18n("Curtidas"); snprintf(val[ns], sizeof val[ns], "%d", l->curtidas); ns++; }
    if (l->comentarios > 0) { k[ns] = i18n("Comentários"); snprintf(val[ns], sizeof val[ns], "%d", l->comentarios); ns++; }
    if (ns > 0) {
      float cw = pw / 4.0f;
      for (int i = 0; i < ns; i++) {
        char ku[48];
        idioma_maiusc_em(ajustes_idioma(), ku, sizeof ku, k[i]);
        txt_tracking(TXT_PAPEL_MIN, ku, GFX_TOK_BYTES(NV_C_GLASS_FG_55), px + (float)i * cw, cy, 0.65f, 1.0f);
        TxtLinha vl = txt_linha_bruta(TXT_VOD_20B, val[i], GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
        txt_desenhar_alpha(vl, px + (float)i * cw, cy + 22.0f, 1.0f);
      }
      cy += 64.0f;
    } }

  // Progresso de assistidos (se conhecido)
  if (temPv && pv.vistos >= 0 && l->itens > 0) {
    float fr = anim_clamp((float)pv.vistos / (float)l->itens, 0.0f, 1.0f);
    char wp[64];
    snprintf(wp, sizeof wp, i18n("%d de %d assistidos"), pv.vistos, l->itens);
    TxtLinha wl = txt_linha_bruta(TXT_VOD_18M, wp, GFX_TOK_BYTES(NV_C_GLASS_FG_66), 255);
    txt_desenhar_alpha(wl, px, cy, 0.78f);
    GfxRect br = { px, cy + 30.0f, pw, 6.0f };
    gfx_cor(br, 0.5f, 1.0f, 1.0f, 1.0f, 0.20f);
    if (fr > 0.004f) { br.w = fmaxf(br.h, pw * fr); gfx_cor(br, 0.5f, 1.0f, 1.0f, 1.0f, 1.0f); }
    cy += 54.0f;
  }

  // Quatro cartazes reais da lista (180x270, gap 20)
  { const char *urls[4] = { NULL, NULL, NULL, NULL };
    int nc = 0;
    for (int j = 0; j < 4; j++) {
      if (temPv && j < pv.n && pv.poster[j][0]) urls[nc++] = pv.poster[j];
      else if (l->capas[j][0]) urls[nc++] = l->capas[j];
    }
    if (nc > 0) {
      float gy = fmaxf(cy + 16.0f, py + 430.0f);
      float rp = ajustes_raio_poster_px();
      for (int j = 0; j < nc; j++) {
        GfxRect cr = { px + (float)j * (200.0f + 20.0f), gy, 200.0f, 300.0f };
        GLuint tex = tex_obter_larg(urls[j], 240.0f);
        if (tex) gfx_arte_cover(cr, tex, tex_aspecto(urls[j]), rp, 0, 1.0f);
        else bibCapaVazia(cr, rp, 1.0f);
      }
    } }
}
