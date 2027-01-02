// QUANDO FALTA MUSICA OU RESENHA, a outra parte fica com a tela (29/12,
// fluxo-detalhes.pen "Quando falta algo"). Incluido por corrida.inc.
static void cbCorBotoesResenha(float x, float y, float a) {
  static char dono;
  char util[64];
  const char *ico[3] = { "aj_book-open", "aj_thumbs-up", "aj_pencil" };
  static const int ID[3] = { CB_RE_LER, CB_RE_UTIL, CB_RE_ESCREVER };
  int i;
  cbReUtil(cbCorReFoco, util, sizeof util);
  { const char *rot[3] = { i18n("Ler resenha"), util, i18n("Escrever resenha") };
    for (i = 0; i < 3; i++) x += cbCorBotao(x, y, ico[i], rot[i], foco_vivo(&dono, i, cbZona == CR_ACOES && cbCorReAcao == ID[i]), a) + 12.0f; }
}
static void cbCorSoResenhas(int nre, float a) {
  static char dono;
  int i, q = 0, soma = 0, hist[5] = { 0 }, maior = 1, ini;
  char s[64];
  float cr, cg, cb;
  const int mais = (int)(CR_FOLGA * 0.5f / 46.0f);   // linhas a mais em cada leitura
  const float alt = 312.0f + 46.0f * (float)mais;
  cbCorTom(0, &cr, &cg, &cb);
  if (cbCorReFoco >= nre) cbCorReFoco = nre - 1;
  cbCorTitulo(i18n("Resenhas"), CR_TP(128.0f), a);
  for (i = 0; i < nre; i++) {
    int n = extras_comentario_nota(i), k;
    if (n <= 0) continue;
    soma += n; q++;
    k = (n - 1) / 2; if (k > 4) k = 4;
    if (++hist[k] > maior) maior = hist[k];
  }
  gfx_cor((GfxRect){ CR_X, CR_TP(188.0f), 520.0f, 2.0f * alt + 16.0f }, 28.0f / (2.0f * alt + 16.0f), 1, 1, 1, 0.08f * a);
  if (q) {
    badge_nota_texto(s, sizeof s, (soma * 10 + q / 2) / q);
    cbTexto(TXT_V2_NUM150, s, NV_C_GLASS_FG, CR_XE(136.0f), CR_TP(236.0f), a);
    cbTexto(TXT_CB_24M, i18n("de 10"), NV_C_GLASS_FG_62, CR_XE(152.0f) + cbTextoLarg(TXT_V2_NUM150, s), CR_TP(344.0f), a);
    cbCorEstrelas((soma + q / 2) / q, CR_XE(140.0f), CR_TP(460.0f), a);
    snprintf(s, sizeof s, i18n("média de %d resenhas"), q);
    cbTexto(TXT_CB_22M, s, NV_C_GLASS_FG_62, CR_XE(136.0f), CR_TP(516.0f), a);
    for (i = 0; i < 5; i++) {
      float y = CR_TP(580.0f) + (float)i * 40.0f;
      snprintf(s, sizeof s, "%d", 5 - i);
      cbTexto(TXT_CB_18S, s, NV_C_GLASS_FG_62, CR_XE(136.0f), y - 4.0f, a);
      gfx_cor((GfxRect){ CR_XE(166.0f), y + 4.0f, 360.0f, 10.0f }, 0.5f, 1, 1, 1, 0.12f * a);
      if (hist[4 - i]) gfx_cor((GfxRect){ CR_XE(166.0f), y + 4.0f, 360.0f * (float)hist[4 - i] / (float)maior, 10.0f }, 0.5f, cr, cg, cb, a);
      snprintf(s, sizeof s, "%d", hist[4 - i]);
      cbCorDir(TXT_CB_18S, s, NV_C_GLASS_FG_62, CR_XE(576.0f), y - 4.0f, a);
    }
  } else cbTexto(TXT_CB_22M, i18n("Sem nota nas resenhas"), NV_C_GLASS_FG_62, CR_XE(136.0f), CR_TP(236.0f), a);
  // Duas leituras grandes por vez.
  ini = cbCorReFoco > 0 ? cbCorReFoco - 1 : 0;
  if (ini > nre - 2) ini = nre > 2 ? nre - 2 : 0;
  for (i = 0; i < 2 && ini + i < nre; i++) {
    int k = ini + i, nota = extras_comentario_nota(k);
    GfxRect r = { CR_XE(648.0f), CR_TP(188.0f) + (float)i * (alt + 16.0f), CR_DIR - CR_XE(648.0f), alt };
    float f = foco_vivo(&dono, k, cbZona == CR_CARDS && k == cbCorReFoco);
    const char *quem = extras_comentario_usuario(k);
    char d[96];
    BtAntes ant = bt_ergue(r, 28.0f, f, MOVF_BOTAO, a);
    float w;
    gfx_cor(r, 28.0f / r.h, 1, 1, 1, (k == cbCorReFoco ? anim_mistura(0.13f, 0.19f, f) : 0.08f) * a);
    w = cbCorCorta(TXT_CB_22B, quem && quem[0] ? quem : "Trakt", NV_C_GLASS_FG_66, r.x + 48.0f, r.y + 36.0f, 600.0f, a);
    if (nota > 0) cbCorEstrelas(nota, r.x + 68.0f + w, r.y + 40.0f, a);
    cbReTrecho(k, r.x + 48.0f, r.y + 84.0f, TXT_CB_32B, r.w - 96.0f, 46.0f, 0.0f, 3 + mais, a);
    cbReQuando(k, d, sizeof d);
    cbCorCorta(TXT_CB_20M, d, NV_C_GLASS_FG_62, r.x + 48.0f, r.y + r.h - 60.0f, 1000.0f, a);
    movfoco_fio_imagem(r, 28.0f, 9.0f, f * a);
    bt_fim(ant);
  }
  cbCorBotoesResenha(CR_XE(648.0f), CR_TP(864.0f) + 92.0f * (float)mais, a);
}
static void cbCorSoMusica(const MusAlbum *al, float a) {
  static char dono, donoF, donoE;
  int i, k, atual = musicaui_previa_atual(), toca, ini, min = 0, na = 0;
  int quem[8];
  const int nf = 6 + (int)(CR_FOLGA / 60.0f);   // faixas a vista
  float frac = 0.0f, x = CR_XE(620.0f), cr, cg, cb;
  char l[220];
  cbCorTom(0, &cr, &cg, &cb);
  if (atual >= 0) cbMuFaixa = atual;
  if (cbMuFaixa >= al->n) cbMuFaixa = 0;
  toca = atual >= 0 && !musicaui_previa_pausada();
  if (atual >= 0) frac = anim_clamp((float)(musicaui_previa_pos() / 30.0), 0.0f, 1.0f);
  cbCorTitulo(i18n("Música"), CR_TP(128.0f), a);
  cbCorDisco(al, (GfxRect){ CR_XE(232.0f), CR_TP(204.0f), 328.0f, 328.0f }, a);
  { GfxRect capa = { CR_X, CR_TP(188.0f), 360.0f, 360.0f };
    gfx_sombra_caixa(capa, 24.0f, 0, 16, 36, movfoco_cor(0, 0, 0, 0.45f * a));
    cbRetrato(al->capa, capa, 24.0f, a); }
  snprintf(l, sizeof l, i18n("Faixa %d de %d"), cbMuFaixa + 1, al->n);
  snprintf(l + strlen(l), sizeof l - strlen(l), " \xc2\xb7 %s", al->faixa[cbMuFaixa].artista[0] ? al->faixa[cbMuFaixa].artista : al->artista);
  cbCorCorta(TXT_CB_20M, l, NV_C_GLASS_FG_62, x, CR_TP(212.0f), 600.0f, a);
  cbCorCorta(TXT_CB_40B, al->faixa[cbMuFaixa].titulo, NV_C_GLASS_FG, x, CR_TP(244.0f), 600.0f, a);
  cbCorCorta(TXT_CB_22R, al->titulo, NV_C_GLASS_FG_66, x, CR_TP(310.0f), 600.0f, a);
  cbCorOnda(x, CR_TP(354.0f), frac, toca, a);
  cbTexto(TXT_CB_19M, i18n("Prévia  ·  0:30"), NV_C_GLASS_FG_62, x, CR_TP(416.0f), a);
  { const char *ico[4] = { "aj_skip-back", toca ? "aj_pause" : "aj_play", "aj_skip-forward", "aj_list-music" };
    float bx = x;
    for (i = 0; i < 4; i++) bx += bt(bx, CR_TP(460.0f), BT_ACAO, ico[i], NULL, NULL, 0, NULL, foco_vivo(&dono, i, cbZona == CR_PLAYER && cbMuFoco == i), BT_PAGINA, a) + 10.0f;
    { const char *m = extras_caminho_marca_nome("apple-music-ouca");
      GLuint tm = m[0] ? tex_obter(m) : 0;
      float asp = tm ? tex_aspecto(m) : 4.64f, bw = 26.0f * (asp > 0 ? asp : 4.64f), fo = foco_vivo(&dono, 4, cbZona == CR_PLAYER && cbMuFoco == 4);
      GfxRect b = { bx, CR_TP(460.0f), bw + 40.0f, BT_ACAO };
      BtAntes ant = bt_fundo(b, b.h * 0.5f, 0, 0.0f, BT_PAGINA, a);
      if (fo > 0.0f) gfx_anel(b, 0.5f, NV_FOCUS_RING_W, GFX_TOK_RGB(NV_C_GLASS_FG), a * fo);
      if (tm) { gfx_tex_aspect_atual = 0.0f; gfx_rect((GfxRect){ bx + 20.0f, CR_TP(475.0f), bw, 26.0f }, tm, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, a); }
      bt_fim(ant); } }
  // As faixas (seis a 100%) com artista e duracao.
  ini = cbZona == CR_FAIXAS ? cbCorFx - (nf - 1) : cbMuFaixa - (nf - 1);
  if (ini < 0) ini = 0;
  for (i = 0; i < nf && ini + i < al->n; i++) {
    GfxRect r = { CR_XD(1284.0f), CR_TP(188.0f) + (float)i * 60.0f, 540.0f, 56.0f };
    float fo;
    unsigned tinta, apoio;
    k = ini + i;
    fo = foco_vivo(&donoF, k, cbZona == CR_FAIXAS && k == cbCorFx);
    tinta = fo > 0.5f ? NV_C_GLASS_BG : NV_C_GLASS_FG;
    apoio = fo > 0.5f ? NV_C_GLASS_BG : NV_C_GLASS_FG_62;
    if (k == cbMuFaixa) gfx_cor(r, 16.0f / r.h, 1, 1, 1, 0.12f * a * (1.0f - fo));
    if (fo > 0.004f) gfx_cor(r, 16.0f / r.h, GFX_TOK_RGB(NV_C_GLASS_FG), a * fo);
    snprintf(l, sizeof l, "%d", k + 1);
    cbTexto(TXT_CB_19M, l, k == cbMuFaixa && fo <= 0.5f ? cbRgb((float[]){ cr, cg, cb }, 1.0f) : apoio, r.x + 20.0f, r.y + 16.0f, a);
    cbCorCorta(TXT_CB_20B, al->faixa[k].titulo, tinta, r.x + 62.0f, r.y + 5.0f, 390.0f, a);
    cbCorCorta(TXT_CB_18S, al->faixa[k].artista[0] ? al->faixa[k].artista : al->artista, apoio, r.x + 62.0f, r.y + 31.0f, 390.0f, a);
    if (al->faixa[k].dur > 0) { snprintf(l, sizeof l, "%d:%02d", al->faixa[k].dur / 60, al->faixa[k].dur % 60); cbCorDir(TXT_CB_18S, l, apoio, r.x + r.w - 16.0f, r.y + 18.0f, a); }
  }
  // Encarte: quem mais canta, cada artista com a primeira faixa dele.
  for (i = 0; i < al->n; i++) {
    min += al->faixa[i].dur;
    if (i < nf || na >= 8 || !al->faixa[i].artista[0] || !strcmp(al->faixa[i].artista, al->artista)) continue;
    for (k = 0; k < na && strcmp(al->faixa[quem[k]].artista, al->faixa[i].artista); k++) {}
    if (k == na) quem[na++] = i;
  }
  gfx_cor((GfxRect){ CR_X, CB_Y(612.0f), CR_LARG, 1.0f }, 0, 1, 1, 1, 0.12f * a);
  if (na) {
    cbTexto(TXT_CB_24B, i18n("Encarte"), NV_C_GLASS_FG, CR_X, CB_Y(644.0f), a);
    cbTexto(TXT_CB_19M, i18n("quem mais canta na trilha"), NV_C_GLASS_FG_62, CR_X + cbTextoLarg(TXT_CB_24B, i18n("Encarte")) + 20.0f, CB_Y(649.0f), a);
  } else if (al->n > nf) {
    // Trilha de um so artista: o encarte continua a lista de faixas.
    cbTexto(TXT_CB_24B, i18n("Mais da trilha"), NV_C_GLASS_FG, CR_X, CB_Y(644.0f), a);
    for (i = nf; i < al->n && i < nf + 20; i++) {
      float px = CR_X + (float)((i - nf) / 5) * 440.0f, py = CB_Y(700.0f) + (float)((i - nf) % 5) * 42.0f;
      snprintf(l, sizeof l, "%d", i + 1);
      cbTexto(TXT_CB_19M, l, NV_C_GLASS_FG_62, px, py, a);
      cbCorCorta(TXT_CB_20M, al->faixa[i].titulo, NV_C_GLASS_FG_88, px + 44.0f, py, 366.0f, a);
    }
  }
  for (i = 0; i < na; i++) {
    float px = CR_X + (float)(i % 4) * 440.0f, py = CB_Y(704.0f) + (float)(i / 4) * 88.0f;
    gfx_cor((GfxRect){ px, py, 60.0f, 60.0f }, 0.5f, GFX_TOK_RGB(NV_C_CORRIDA_C_0C0D10), a);
    cbRetrato(al->capa, (GfxRect){ px + 13.0f, py + 13.0f, 34.0f, 34.0f }, 17.0f, a);
    gfx_cor((GfxRect){ px + 27.0f, py + 27.0f, 6.0f, 6.0f }, 0.5f, GFX_TOK_RGB(NV_C_CORRIDA_C_0C0D10), a);
    cbCorCorta(TXT_CB_21B, al->faixa[quem[i]].artista, NV_C_GLASS_FG, px + 80.0f, py + 6.0f, 320.0f, a);
    cbCorCorta(TXT_CB_18S, al->faixa[quem[i]].titulo, NV_C_GLASS_FG_62, px + 80.0f, py + 36.0f, 320.0f, a);
  }
  if (min > 0) snprintf(l, sizeof l, i18n("%d faixas \xc2\xb7 %d min"), al->n, (min + 30) / 60);
  else snprintf(l, sizeof l, i18n("%d faixas"), al->n);
  cbTexto(TXT_CB_19M, l, NV_C_GLASS_FG_62, CR_X, CB_Y(928.0f), a);
  cbCorBotao(CR_X, CB_Y(966.0f), "aj_pencil", i18n("Escrever a primeira resenha"), foco_vivo(&donoE, 0, cbZona == CR_ACOES), a);
}
