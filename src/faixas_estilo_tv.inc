// ESTILO DA LEGENDA NA TV (Fluxo 11, 25/12/2026). Incluido por faixas.c: o que cada
// linha guarda e aplica e o de sempre (estLer/estGravar/estEscolher/ciclarEstilo).
// Aqui moram o desenho e o jeito de mexer: cartoes na grade e, ao abrir um deles, a
// folha encolhe para a direita e vira regua, lista, cores ou posicao. OK guarda;
// Voltar devolve o valor de antes.
#define ETV_W 760.0f
#define ETV_CEL_H 92.0f
#define ETV_VAO 10.0f
#define ETV_LIN_H 60.0f
#define ETV_LIN_MAX 10
enum { ETV_REGUA = 1, ETV_CORES, ETV_FONTES, ETV_SINC, ETV_BORDA, ETV_POS };
static struct {
  VideoLegendaEstilo antes; int antesFonte, antesTocado, antesV;   // para o Voltar
  int lin, col;            // cores: lin -1 = as prontas; 0..5 = a grade
  FtvMola f[EST_TOTAL]; float cel; int celId;
  PlrRola rol; int topo;
  Uint32 t;
} etv;

static int etvLigado(void) {
  return layout_tv_ativo() && !telefoneui_ativo() && NV_VTELA_W >= 1800.0f && player_osd_novo();
}
static int etvTipo(int i) {
  if (i == 6) return ETV_BORDA;
  if (i == 5) return ETV_POS;
  return estTipo(i);
}
static int etvCtl(void) { return etvLigado() && ctlVis >= 0 && etvTipo(ctlVis) != ETV_SINC; }

// --- cores: 72 tons, 12 colunas -----------------------------------------------
static unsigned etvTom(int lin, int col) {
  static const float S[] = { 0, .86f, .86f, .88f, .90f, .86f }, L[] = { 0, .85f, .73f, .60f, .46f, .30f };
  float h, c, x, m, r = 0, g = 0, b = 0;
  if (lin <= 0) { int v = (int)lroundf(255.0f * (1.0f - (float)col / 11.0f)); return (unsigned)(v << 16 | v << 8 | v); }
  h = (float)col / 2.0f; c = (1.0f - fabsf(2.0f * L[lin] - 1.0f)) * S[lin];
  x = c * (1.0f - fabsf(fmodf(h, 2.0f) - 1.0f)); m = L[lin] - c * 0.5f;
  switch ((int)h) { case 0: r = c; g = x; break; case 1: r = x; g = c; break; case 2: g = c; b = x; break;
    case 3: g = x; b = c; break; case 4: r = x; b = c; break; default: r = c; b = x; }
  return (unsigned)lroundf((r + m) * 255) << 16 | (unsigned)lroundf((g + m) * 255) << 8 | (unsigned)lroundf((b + m) * 255);
}
static int etvCorAtual(void) { return ctlVis == EST_COR_BORDA ? player_leg_estilo()->corBorda : player_leg_estilo()->cor; }
static unsigned etvCorRgb(int id, int cor) {
  return id == EST_COR_BORDA ? ajustes_leg_borda_rgb(cor) : video_leg_cor_rgb(cor);
}
static void etvCorAplicar(void) { estEscolher(etv.lin < 0 ? etv.col : VIDEO_LEG_COR_LIVRE | (int)etvTom(etv.lin, etv.col)); }
static void etvCorAchar(void) {
  int cor = etvCorAtual(), melhor = 1 << 30;
  unsigned rgb = etvCorRgb(ctlVis, cor);
  etv.lin = -1; etv.col = ctlSub >= 0 && ctlSub < VIDEO_LEG_NCORES ? ctlSub : 0;
  if (cor < VIDEO_LEG_COR_LIVRE) return;
  for (int l = 0; l < 6; l++) for (int c = 0; c < 12; c++) {
    unsigned t = etvTom(l, c); int d = video_leg_cor_dist(t, rgb);
    if (d < melhor) { melhor = d; etv.lin = l; etv.col = c; }
  }
}

