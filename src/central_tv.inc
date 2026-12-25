// MAIS CONTROLES NO PLAYER DA TV (Fluxo 11, 26/12/2026). Incluido por central.c. Os mesmos
// atalhos da pessoa, no desenho das folhas: o que toca num cartao, um cartao por ajuste e as
// acoes em linhas. `foco` continua sendo o indice de botoes(); so a ordem na tela muda.
#define CTV_W 760.0f
#define CTV_TETO 936.0f
typedef struct { int i, lin; GfxRect r; } CtvCel;
static FtvMola ctvM[CENTRAL_MAX + 3], ctvE[CENTRAL_MAX + 3], ctvC[32];
static float ctvRol, ctvVRol;
static int ctvLigada(void) { return player_aberto() && player_osd_novo() && layout_tv_ativo(); }
static int ctvMontar(CtvCel *c, float *alt, float *fio) {
  int op[CENTRAL_MAX + 2], item[CENTRAL_MAX + 2], n = botoes(op, item), k = 0, lin = 0, col = 0; char t[96], m[96];
  float y = 12.0f;
  if (tocando(t, sizeof t, m, sizeof m)) y += 200.0f;
  for (int i = 0; i < n; i++) if (op[i] >= 0) {
    c[k++] = (CtvCel){ i, lin, { 28.0f + col * 358.0f, y, 346, 104 } };
    if (col++) { col = 0; lin++; y += 116; }
  }
  if (col) { c[k - 1].r.w = 704; lin++; y += 116; }   // o que sobra ocupa a fileira
  *fio = y; y += 12;
  for (int i = 0; i <= n; i++) if (i == n || op[i] < 0) {
    if (i < n && origemOpcoes && (op[i] == CC_OP_ESTAT || op[i] == CC_OP_PLAYINFO)) continue;   // ja estao em Opcoes
    c[k++] = (CtvCel){ i, lin++, { 28, y, 704, 64 } }; y += 64;
  }
  *alt = y + 52.0f;   // a linha do perfil, rede e versao
  return k;
}
static int ctvAchar(const CtvCel *c, int n) { for (int j = 0; j < n; j++) if (c[j].i == foco) return j; return 0; }
static float ctvAltura(void) {
  CtvCel c[CENTRAL_MAX + 3]; float h, f;
  if (escolhendoCor) return 250.0f;
  if (editando) { int it[64], m = ofertas(it); return 12.0f + 60.0f * (m < 13 ? m : 13) + 24.0f; }
  ctvMontar(c, &h, &f);
  return h < CTV_TETO ? h : CTV_TETO;
}
static int ctvMover(SDL_Keycode k) {
  CtvCel c[CENTRAL_MAX + 3]; float h, f; int n = ctvMontar(c, &h, &f), j = ctvAchar(c, n), alvo = -1;
  if (k == SDLK_LEFT || k == SDLK_RIGHT) { int d = k == SDLK_RIGHT ? 1 : -1; if (j + d >= 0 && j + d < n && c[j + d].lin == c[j].lin) alvo = j + d; }
  else if (k == SDLK_UP || k == SDLK_DOWN) {
    int lin = c[j].lin + (k == SDLK_DOWN ? 1 : -1); float melhor = 1e9f;
    for (int q = 0; q < n; q++) if (c[q].lin == lin) { float d = fabsf(c[q].r.x - c[j].r.x); if (d < melhor) { melhor = d; alvo = q; } }
  } else return 0;
  if (alvo >= 0) foco = c[alvo].i;
  return 1;
}
// Interruptor: o botao anda junto com a mola do valor.
static void ctvChave(float x, float yc, float lig, float f, float a) {
  float t = ftv_tinta(f) / 255.0f, L = anim_clamp(lig, 0, 1), v = ftv_tinta(f) > 128 ? .08f : .97f;
  gfx_cor((GfxRect){ x, yc - 16, 58, 32 }, .5f, t, t, t, a * (.20f + .74f * L));
  gfx_cor((GfxRect){ x + 4 + 26 * lig, yc - 12, 24, 24 }, .5f, t + (v - t) * L, t + (v - t) * L, t + (v - t) * L, a);
}
static void ctvEdicao(GfxRect c, float X, float a) {
  int it[64], m = ofertas(it), vis = m < 13 ? m : 13; float jan = 60.0f * vis, alvo = ctvRol, topo = c.y + 12;
  if (focoEd * 60.0f - 60 < alvo) alvo = focoEd * 60.0f - 60;
  if (focoEd * 60.0f + 120 > alvo + jan) alvo = focoEd * 60.0f + 120 - jan;
  if (alvo > m * 60.0f - jan) alvo = m * 60.0f - jan;
  if (alvo < 0) alvo = 0;
  anim_mola_exata(&ctvRol, &ctvVRol, alvo, quadroDt, 11.5f, 1.0f);
  { GfxRecorteAnt rec = gfx_recorte_dentro(c.x, topo - 4, c.w, jan + 8);
    for (int j = 0; j < m; j++) {
      const CentralItem *q = central_catalogo(it[j]); int op = opCatalogo(q);
      GfxRect r = { X + 28, topo + j * 60.0f - ctvRol, 704, 56 }; float f, cy = r.y + 28;
      ftv_foco(&ctvE[j], j == focoEd, quadroDt); f = ctvE[j].x;
      if (r.y + r.h < topo - 8 || r.y > topo + jan + 8) continue;
      if (aberta && a > .5f && ponteiro_ativo()) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, topo, topo + jan, ptFoco, ptOk, j, 1);
      ftv_item_ini(r, f); ftv_linha(r, 20, f, a);
      ftv_icone(q->icone, r.x + 22, cy, 26, f, 1, a);
      ftv_texto(TXT_V2_LN, i18n(op == CC_OP_CELULAR ? q->curto : ajustes_rapido_rotulo(op)), r.x + 72, cy, 520, 0, f, 1, a);
      if (centrallista_tem(&lista, it[j])) ftv_icone("pl_check", r.x + r.w - 48, cy, 26, f, 1, a); else ftv_icone("aj_plus", r.x + r.w - 47, cy, 24, f, .42f, a);
      ftv_item_fim();
    }
    gfx_recorte_voltar(rec); }
}
static void ctvCores(GfxRect c, float X, float a) {
  int n = ajustes_rapido_cor_n(), atual = ajustes_rapido_cor_atual(); float vao = (704.0f - CC_COR_COLS * 56.0f) / (CC_COR_COLS - 1);
  if (focoCor >= n) focoCor = n - 1;
  for (int pass = 0; pass < 2; pass++) for (int i = 0; i < n && i < 32; i++) {
    float r, g, b, f, d; unsigned tinta = ajustes_rapido_cor(i, &r, &g, &b); float cx = X + 28 + (i % CC_COR_COLS) * (56 + vao) + 28, cy = c.y + 48 + (i / CC_COR_COLS) * 76.0f;
    if ((i == focoCor) != pass) continue;
    ftv_foco(&ctvC[i], i == focoCor, quadroDt); f = ctvC[i].x; d = 52 * (1 + .30f * f);
    if (f > .01f) gfx_sombra_caixa((GfxRect){ cx - d / 2, cy - d / 2, d, d }, d / 2, 0, 10, 24, (unsigned)(.55f * anim_clamp(f, 0, 1) * a * 255));
    gfx_cor((GfxRect){ cx - d / 2, cy - d / 2, d, d }, .5f, r, g, b, a);
    if (i == atual) gfx_icone((GfxRect){ cx - 14, cy - 14, 28, 28 }, "aj_check", GFX_RGB_NORMALIZADO(tinta), a);
    if (aberta && a > .5f && ponteiro_ativo()) ponteiro_alvo(cx - 30, cy - 34, 60, 68, ptFoco, ptOk, i, 2);
  }
  { float w = ftv_texto(TXT_V2_LN_B, i18n(ajustes_rapido_cor_nome(focoCor)), X + 36, c.y + 202, 480, 0, 0, 1, a); if (focoCor == atual) ftv_texto(TXT_G22M, i18n("Atual"), X + 52 + w, c.y + 202, 180, 0, 0, .66f, a); }
}
static void corpoCentralTv(GfxRect c, float a, void *u) {
  CtvCel q[CENTRAL_MAX + 3]; int op[CENTRAL_MAX + 2], item[CENTRAL_MAX + 2], nb = botoes(op, item), n, sel; float alt, fio, X = c.x + c.w - CTV_W, max, alvo, Y; char t[96], m[96];
  (void)u;
  if (a < .01f) return;
  if (aberta && a > .5f && ponteiro_ativo()) { ponteiro_camada(); ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, ptFora, 0, 0); ponteiro_alvo(c.x, c.y - 64, c.w, c.h + 64, NULL, NULL, 0, 0); }
  if (escolhendoCor) { ctvCores(c, X, a); return; }
  if (editando) { ctvEdicao(c, X, a); return; }
  n = ctvMontar(q, &alt, &fio); sel = ctvAchar(q, n); foco = q[sel].i;
  max = alt - c.h; alvo = ctvRol;
  if (q[sel].r.y - 130 < alvo) alvo = q[sel].r.y - 130;
  if (q[sel].r.y + q[sel].r.h + 130 > alvo + c.h) alvo = q[sel].r.y + q[sel].r.h + 130 - c.h;
  if (alvo > max) alvo = max;
  if (alvo < 0 || sel < 2) alvo = 0;
  anim_mola_exata(&ctvRol, &ctvVRol, alvo, quadroDt, 11.5f, 1.0f);
  Y = c.y - ctvRol;
  { GfxRecorteAnt rec = gfx_recorte_dentro(c.x, c.y + 2, c.w, c.h - 2);
    if (tocando(t, sizeof t, m, sizeof m)) {
      GfxRect r = { X + 28, Y + 12, 704, 188 }; const CatItem *ci = cat_item(player_indice()); const char *ep = player_linha_episodio(); int est, k = estatvivo_kbps(&est); float x = r.x + 322; char b[96]; float mx = x;
      ftv_cartao(r, 24, 0, 0, a);
      ftv_foto((GfxRect){ r.x + 14, r.y + 14, 284, 160 }, 16, ci ? ci->backdrop : "", a);
      ftv_texto(TXT_G22M, i18n("Tocando agora"), x, r.y + 34, 360, 0, 0, .66f, a);
      ftv_texto(TXT_G28B, t, x, r.y + 70, 360, 0, 0, 1, a);
      if (ep && ep[0]) ftv_texto(TXT_G20M, ep, x, r.y + 104, 360, 0, 0, .66f, a);
      { int R = video_altura() >= 1600 ? FMT_4K : video_altura() >= 900 ? FMT_1080 : video_altura() >= 600 ? FMT_720 : video_altura() > 0 ? FMT_SD : -1; const char *h = video_hdr();
        int H = !h ? -1 : !strcmp(h, "DolbyVision") ? FMT_DV : !strcmp(h, "HDR10+") ? FMT_HDR10P : !strcmp(h, "HDR10") ? FMT_HDR10 : !strcmp(h, "HLG") ? FMT_HLG : -1;
        if (R >= 0) mx += marca_linha_tinta((FormatoMarca)R, mx, r.y + 146, 17, .95f, a) + 18;
        if (H >= 0) mx += marca_linha_tinta((FormatoMarca)H, mx, r.y + 146, 17, .95f, a) + 18;
        if (video_tem_atmos() && mx - x < 240) mx += marca_linha_tinta(FMT_ATMOS, mx, r.y + 146, 17, .95f, a) + 18; }
      if (k >= 0 && mx - x < 230) { char v[24], f[48]; ev_fmt_mbps(v, sizeof v, k, idioma_ponto_decimal(ajustes_idioma()) ? '.' : ','); snprintf(f, sizeof f, i18n("%s Mbps agora"), v); snprintf(b, sizeof b, "%s%s", est ? "\xe2\x89\x88 " : "", f); ftv_texto(TXT_G20M, b, mx, r.y + 146, r.x + r.w - 20 - mx, 0, 0, .74f, a); }
    }
    gfx_cor((GfxRect){ X + 36, Y + fio, 688, 1 }, 0, 1, 1, 1, .08f * a);
    for (int j = 0; j < n; j++) ftv_foco(&ctvM[q[j].i], j == sel, quadroDt);
    for (int pass = 0; pass < 2; pass++) for (int j = 0; j < n; j++) {
      int i = q[j].i; float f = ctvM[i].x; GfxRect r = { X + q[j].r.x, Y + q[j].r.y, q[j].r.w, q[j].r.h }; float cy = r.y + r.h * .5f;
      if ((j == sel) != pass || r.y + r.h < c.y - 10 || r.y > c.y + c.h + 10) continue;
      if (aberta && a > .5f && ponteiro_ativo()) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, c.y, c.y + c.h, ptFoco, ptOk, i, 0);
      ftv_item_ini(r, f);
      if (i < nb && op[i] >= 0) {
        const CentralItem *ct = central_catalogo(item[i]); int lig = ajustes_rapido_ligado(op[i]); float dir = r.x + r.w - 22, tw = r.w - 44 - 78;
        const char *no = i18n(ct->curto), *vl = lig >= 0 ? i18n(lig ? "Ligado" : "Desligado") : i18n(ajustes_rapido_valor(op[i]));
        ftv_cartao(r, 24, f, 5, a);
        ftv_texto(TXT_G22M, no, r.x + 22, r.y + 33, tw, 0, f, .70f, a);
        ftv_texto((float)txt_largura(TXT_V2_LN_B, vl) <= tw ? TXT_V2_LN_B : TXT_G22M, vl, r.x + 22, r.y + 69, tw, 0, f, 1, a);
        if (op[i] == AJ_RAPIDO_COR) { float R, G, B; ajustes_acento_marca(&R, &G, &B); gfx_cor((GfxRect){ dir - 48, cy - 24, 48, 48 }, .5f, R, G, B, a); }
        else if (lig >= 0) ctvChave(dir - 58, cy, animLig[i], f, a);
        else ftv_icone(ct->icone, dir - 44, cy, 40, f, .86f, a);
      } else {
        const char *ic = "pl_pencil", *no = "Editar atalhos", *val = "";
        if (i < nb && op[i] == CC_OP_ESTAT) { ic = "aj_gauge"; no = "Estatísticas"; }
        else if (i < nb && op[i] == CC_OP_PLAYINFO) { ic = "aj_info"; no = "Informações de reprodução"; }
        else if (i < nb) { CompDispositivo d[COMP_MAX_DISPOSITIVOS]; ic = "aj_smartphone"; no = "Celular"; val = i18n(companion_conectado_n() > 0 ? "Conectado" : companion_dispositivos(d, COMP_MAX_DISPOSITIVOS) > 0 ? "Chamar" : "Parear"); }
        else ic = "aj_sliders-horizontal";
        ftv_linha(r, 24, f, a);
        ftv_icone(ic, r.x + 22, cy, 28, f, 1, a);
        ftv_texto(TXT_V2_LN, i18n(no), r.x + 72, cy, 420, 0, f, 1, a);
        ftv_icone("pl_chevron-right", r.x + r.w - 46, cy, 24, f, .66f, a);
        ftv_texto(TXT_G22M, val, r.x + r.w - 60, cy, 220, 1, f, .66f, a);
      }
      ftv_item_fim();
    }
    if (aviso[0] && (Sint32)(avisoAte - SDL_GetTicks()) > 0) ftv_texto(TXT_G20M, i18n(aviso), X + 36, Y + alt - 28, 688, 0, 0, .95f, a);
    else linhaInfo(X + 36, Y + alt - 28, 688, a);
    gfx_recorte_voltar(rec); }
}
