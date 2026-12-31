// PR 13 · Biblioteca em lista com prévia rica (alvo: prancha Onlook b8e1e981).
// Lista à esquerda (x=120, w=752, linha 84, canto 24) + prévia rica à direita
// (x=936, y=178, w=880, h=880) + fundo na arte borrada do título em foco.
// Todos os textos usam i18n(); campos sem dado somem (nada inventado).

static struct {
  char id[64];
  char arte[NV_ARTE_URL_MAX];
  char arteAnt[NV_ARTE_URL_MAX];
  Uint32 trocouEm;
} bibLstPrev;

static const CatItem *bibListaItemFoco(CatItem *tmp) {
  int i = celulaEmFoco();
  if (i < 0 || i >= nCelulas) i = 0;
  if (i >= nCelulas) return NULL;
  if (estado() == EST_ITENS) return lst_item(i, tmp) ? tmp : NULL;
  return itemFiltro(filtro[i], tmp);
}

static void bibListaPrevSincronizar(const CatItem *ci, Uint32 agora) {
  if (!ci) return;
  const char *chave = ci->imdb[0] ? ci->imdb : ci->titulo;
  if (strcmp(bibLstPrev.id, chave) != 0) {
    snprintf(bibLstPrev.arteAnt, sizeof bibLstPrev.arteAnt, "%s", bibLstPrev.arte);
    snprintf(bibLstPrev.id, sizeof bibLstPrev.id, "%s", chave);
    const char *arte = ci->backdrop[0] ? ci->backdrop : ci->poster;
    snprintf(bibLstPrev.arte, sizeof bibLstPrev.arte, "%s", arte ? arte : "");
    bibLstPrev.trocouEm = agora ? agora : 1u;
  }
}

static float bibListaEaseOut(float t) {
  t = anim_clamp(t, 0.0f, 1.0f);
  float u = 1.0f - t;
  return 1.0f - u * u * u;
}

static float bibListaCascata(int degrau, Uint32 agora) {
  if (bibReduzido() || !bibLstPrev.trocouEm) return 1.0f;
  float ms = (float)(agora - bibLstPrev.trocouEm) - (float)degrau * 55.0f;
  return bibListaEaseOut(ms / 450.0f);
}

static void bibListaDesenharFundoUrl(const char *url, float escala, float a) {
  if (!url || !url[0] || a <= 0.004f) return;
  GLuint src = tex_obter_larg_qualquer(url, 640);
  if (!src) return;
  GLuint blur = gfx_desfocado(src, url);
  if (!blur) return;
  float asp = tex_aspecto(url);
  float w = NV_TELA_W * escala, h = NV_TELA_H * escala;
  if (asp > 0.05f) {
    float telaAsp = NV_TELA_W / NV_TELA_H;
    if (asp > telaAsp) w = h * asp;
    else h = w / asp;
  }
  GfxRect r = { (NV_TELA_W - w) * 0.5f - 48.0f, (NV_TELA_H - h) * 0.5f - 48.0f, w + 96.0f, h + 96.0f };
  float aspAnt = gfx_tex_aspect_atual;
  gfx_tex_aspect_atual = 0.0f;
  gfx_rect(r, blur, GFX_ARTE, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, a);
  gfx_tex_aspect_atual = aspAnt;
}