// --- abrir, desfazer e teclas --------------------------------------------------
static void etvAbriu(int i) {   // chamada por estAbrir depois de escolher o controle
  etv.antes = *player_leg_estilo(); etv.antesFonte = legfontes_selecionada(0); etv.antesTocado = 0;
  for (int b = PLR_LEG_COR; b <= PLR_LEG_NEGRITO; b <<= 1) if (player_leg_estilo_tocado(b)) etv.antesTocado |= b;
  etv.antesV = estSlider(i) ? estLer(i) : 0;
  if (etvTipo(i) == ETV_BORDA) ctlSub = player_leg_estilo()->borda;
  if (etvTipo(i) == ETV_CORES) etvCorAchar();
  etv.topo = -1;
  etv.cel = 0.0f;
}
static void etvDesfazer(int i) {
  if (i > EST_FUNDO_OPAC) { if (estSlider(i)) estGravar(i, etv.antesV); return; }
  if (i == EST_FONTE) {
    if (etv.antesFonte >= 0) player_leg_fonte_local_definir(etv.antesFonte);
    else player_leg_fonte_definir(etv.antes.familia);
  }
  player_leg_estilo_tocou(PLR_LEG_NADA);
  if (etv.antesTocado) player_leg_estilo_tocou(etv.antesTocado);
  *player_leg_estilo() = etv.antes;
  player_leg_estilo_mudou();
}
static int etvListaN(int i) { return i == 6 ? 3 : TXT_FAMILIA_N + legfontes_n(); }
static void etvListaIr(int n) {
  if (n < 0 || n >= etvListaN(ctl)) return;
  if (ctl == EST_FONTE) { estEscolher(n); return; }
  ctlSub = n; player_leg_estilo()->borda = n;
  player_leg_estilo_tocou(PLR_LEG_BORDA); player_leg_estilo_mudou();
}
static void etvTecla(int ok, int voltar, int dx, int dy, int rep) {
  int t = etvTipo(ctl);
  if (voltar) { etvDesfazer(ctl); ctl = -1; return; }
  if (ok) { ctl = -1; return; }
  if (t == ETV_REGUA) { if (dx) estPasso(ctl, dx, rep); }
  else if (t == ETV_POS) { if (dy) estPasso(ctl, -dy, 0); }          // para cima, a legenda sobe
  else if (t == ETV_FONTES || t == ETV_BORDA) { if (dy) etvListaIr(ctlSub + dy); }
  else if (t == ETV_CORES) {
    int l = etv.lin + dy, c = etv.col, n = l < 0 ? VIDEO_LEG_NCORES : 12;
    if (l < -1 || l > 5) return;
    if (dy && etv.lin < 0) c = c * 2;
    else if (dy && l < 0) c = c / 2;
    c = (c + dx + n) % n;
    if (l == etv.lin && c == etv.col) return;
    etv.lin = l; etv.col = c; etvCorAplicar();
  }
}

// --- medidas da folha -----------------------------------------------------------
static float etvAltura(void) {
  if (ctl >= 0) switch (etvTipo(ctl)) {
    case ETV_REGUA: return 284.0f;
    case ETV_CORES: return 432.0f;
    case ETV_POS: return 62.0f;
    case ETV_FONTES: case ETV_BORDA: { int n = etvListaN(ctl); return 14.0f + ETV_LIN_H * (n > ETV_LIN_MAX ? ETV_LIN_MAX : n) + 66.0f; }
  }
  { int fil = (nEst() + FX_BARRA_COLS - 1) / FX_BARRA_COLS; return 12.0f + fil * ETV_CEL_H + (fil - 1) * ETV_VAO + 28.0f; }
}
static float etvLargura(void) {
  if (ctl < 0) return NV_VTELA_W - 2.0f * NV_SP_TV_SAFE;
  return etvTipo(ctl) == ETV_POS ? 540.0f : ETV_W;
}

// --- desenhinhos dos cartoes ------------------------------------------------------
static void etvBarra(float x, float y, float w, float h, float t, float a) { gfx_cor((GfxRect){ x, y, w, h }, h < w ? 0.5f : 0.5f * w / h, t, t, t, a); }
static void etvDisco(float cx, float cy, float d, unsigned rgb, float a) {
  for (int k = 3; k > 0; k--) { float D = d + 3.0f * k; gfx_cor((GfxRect){ cx - D * .5f, cy - D * .5f + 1.5f, D, D }, .5f, 0, 0, 0, .10f * a); }
  plrui_amostra((GfxRect){ cx - d * .5f, cy - d * .5f, d, d }, d * .5f, rgb, a);
}
static void etvLetra(TxtEstilo e, const char *s, float cx, float cy, float t, float a) {
  TxtLinha l = txt_linha(e, s, 255, 255, 255, 255);
  txt_desenhar_tom(l, cx - (float)l.w * .5f, cy - (float)l.h * .5f, t, t, t, a);
}
static void etvIlustra(int i, float xr, float cy, float f, float a) {
  const VideoLegendaEstilo *e = player_leg_estilo();
  float t = ftv_tinta(f) / 255.0f, x = xr - 104.0f;
  GfxRect q = { xr - 100.0f, cy - 28.0f, 100.0f, 56.0f };
  if (i == 0) {
    int k = e->tamanho <= 90 ? 0 : e->tamanho <= 160 ? 1 : 2;
    etvLetra(TXT_G22M, "A", x + 14, cy + 8, t, a * (k == 0 ? 1 : .30f));
    etvLetra(TXT_G30B, "A", x + 44, cy + 4, t, a * (k == 1 ? 1 : .30f));
    etvLetra(TXT_G52B, "A", x + 84, cy - 4, t, a * (k == 2 ? 1 : .30f));
  } else if (i == EST_FONTE) {
    int loc = legfontes_selecionada(0);
    TxtLinha l = loc >= 0 ? txt_linha(TXT_ILHA_TITULO, "Ag", 255, 255, 255, 255)
                          : txt_linha_corta_familia(TXT_ILHA_TITULO, "Ag", 255, 255, 255, 255, 110, (TxtFamilia)e->familia);
    txt_desenhar_tom(l, xr - (float)l.w, cy - (float)l.h * .5f, t, t, t, a);
  } else if (i == 8) {
    ftv_chave(xr - 58, cy, chaveNegrito, f, a);
  } else if (i == EST_ESPACO) {
    float g = 5.0f + video_leg_espaco(e) * 0.55f;
    etvBarra(xr - 88, cy - g * .5f - 9, 88, 9, t, a); etvBarra(xr - 74, cy + g * .5f, 60, 9, t, a);
  } else if (i == EST_COR || i == EST_COR_BORDA) {
    int c = i == EST_COR ? e->cor : e->corBorda;
    unsigned rgb = etvCorRgb(i, c);
    etvDisco(xr - 23, cy, 46, rgb, a);
    if (i == EST_COR_BORDA) { float k = 1.0f - t; gfx_cor((GfxRect){ xr - 35, cy - 12, 24, 24 }, .5f, k * .92f + .05f, k * .92f + .05f, k * .92f + .06f, a); }
  } else if (i == 3 || i == EST_FUNDO_OPAC) {
    float k = (float)estLer(i) / 100.0f;
    etvBarra(xr - 112, cy - 4, 112, 8, t, a * .24f);
    if (k > .02f) etvBarra(xr - 112, cy - 4, 112 * k, 8, t, a);
    etvBarra(xr - 112 + 90 * k, cy - 11, 22, 22, t, a);
  } else if (i == 6) {
    unsigned b = ajustes_leg_borda_rgb(e->corBorda); int r = (b >> 16) & 255, g = (b >> 8) & 255, z = b & 255;
    TxtLinha m = txt_linha(TXT_ILHA_TITULO, "A", 255, 255, 255, 255), n = txt_linha(TXT_ILHA_TITULO, "A", r, g, z, 255);
    float lx = q.x + (q.w - (float)m.w) * .5f, ly = cy - (float)m.h * .5f;
    gfx_cor(q, 14.0f / q.h, GFX_TOK_RGB(NV_C_ADDON_SLATE), a);
    if (e->borda == 1) for (int k = 0; k < 8; k++) txt_desenhar_alpha(n, lx + 2.5f * cosf(k * .7854f), ly + 2.5f * sinf(k * .7854f), a);
    else if (e->borda == 2) txt_desenhar_alpha(n, lx + 3, ly + 3, a);
    txt_desenhar_alpha(m, lx, ly, a);
  } else if (i == 4 || i == 5) {
    float pf = i == 5 ? (float)e->posicao : 3.0f, by = q.y + q.h - 9.0f - 5.0f * fmaxf(pf - 1.0f, 0.0f);
    gfx_cor(q, 12.0f / q.h, GFX_TOK_RGB(NV_C_FLOW00_PHOTO_FIXTURE_LIGHT), a);
    if (i == 4 && e->fundo) gfx_cor((GfxRect){ q.x + 14, by - 21, 72, 26 }, .2f, 0, 0, 0, a * fmaxf(.35f, video_leg_fundo_opacidade(e) / 100.0f));
    etvBarra(q.x + 20, by - 15, 60, 5, 1, a); etvBarra(q.x + 30, by - 6, 40, 5, 1, a);
  } else if (i == 7 || i == EST2_ATRASO) {
    static const float H[] = { 10, 22, 14, 28, 18, 24, 12 };
    float d = anim_clamp((float)estLer(i) / 2000.0f, -1, 1) * 26.0f;
    for (int k = 0; k < 7; k++) etvBarra(xr - 86 + 9 * k, cy - 12 - H[k] * .5f, 4, H[k], t, a);
    etvBarra(xr - 82 + d, cy + 13, 54, 11, t, a);
  } else if (i == EST_RESTAURAR || i == EST2_RESTAURAR) ftv_icone("pl_rotate-ccw", xr - 34, cy, 30, f, .88f, a);
  else ftv_icone("pl_chevron-right", xr - 26, cy, 24, f, .66f, a);
}