static void bibListaFundoTv(Uint32 agora) {
  CatItem tmp;
  const CatItem *ci = bibListaItemFoco(&tmp);
  if (!ci) return;
  bibListaPrevSincronizar(ci, agora);
  float ms = bibReduzido() ? 1200.0f : (float)(agora - bibLstPrev.trocouEm);
  float op = bibListaEaseOut(ms / 450.0f);
  float esc = bibReduzido() ? 1.0f : anim_mistura(1.04f, 1.0f, bibListaEaseOut(ms / 1200.0f));
  if (bibLstPrev.arteAnt[0] && op < 0.995f)
    bibListaDesenharFundoUrl(bibLstPrev.arteAnt, 1.0f, (1.0f - op) * 0.65f);
  bibListaDesenharFundoUrl(bibLstPrev.arte, esc, op * 0.65f);
  // Véu direcional da prancha: esquerda 94% -> 88% (38%) -> 55% (60%) -> 62% direita + base 70%
  { static const float posH[4] = { 0.0f, 0.38f, 0.60f, 1.0f };
    unsigned corH[4] = { bibCorAlpha(NV_C_GLASS_BG, 0.94f), bibCorAlpha(NV_C_GLASS_BG, 0.88f),
                         bibCorAlpha(NV_C_GLASS_BG, 0.55f), bibCorAlpha(NV_C_GLASS_BG, 0.62f) };
    gfx_degrade((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.0f, 1, 4, posH, corH); }
  { static const float posV[2] = { 0.60f, 1.0f };
    unsigned corV[2] = { bibCorAlpha(NV_C_GLASS_BG, 0.0f), bibCorAlpha(NV_C_GLASS_BG, 0.70f) };
    gfx_degrade((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.0f, 0, 2, posV, corV); }
}

static void bibListaTerminaAs(int minRestantes, char *dst, size_t n) {
  dst[0] = 0;
  if (minRestantes <= 0) return;
  time_t agora = time(NULL) + (time_t)minRestantes * 60;
  struct tm tm;
  if (!localtime_r(&agora, &tm)) return;
  char hhmm[16];
  snprintf(hhmm, sizeof hhmm, "%02d:%02d", tm.tm_hour, tm.tm_min);
  snprintf(dst, n, i18n("Termina às %s"), hhmm);
}

static void bibListaLinhaTv(const CatItem *ci, float y, float f, float a) {
  float K = bibTlK(), v = anim_clamp(f, 0.0f, 1.0f);
  int claro = ajustes_foco_branco();
  float tInk = claro ? pn_luz(v) : 0.0f;
  GfxRect r = { bibX() + bibDesloc, y, bibW(), BIB_TL_H };
  float raioP = 24.0f * K;
  if (v > 0.004f) pn_foco(r, raioP, v * a);

  // Capa 48x72; no Discreto cresce 1,08 com sombra.
  { float esc = (!claro && !bibReduzido()) ? (1.0f + FOCO_ZOOM * v) : 1.0f;
    float mw = 48.0f * K * esc, mh = 72.0f * K * esc;
    float cx = r.x + (16.0f + 24.0f) * K, cy = y + BIB_TL_H * 0.5f;
    GfxRect mini = { cx - mw * 0.5f, cy - mh * 0.5f, mw, mh };
    const char *arte = NULL;
    GLuint tex = bibPoster(ci, 96.0f, &arte);
    float rMini = fminf(ajustes_raio_poster_px(), 8.0f) * K;
    if (!claro && v > 0.01f && !gfx_efeitos_minimos())
      gfx_sombra_caixa(mini, rMini, 0.0f, 10.0f * K, 24.0f * K, (unsigned)(0.60f * v * a * 255.0f));
    if (tex) gfx_arte_cover(mini, tex, tex_aspecto(arte), rMini, 0, a * anim_mistura(0.92f, 1.0f, v));
    else bibCapaVazia(mini, rMini, a);
  }
  if (!ci) return;

  unsigned cPri = pn_mistura(NV_C_GLASS_FG, NV_C_GLASS_BG, tInk);
  unsigned cMut = pn_mistura(NV_C_GLASS_FG_66, bibCorAlpha(NV_C_GLASS_BG, 0.64f), tInk);

  float tx = r.x + 84.0f * K;
  float dirFim = r.x + r.w - 20.0f * K;
  float colQualW = 96.0f * K, colEstW = 170.0f * K, colGap = 14.0f * K;
  float maxTitW = fmaxf(120.0f * K, dirFim - colQualW - colGap - colEstW - 16.0f * K - tx);

  // Título 24 (500 em repouso, 600 em foco)
  { TxtEstilo est = v > 0.5f ? TXT_VOD_24B : TXT_VOD_24M;
    TxtLinha l = txt_linha_corta_bruta(est, ci->titulo, GFX_TOK_BYTES(cPri), 255, maxTitW);
    txt_desenhar_alpha(l, tx, y + 13.0f * K, a); }

  // Meta 17 ("ano · duração · gênero", apenas o que existe)
  { char meta[160];
    linhaMetaTv(ci, meta, sizeof meta, 1);
    if (meta[0]) {
      TxtLinha l = txt_linha_corta_bruta(TXT_VOD_18R, meta, GFX_TOK_BYTES(cMut), 255, maxTitW);
      txt_desenhar_alpha(l, tx, y + 48.0f * K, GFX_TOK_A(cMut) * a);
    } }

  // Coluna direita 2 (extrema direita, 96px): selo de qualidade ou "Sem fonte"
  { const char *qual = NULL;
    int nf = bibDisponivel(ci, &qual);
    if (nf > 0 && qual && qual[0]) {
      TxtLinha l = txt_linha_bruta(TXT_VOD_16S, qual, GFX_TOK_BYTES(cPri), 255);
      float sw = fminf(colQualW, (float)l.w + 20.0f * K), sh = 25.0f * K;
      GfxRect sr = { dirFim - sw, y + (BIB_TL_H - sh) * 0.5f, sw, sh };
      if (tInk > 0.5f) gfx_cor(sr, 8.0f * K / sh, GFX_TOK_RGB(NV_C_GLASS_BG), 0.10f * a);
      else gfx_cor(sr, 8.0f * K / sh, 1.0f, 1.0f, 1.0f, 0.14f * a);
      txt_desenhar_alpha(l, sr.x + (sr.w - (float)l.w) * 0.5f, sr.y + (sr.h - (float)l.h) * 0.5f, a);
    } else if (nf == 0 && bibSabeDisponivel()) {
      const char *ns = i18n("Sem fonte");
      TxtLinha l = txt_linha_corta_bruta(TXT_VOD_16S, ns, GFX_TOK_BYTES(cMut), 255, colQualW - 12.0f * K);
      float sw = fminf(colQualW, (float)l.w + 18.0f * K), sh = 25.0f * K;
      GfxRect sr = { dirFim - sw, y + (BIB_TL_H - sh) * 0.5f, sw, sh };
      gfx_anel(sr, 8.0f * K / sh, 1.0f, GFX_TOK_RGB(cMut), 0.30f * a);
      txt_desenhar_alpha(l, sr.x + (sr.w - (float)l.w) * 0.5f, sr.y + (sr.h - (float)l.h) * 0.5f, GFX_TOK_A(cMut) * a);
    } }

  // Coluna direita 1 (estado, 170px): assistido = check discreto + data (sem "Watched" verde); progresso = mini barra + tempo
  { float estDir = dirFim - colQualW - colGap;
    float fr = 0.0f;
    if (cat_visto(ci)) {
      char data[64];
      bibDataTexto(bibVistoEm(ci), data, sizeof data);
      TxtLinha dt = data[0] ? txt_linha_corta_bruta(TXT_VOD_18M, data, GFX_TOK_BYTES(cMut), 255, colEstW - 38.0f * K) : (TxtLinha){ 0 };
      float totW = 26.0f * K + (dt.w > 0 ? 10.0f * K + (float)dt.w : 0.0f);
      float ex = estDir - totW;
      GfxRect ck = { ex, y + (BIB_TL_H - 26.0f * K) * 0.5f, 26.0f * K, 26.0f * K };
      if (tInk > 0.5f) gfx_cor(ck, 0.5f, GFX_TOK_RGB(NV_C_GLASS_BG), a);
      else gfx_cor(ck, 0.5f, 1.0f, 1.0f, 1.0f, 0.14f * a);
      gfx_icone((GfxRect){ ck.x + 5.0f * K, ck.y + 5.0f * K, 16.0f * K, 16.0f * K }, "aj_check", 1.0f, 1.0f, 1.0f, a);
      if (dt.w > 0) txt_desenhar_alpha(dt, ex + 36.0f * K, y + (BIB_TL_H - (float)dt.h) * 0.5f, GFX_TOK_A(cMut) * a);
    } else if (bibProgressoFracao(ci, &fr) || (ci->progresso > 0 && ci->progresso < 100)) {
      char rem[48];
      if (fr <= 0.0f) fr = (float)ci->progresso / 100.0f;
      if (ci->restanteMin > 0) snprintf(rem, sizeof rem, "%d min", ci->restanteMin);
      else snprintf(rem, sizeof rem, "%d%%", (int)(fr * 100.0f + 0.5f));
      TxtLinha rl = txt_linha_bruta(TXT_VOD_18M, rem, GFX_TOK_BYTES(cMut), 255);
      float bw = 64.0f * K, bh = 5.0f * K;
      float totW = bw + 10.0f * K + (float)rl.w;
      float ex = estDir - totW;
      GfxRect tr = { ex, y + (BIB_TL_H - bh) * 0.5f, bw, bh };
      gfx_cor(tr, 0.5f, GFX_TOK_RGB(cPri), (tInk > 0.5f ? 0.15f : 0.20f) * a);
      tr.w = fmaxf(bh, bw * anim_clamp(fr, 0.0f, 1.0f));
      gfx_cor(tr, 0.5f, GFX_TOK_RGB(cPri), a);
      txt_desenhar_alpha(rl, ex + bw + 10.0f * K, y + (BIB_TL_H - (float)rl.h) * 0.5f, GFX_TOK_A(cMut) * a);
    } }
}

static void bibListaPreviaTv(Uint32 agora) {
  CatItem tmp;
  const CatItem *ci = bibListaItemFoco(&tmp);
  if (!ci) return;
  bibListaPrevSincronizar(ci, agora);

  const float px = 936.0f, py = 242.0f, pw = 880.0f;
  float ms = bibReduzido() ? 1200.0f : (float)(agora - bibLstPrev.trocouEm);

  // d=0: Cartaz 268x402 (assenta 1,035 -> 1 em 900 ms) abaixo da barra de filtros + sessão na borda
  { float a0 = bibListaCascata(0, agora);
    float esc = bibReduzido() ? 1.0f : anim_mistura(1.035f, 1.0f, bibListaEaseOut(ms / 900.0f));
    GfxRect po = { px, py + 4.0f, 268.0f, 402.0f };
    float rp = ajustes_raio_poster_px();
    const char *arte = NULL;
    GLuint tex = bibPoster(ci, 400.0f, &arte);
    if (!gfx_efeitos_minimos())
      gfx_sombra_caixa(po, rp, 0.0f, 30.0f, 70.0f, (unsigned)(0.65f * a0 * 255.0f));
    if (tex) {
      float sw = po.w * esc, sh = po.h * esc;
      GfxRecorteAnt rec = gfx_recorte_dentro(po.x, po.y, po.w, po.h);
      gfx_arte_cover((GfxRect){ po.x - (sw - po.w) * 0.5f, po.y - (sh - po.h) * 0.5f, sw, sh },
                     tex, tex_aspecto(arte), rp, 0, a0);
      gfx_recorte_voltar(rec);
    } else bibCapaVazia(po, rp, a0);

    // Sessão "no cartaz": barra na borda inferior (enche em 800 ms após 300 ms)
    float fr = 0.0f;
    if (!cat_visto(ci) && (bibProgressoFracao(ci, &fr) || (ci->progresso > 0 && ci->progresso < 100))) {
      if (fr <= 0.0f) fr = (float)ci->progresso / 100.0f;
      static const float posB[2] = { 0.70f, 1.0f };
      unsigned corB[2] = { bibCorAlpha(NV_C_GLASS_BG, 0.0f), bibCorAlpha(NV_C_GLASS_BG, 0.55f * a0) };
      gfx_degrade(po, rp, 0, 2, posB, corB);
      float pBar = bibReduzido() ? 1.0f : bibListaEaseOut((ms - 300.0f) / 800.0f);
      GfxRect pb = { po.x + 20.0f, po.y + po.h - 32.0f, po.w - 40.0f, 6.0f };
      gfx_cor(pb, 0.5f, 1.0f, 1.0f, 1.0f, 0.28f * a0);
      if (fr * pBar > 0.005f) {
        pb.w = fmaxf(pb.h, pb.w * anim_clamp(fr * pBar, 0.0f, 1.0f));
        gfx_cor(pb, 0.5f, 1.0f, 1.0f, 1.0f, a0);
      }
    } else if (cat_visto(ci)) {
      // Selo de check em vidro no canto superior direito do cartaz (40x40)
      GfxRect vs = { po.x + po.w - 12.0f - 40.0f, po.y + 12.0f, 40.0f, 40.0f };
      gfx_cor(vs, 0.5f, GFX_TOK_RGB(NV_C_GLASS_BG), 0.52f * a0);
      gfx_anel(vs, 0.5f, 1.0f, 1.0f, 1.0f, 1.0f, 0.28f * a0);
      gfx_icone((GfxRect){ vs.x + 11.0f, vs.y + 11.0f, 18.0f, 18.0f }, "aj_check", 1.0f, 1.0f, 1.0f, a0);
    }
  }

  // Coluna direita da prévia (x = 936 + 298 = 1234, w = 582)
  float tx = px + 298.0f, tw = pw - 298.0f, cy = py + 2.0f;

  // d=0: Eyebrow (tipo · meta)
  { float a0 = bibListaCascata(0, agora);
    char ey[160], up[160];
    int ehSerie = !strcmp(ci->tipo, "series");
    if (ci->meta[0]) snprintf(ey, sizeof ey, "%s · %s", i18n(ehSerie ? "Série" : "Filme"), ci->meta);
    else snprintf(ey, sizeof ey, "%s", i18n(ehSerie ? "Série" : "Filme"));
    idioma_maiusc_em(ajustes_idioma(), up, sizeof up, ey);
    txt_tracking(TXT_VOD_16S, up, GFX_TOK_BYTES(NV_C_GLASS_FG_55), tx, cy, 0.72f * a0, 1.4f);
    cy += 30.0f; }

  // d=1: Título 52/700 (ou 40/700 se comprido)
  { float a1 = bibListaCascata(1, agora);
    TxtEstilo te = (float)txt_largura(TXT_VOD_52B, ci->titulo) > tw * 1.6f ? TXT_VOD_40B : TXT_VOD_52B;
    float lh = te == TXT_VOD_52B ? 56.0f : 44.0f;
    float used = txt_bloco_corta(te, ci->titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), tx, cy, tw, lh, a1, 2);
    cy += used + 16.0f; }

  // d=2: Selos (IMDb, origens, assistido)
  { float a2 = bibListaCascata(2, agora);
    float sx = tx;
    if (ci->nota > 0) {
      char nota[16], rot[32];
      badge_nota_texto(nota, sizeof nota, ci->nota);
      snprintf(rot, sizeof rot, "IMDb %s", nota);
      TxtLinha l = txt_linha_bruta(TXT_VOD_16S, rot, 17, 17, 17, 255);
      GfxRect br = { sx, cy, (float)l.w + 24.0f, 30.0f };
      gfx_cor(br, 8.0f / 30.0f, GFX_TOK_RGB(NV_C_GOLD), a2);
      txt_desenhar_alpha(l, br.x + 12.0f, br.y + (30.0f - (float)l.h) * 0.5f, a2);
      sx += br.w + 8.0f;
    }
    char src[64];
    origemNomes(ci, src, sizeof src);
    if (src[0]) {
      TxtLinha l = txt_linha_bruta(TXT_VOD_16S, src, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
      GfxRect br = { sx, cy, (float)l.w + 24.0f, 30.0f };
      gfx_cor(br, 8.0f / 30.0f, 1.0f, 1.0f, 1.0f, 0.14f * a2);
      txt_desenhar_alpha(l, br.x + 12.0f, br.y + (30.0f - (float)l.h) * 0.5f, a2);
      sx += br.w + 8.0f;
    }
    if (cat_visto(ci)) {
      char data[64];
      bibDataTexto(bibVistoEm(ci), data, sizeof data);
      if (data[0] && sx + 100.0f < tx + tw) {
        TxtLinha l = txt_linha_bruta(TXT_VOD_16S, data, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
        GfxRect br = { sx, cy, 24.0f + (float)l.w + 20.0f, 30.0f };
        gfx_cor(br, 8.0f / 30.0f, 1.0f, 1.0f, 1.0f, 0.14f * a2);
        gfx_icone((GfxRect){ br.x + 10.0f, br.y + 7.0f, 16.0f, 16.0f }, "aj_check", 1.0f, 1.0f, 1.0f, a2);
        txt_desenhar_alpha(l, br.x + 30.0f, br.y + (30.0f - (float)l.h) * 0.5f, a2);
      }
    }
    cy += 44.0f; }

  // d=3: Sinopse (até 3 linhas; some se vazia)
  if (ci->sinopse[0]) {
    float a3 = bibListaCascata(3, agora);
    float used = txt_bloco_corta(TXT_VOD_21R, ci->sinopse, GFX_TOK_BYTES(NV_C_GLASS_FG), tx, cy, tw, 31.0f, 0.88f * a3, 3);
    cy += used + 16.0f;
  }

  // d=4: Grade de fatos reais (só campos preenchidos)
  { float a4 = bibListaCascata(4, agora);
    const char *k[4] = { NULL, NULL, NULL, NULL }, *v[4] = { NULL, NULL, NULL, NULL };
    char fnt[64] = "";
    int nf = 0;
    if (ci->genero[0]) { k[nf] = i18n("Gênero"); v[nf] = ci->genero; nf++; }
    if (ci->direcao[0]) { k[nf] = i18n("Direção"); v[nf] = ci->direcao; nf++; }
    if (ci->pais[0]) { k[nf] = i18n("País"); v[nf] = ci->pais; nf++; }
    { const char *qual = NULL; int nSrc = bibDisponivel(ci, &qual);
      if (nSrc > 0) {
        snprintf(fnt, sizeof fnt, i18n(nSrc == 1 ? "%d fonte" : "%d fontes"), nSrc);
        k[nf] = i18n("Fontes"); v[nf] = fnt; nf++;
      } }
    float colW = (tw - 24.0f) * 0.5f;
    for (int i = 0; i < nf && cy + (float)(i / 2) * 52.0f < py + 412.0f; i++) {
      float fx = tx + (float)(i % 2) * (colW + 24.0f);
      float fy = cy + (float)(i / 2) * 52.0f;
      char ku[64];
      idioma_maiusc_em(ajustes_idioma(), ku, sizeof ku, k[i]);
      txt_tracking(TXT_PAPEL_MIN, ku, GFX_TOK_BYTES(NV_C_GLASS_FG_55), fx, fy, 0.65f * a4, 1.0f);
      TxtLinha vl = txt_linha_corta_bruta(TXT_VOD_18R, v[i], GFX_TOK_BYTES(NV_C_GLASS_FG), 255, colW);
      txt_desenhar_alpha(vl, fx, fy + 20.0f, a4);
    } }

  // d=4: Faixa de sessão abaixo do cartaz (fio 12% em cima, sem caixa)
  { float a4 = bibListaCascata(4, agora);
    float sy = py + 428.0f;
    gfx_cor((GfxRect){ px, sy, pw, 1.0f }, 0.0f, 1.0f, 1.0f, 1.0f, 0.12f * a4);
    sy += 24.0f;

    // Esquerda: quanto falta + termina às (ou assistido em <data>)
    float fr = 0.0f;
    if (cat_visto(ci)) {
      char data[64], lin[128];
      bibDataTexto(bibVistoEm(ci), data, sizeof data);
      if (data[0]) snprintf(lin, sizeof lin, "%s · %s", i18n("Assistido"), data);
      else snprintf(lin, sizeof lin, "%s", i18n("Assistido"));
      gfx_icone((GfxRect){ px, sy + 5.0f, 24.0f, 24.0f }, "aj_check", GFX_TOK_RGB(NV_C_GLASS_FG), a4);
      TxtLinha l = txt_linha_corta_bruta(TXT_VOD_28B, lin, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, pw * 0.56f);
      txt_desenhar_alpha(l, px + 34.0f, sy, a4);
    } else if (bibProgressoFracao(ci, &fr) || (ci->progresso > 0 && ci->progresso < 100)) {
      char rem[64], term[64];
      if (fr <= 0.0f) fr = (float)ci->progresso / 100.0f;
      if (ci->restanteMin > 0) snprintf(rem, sizeof rem, i18n("%d min restantes"), ci->restanteMin);
      else snprintf(rem, sizeof rem, i18n("%d%% assistido"), (int)(fr * 100.0f + 0.5f));
      bibListaTerminaAs(ci->restanteMin, term, sizeof term);
      TxtLinha rl = txt_linha_bruta(TXT_VOD_28B, rem, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
      txt_desenhar_alpha(rl, px, sy, a4);
      if (term[0]) {
        TxtLinha tl = txt_linha_bruta(TXT_VOD_20M, term, GFX_TOK_BYTES(NV_C_GLASS_FG_66), 255);
        txt_desenhar_alpha(tl, px + (float)rl.w + 14.0f, sy + 7.0f, 0.72f * a4);
      }
    }

    // Direita: melhor fonte em selos de contorno + origem
    { const char *qual = NULL;
      int nf = bibDisponivel(ci, &qual);
      char src[64];
      origemNomes(ci, src, sizeof src);
      float rx = px + pw;
      if (src[0]) {
        TxtLinha sl = txt_linha_bruta(TXT_VOD_18R, src, GFX_TOK_BYTES(NV_C_GLASS_FG_66), 255);
        rx -= (float)sl.w;
        txt_desenhar_alpha(sl, rx, sy + 7.0f, 0.72f * a4);
        rx -= 12.0f;
      }
      if (nf > 0 && qual && qual[0]) {
        TxtLinha ql = txt_linha_bruta(TXT_VOD_16S, qual, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
        float bw = (float)ql.w + 24.0f;
        rx -= bw;
        GfxRect br = { rx, sy + 2.0f, bw, 30.0f };
        gfx_anel(br, 8.0f / 30.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.28f * a4);
        txt_desenhar_alpha(ql, br.x + 12.0f, br.y + (30.0f - (float)ql.h) * 0.5f, a4);
      } }
  }

  // d=5: "Mais da sua lista" (até 5 cartazes reais da lista filtrada atual)
  if (nCelulas > 1) {
    float a5 = bibListaCascata(5, agora);
    float my = py + 558.0f;
    TxtLinha h4 = txt_linha_bruta(TXT_VOD_20B, i18n("Mais da sua lista"), GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    txt_desenhar_alpha(h4, px, my, a5);
    int focoIdx = celulaEmFoco(), mostrados = 0;
    float mx = px;
    for (int off = 1; off < nCelulas && mostrados < 5; off++) {
      int idx = (focoIdx + off) % nCelulas;
      CatItem viz;
      const CatItem *vc = estado() == EST_ITENS ? (lst_item(idx, &viz) ? &viz : NULL) : itemFiltro(filtro[idx], &viz);
      if (!vc || (ci->imdb[0] && !strcmp(vc->imdb, ci->imdb))) continue;
      GfxRect cr = { mx, my + 34.0f, 104.0f, 156.0f };
      const char *varte = NULL;
      GLuint vtex = bibPoster(vc, 160.0f, &varte);
      float rViz = fminf(ajustes_raio_poster_px(), 12.0f);
      if (vtex) gfx_arte_cover(cr, vtex, tex_aspecto(varte), rViz, 0, a5);
      else bibCapaVazia(cr, rViz, a5);
      mx += 104.0f + 16.0f;
      mostrados++;
    }
  }
}