static void etvGrade(GfxRect c, float a, float dt, int vivo) {
  float W = NV_VTELA_W - 2.0f * NV_SP_TV_SAFE, x0 = c.x + c.w - W + 28.0f, w = W - 56.0f;
  int n = nEst(), ult = (n - 1) / FX_BARRA_COLS, nUlt = n - ult * FX_BARRA_COLS;
  for (int pass = 0; pass < 2; pass++) for (int p = 0; p < n; p++) {
    int id = estLinhas[p], lin = p / FX_BARRA_COLS, col = p % FX_BARRA_COLS, cols = lin == ult ? nUlt : FX_BARRA_COLS;
    int sel = p == foco[FX_COL_ESTILO], trava = id == EST_FUNDO_OPAC && !player_leg_estilo()->fundo;
    float cw = (w - (cols - 1) * ETV_VAO) / cols, ac = a * (trava ? .42f : 1.0f), f, y;
    GfxRect r = { x0 + col * (cw + ETV_VAO), c.y + 12.0f + lin * (ETV_CEL_H + ETV_VAO), cw, ETV_CEL_H };
    char v[64];
    if (sel != pass) continue;
    if (id < 0 || id >= EST_TOTAL) continue;
    ftv_foco(&etv.f[id], sel, dt); f = etv.f[id].x; y = r.y;
    if (vivo) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroEstilo, NULL, p, 0);
    ftv_item_ini(r, f);
    ftv_cartao(r, 24, f, 5, ac);
    if (id == EST_RESTAURAR || id == EST2_RESTAURAR) ftv_texto(TXT_V2_LN_B, i18n(EST_ROT[id]), r.x + 24, y + r.h * .5f, r.w - 110, 0, f, 1, ac);
    else {
      valorEstilo(id, v, sizeof v);
      if (trava) snprintf(v, sizeof v, "\xe2\x80\x94");
      ftv_texto(TXT_G22M, i18n(EST_ROT[id]), r.x + 24, y + 30, r.w - 160, 0, f, .70f, ac);
      ftv_texto(TXT_V2_LN_B, i18n(v), r.x + 24, y + 62, r.w - 160, 0, f, estiloPreservadoAss(id) ? .60f : 1, ac);
    }
    etvIlustra(id, r.x + r.w - 22, y + r.h * .5f, f, ac);
    ftv_item_fim();
  }
}

// --- controles --------------------------------------------------------------------
static void etvAjuda(float cx, float yc, float a) {
  char b[160];
  snprintf(b, sizeof b, "OK  %s   \xc2\xb7   %s  %s", i18n("Guardar"), i18n("Voltar"), i18n("Desfazer"));
  ftv_texto(TXT_G20M, b, cx, yc, 700, 2, 0, .60f, a);
}
static void etvRotulo(int i, int v, char *b, size_t n) {
  if (i == 7 || i == EST2_ATRASO) snprintf(b, n, v ? "%+d s" : "0 s", v / 1000);
  else if (i == EST_ESPACO) snprintf(b, n, "%d px", v);
#if ASS_NOVO
  else if (i == EST_CONTRASTE || i == EST_GAMA) snprintf(b, n, "%d", v);
#endif
  else if (i >= EST2_TAM && i <= EST2_RESTAURAR) b[0] = 0;
  else snprintf(b, n, "%d%%", v);
}
static void etvReguaClique(int d, int i) {
  if (!aberta || ctl != i || ctlVis != i || i < 0 || etvTipo(i) != ETV_REGUA) return;
  estPasso(i, d, 0);
}
static void etvRegua(int i, GfxRect c, float a, int vivo) {
  const EstSlider *s = &EST_SL[i];
  int atraso = i == 7 || i == EST2_ATRASO, passo = s->toque, grupo = atraso ? 10 : (i == 3 || i == EST_FUNDO_OPAC) ? 4 : 5;
  int max = s->max, n, padrao = -(1 << 30);
  float px = atraso ? 17.0f : 26.0f, cx = c.x + c.w - ETV_W * .5f, y = c.y + 150.0f, pos, ar, ag, ab;
  char v[64], b[96];
  if (est2Op(i) >= 0 && ajustes_op_n(est2Op(i)) > 0) max = ajustes_op_n(est2Op(i)) - 1;
  n = (max - s->min) / passo;
  pos = ctlFrac * (float)(s->max - s->min) / (float)passo;
  ajustes_acento_marca(&ar, &ag, &ab);
  { const VideoLegendaEstilo *d = player_leg_estilo_padrao();
    if (i == 0) padrao = d->tamanho; else if (i == 3) padrao = 100; else if (atraso) padrao = 0;
    else if (i == EST_ESPACO) padrao = d->espacamento; else if (i == EST_FUNDO_OPAC) padrao = d->fundoOpacidade; }
  valorEstilo(i, v, sizeof v);
  ftv_texto(TXT_ILHA_TITULO, i18n(v), cx, c.y + 46, 420, 2, 0, 1, a);
  if (padrao > -(1 << 29)) { char p[24]; etvRotulo(i, padrao, p, sizeof p); snprintf(b, sizeof b, "%s  %s", i18n("Padr\xc3\xa3o"), p); ftv_texto(TXT_G22M, b, cx, c.y + 90, 420, 2, 0, .66f, a); }
  { float m = .92f; int v0 = estLer(i);
    ftv_icone("pl_chevron-left", cx - 176, c.y + 46, 32, 0, v0 > s->min ? m : .22f, a);
    ftv_icone("pl_chevron-right", cx + 144, c.y + 46, 32, 0, v0 < max ? m : .22f, a); }
  for (int k = (int)pos - 24; k <= (int)pos + 25; k++) {
    float d = ((float)k - pos) * px, q = 1.0f - anim_clamp((fabsf(d) - 180.0f) / 160.0f, 0, 1);
    int val = s->min + k * passo, maior = val % (passo * grupo) == 0;
    if (k < 0 || k > n || q < .01f) continue;
    gfx_cor((GfxRect){ cx + d - 1.0f - (maior ? .5f : 0), y - (maior ? 18 : 9), maior ? 3 : 2, maior ? 36 : 18 }, .04f, 1, 1, 1, a * q * (maior ? .84f : .38f));
    if (val == padrao) gfx_cor((GfxRect){ cx + d - 3, y + 24, 6, 6 }, .5f, 1, 1, 1, a * q * .74f);
    if (maior) { etvRotulo(i, val, b, sizeof b); ftv_texto(TXT_G20M, b, cx + d, y + 46, 90, 2, 0, .66f, a * q); }
  }
  gfx_cor((GfxRect){ cx - 2.5f, y - 28, 5, 56 }, .045f, ar, ag, ab, a);
  etvAjuda(cx, c.y + 250, a);
  if (vivo) {   // um clique leva a regua ao traco tocado
    for (int d = -1; d <= 1; d += 2)
      ponteiro_alvo(cx + 160 * d - 60, c.y + 8, 120, 76, NULL, etvReguaClique, d, i);
    sliderTw = (float)(s->max - s->min) / (float)passo * px; sliderTx = cx - pos * px;
    ponteiro_alvo(cx - 340, y - 40, 680, 100, NULL, ponteiroSlider, 0, 0);
  }
}
static void etvLista(int i, GfxRect c, float a, int vivo) {
  int n = etvListaN(i), vis = n > ETV_LIN_MAX ? ETV_LIN_MAX : n, nova = etv.topo < 0;
  int era = i == 6 ? etv.antes.borda : etv.antesFonte >= 0 ? TXT_FAMILIA_N + etv.antesFonte : etv.antes.familia;
  float x = c.x + c.w - ETV_W + 28.0f, w = ETV_W - 56.0f;
  float mola = ajustes_animacoes_reduzidas() ? 0 : NV_MOTION_FOCUS_K;
  // Centraliza uma vez. Se houver fontes importadas, rola so ao chegar a borda.
  etv.topo = plrRolaTopo(nova ? ctlSub - vis / 2 : etv.topo, ctlSub, n, vis);
  if (nova || !mola) etv.rol = (PlrRola){ .pos = (float)etv.topo };
  float rol = plrRola(&etv.rol, (float)etv.topo);
  GfxRecorteAnt rec = {0};
  if (rol != etv.topo) rec = plrRecorte((GfxRect){ x - 18, c.y + 14, w + 36, ETV_LIN_H * vis });
  for (int j = (int)rol; j < n && j < rol + vis; j++) {
    float f = foco_vivo_k(&etv.f[i], j, j == ctlSub, mola), t = ftv_tinta(f) / 255.0f;
    GfxRect r = { x, c.y + 14 + ETV_LIN_H * (j - rol), w, ETV_LIN_H };
    float cy = r.y + r.h * .5f;
    TxtLinha l;
    ftv_item_ini(r, f);
    ftv_linha(r, 20, f, a);
    if (i == 6) l = txt_linha(TXT_V2_LN_B, i18n(EST_BORDA[j]), 255, 255, 255, 255);
    else if (j >= TXT_FAMILIA_N) l = txt_linha_corta(TXT_G28B, legfontes_nome(j - TXT_FAMILIA_N), 255, 255, 255, 255, w - 100);
    else l = txt_linha_corta_familia(TXT_G28B, TXT_FAMILIAS_PT[j], 255, 255, 255, 255, w - 100, (TxtFamilia)j);
    txt_desenhar_tom(l, r.x + 24, cy - (float)l.h * .5f, t, t, t, a);
    if (j == era) ftv_icone("pl_check", r.x + w - 50, cy, 26, f, 1, a);
    ftv_item_fim();
    if (vivo) {
      float y = fmaxf(r.y, c.y + 14), fim = fminf(r.y + r.h, c.y + 14 + ETV_LIN_H * vis);
      if (fim > y) ponteiro_alvo(r.x, y, r.w, fim - y, NULL, ponteiroEscolherLista, j, 0);
    }
  }
  if (rol != etv.topo) gfx_recorte_voltar(rec);
  etvAjuda(x + w * .5f, c.y + 14 + ETV_LIN_H * vis + 32, a);
}
static void etvCorPt(int l, int c) { if (ctl >= 0) { etv.lin = l; etv.col = c; etvCorAplicar(); } }
static void etvCores(GfxRect c, float a, float dt, int vivo) {
  float x = c.x + c.w - ETV_W + 28.0f, w = ETV_W - 56.0f, cw = w / 12.0f, ch = 44.0f, y = c.y + 98.0f, k;
  int id = (etv.lin + 1) * 16 + etv.col;
  if (id != etv.celId) { etv.celId = id; etv.cel = .35f; }
  etv.cel = ajustes_animacoes_reduzidas() ? 1.0f : anim_mola(etv.cel, 1.0f, dt, 22.0f);
  k = etv.cel;
  for (int i = 0; i < VIDEO_LEG_NCORES; i++) {
    unsigned rgb = ctlVis == EST_COR_BORDA ? video_legenda_borda_rgb(i) : video_leg_cor_rgb(i);
    float cx = x + cw * (2 * i + 1), d = 54.0f + (etv.lin < 0 && etv.col == i ? 18.0f * k : 0.0f);
    if (rgb == 0) rgb = NV_C_SENSE_VEU >> 8;
    gfx_cor((GfxRect){ cx - d * .5f - 1, c.y + 50 - d * .5f - 1, d + 2, d + 2 }, .5f, 1, 1, 1, .13f * a);
    etvDisco(cx, c.y + 50, d, rgb, a);
    if (vivo) ponteiro_alvo(cx - cw, c.y + 10, cw * 2, 80, NULL, etvCorPt, -1, i);
  }
  for (int l = 0; l < 6; l++) for (int i = 0; i < 12; i++) {
    unsigned t = etvTom(l, i);
    GfxRect r = { x + cw * i, y + ch * l, cw + .6f, ch + .6f };
    plrui_amostra(r, 0, t, a);
    if (vivo) ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, etvCorPt, l, i);
  }
  if (etv.lin >= 0) {
    float g = 10.0f * k; unsigned t = etvTom(etv.lin, etv.col);
    GfxRect r = { x + cw * etv.col - g, y + ch * etv.lin - g, cw + 2 * g, ch + 2 * g };
    gfx_sombra_caixa(r, 14, 0, 6, 18, (unsigned)(.62f * a * 255));
    plrui_amostra(r, 14, t, a);
  }
  etvAjuda(x + w * .5f, c.y + 398, a);
}

static void etvCorpo(GfxRect c, float a) {
  Uint32 t = SDL_GetTicks();
  float dt = etv.t && t - etv.t < 200 ? (float)(t - etv.t) / 1000.0f : .016f;
  int solto = a > .99f && ponteiro_ativo();
  etv.t = t; if (dt > .05f) dt = .05f;
  if (foco[FX_COL_ESTILO] >= nEst()) foco[FX_COL_ESTILO] = nEst() > 0 ? nEst() - 1 : 0;
  if (ctlAnim < .995f) etvGrade(c, a * (1.0f - anim_clamp(ctlAnim * 2.2f, 0, 1)), dt, solto && ctlAnim < .01f);
  if (ctlAnim > .005f && ctlVis >= 0) {
    float ac = a * anim_clamp((ctlAnim - .35f) * 1.6f, 0, 1); int vivo = solto && ctl >= 0 && ctlAnim > .99f;
    switch (etvTipo(ctlVis)) {
      case ETV_REGUA: etvRegua(ctlVis, c, ac, vivo); break;
      case ETV_CORES: etvCores(c, ac, dt, vivo); break;
      case ETV_POS: { char v[64]; valorEstilo(5, v, sizeof v); ftv_texto(TXT_V2_LN_B, v, c.x + 28, c.y + 30, 160, 0, 0, 1, ac);
        etvAjuda(c.x + c.w - 172, c.y + 30, ac); break; }
      default: etvLista(ctlVis, c, ac, vivo); break;
    }
  }
}
// POSICAO: as setas ficam na propria legenda e os 8 niveis, ao lado dela.
static void etvPosicao(float a) {
  const VideoLegendaEstilo *e = player_leg_estilo();
  float cx = NV_VTELA_W * .5f, base, topo, p = ctlFrac * 7.0f;
#define ETV_BASE(P) ((P) >= 3.0f ? 1000.0f - ((P) - 3.0f) * 48.0f : 1000.0f + (3.0f - (P)) * 20.0f)
  base = ETV_BASE(p); topo = base - 2.0f * (58.0f * (float)e->tamanho / 120.0f + video_leg_espaco(e));
  gfx_icone((GfxRect){ cx - 20, topo - 46, 40, 40 }, "aj_chevron-up", 1, 1, 1, a * (e->posicao < 7 ? 1 : .28f));
  gfx_icone((GfxRect){ cx - 20, fminf(base + 6, 1038), 40, 40 }, "aj_chevron-down", 1, 1, 1, a * (e->posicao > 0 ? 1 : .28f));
  for (int k = 0; k < 8; k++) {
    float q = 1.0f - anim_clamp(fabsf(p - k), 0, 1), w = 16.0f + 22.0f * q, y = ETV_BASE((float)k) - 50.0f;
    gfx_cor((GfxRect){ 1438 - w, y - 1.0f, w, 5 }, .5f, 0, 0, 0, a * .45f);
    gfx_cor((GfxRect){ 1438 - w, y - 2.0f, w, 4 }, .5f, 1, 1, 1, a * (.72f + .28f * q));
  }
#undef ETV_BASE
}
