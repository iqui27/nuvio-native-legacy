// FONTES NO PLAYER DA TV (Fluxo 11, 26/12/2026). Incluido por streams.c. So o desenho: ordem,
// filtros, segurar OK e as janelas de detalhe seguem os de sempre. A linha diz o formato em
// marcas de vetor; a que tem foco cresce e mostra o arquivo e se cabe na conexao.
#define FTV_FECHADA 72.0f
#define FTV_ABERTA 188.0f
static int fonTvTexto(const Stream *s) { return s->badges ? 0 : 1; }
// Uma fileira de marcas; `cap` e a altura das maiusculas. Devolve a largura.
static float fonTvMarcas(const Stream *s, float x, float yc, float cap, float max, int res, float f, float a) {
  static const struct { const char *id; int m; const char *t; int g; } M[] = {   // g: um so por grupo
    { "v-dv", FMT_DV, 0, 1 }, { "a-atmos-dv", FMT_DV, 0, 1 }, { "a-truehd-dv", FMT_DV, 0, 1 }, { "a-dd-dv", FMT_DV, 0, 1 },
    { "v-hdr10plus", FMT_HDR10P, 0, 1 }, { "v-hdr10", FMT_HDR10, 0, 1 }, { "v-hlg", FMT_HLG, 0, 1 }, { "v-hdr", FMT_HDR, 0, 1 },
    { "v-imax-enhanced", FMT_IMAX_ENH, 0, 2 }, { "v-imax", FMT_IMAX, 0, 2 },
    { "q-remux", FMT_REMUX, 0, 3 }, { "q-bluray", -1, "BluRay", 3 }, { "q-webdl", -1, "WEB-DL", 3 }, { "q-webrip", -1, "WEBRip", 3 },
    { "a-atmos", FMT_ATMOS, 0, 4 }, { "a-atmos-dv", FMT_ATMOS, 0, 4 }, { "a-dtsx", FMT_DTSX, 0, 4 }, { "a-truehd", FMT_TRUEHD, 0, 4 }, { "a-truehd-dv", FMT_TRUEHD, 0, 4 },
    { "a-dtshdma", FMT_DTSHD, 0, 4 }, { "a-dtshd", FMT_DTSHD, 0, 4 }, { "a-dts", FMT_DTS, 0, 4 }, { "a-ddp", FMT_DDP, 0, 4 }, { "a-dd", FMT_DD, 0, 4 }, { "a-dd-dv", FMT_DD, 0, 4 },
    { "c-71", -1, "7.1", 5 }, { "c-61", -1, "6.1", 5 }, { "c-51", -1, "5.1", 5 }, { "c-20", -1, "2.0", 5 },
    { "co-av1", FMT_AV1, 0, 6 }, { "co-x265", FMT_HEVC, 0, 6 }, { "co-x264", FMT_AVC, 0, 6 } };
  float x0 = x, t = ftv_tinta(f) / 255.0f, vao = cap * 1.05f; int visto = 0, n = 0;
  TxtEstilo est = cap > 17.0f ? TXT_G23B : TXT_LOG_19B;
  if (res) { int r = grupoRes(s) / 2, m = r == 0 ? FMT_4K : r == 1 ? FMT_1080 : r == 2 ? FMT_720 : FMT_SD;
    if (s->altura > 0 || (s->badges & (badges_bit("r-4k") | badges_bit("r-1080") | badges_bit("r-720")))) { x += marca_linha_tinta((FormatoMarca)m, x, yc, cap, t, a) + vao; n++; } }
  for (size_t i = 0; i < sizeof M / sizeof *M; i++) {
    float w; uint64_t b = badges_bit(M[i].id); int tem = (s->badges & b) != 0;
    if (!strcmp(M[i].id, "v-dv") && s->dolbyVision) tem = 1;
    if (!strcmp(M[i].id, "a-atmos") && s->dolbyAtmos) tem = 1;
    if (!b && !tem) continue;
    if (!res && M[i].g == 1) continue;   // na linha aberta a imagem ja esta escrita no titulo
    if (!tem || (visto >> M[i].g & 1)) continue;
    if (M[i].g == 6 && n > 4) continue;   // o codec so quando sobra lugar
    w = M[i].m >= 0 ? marca_linha_largura((FormatoMarca)M[i].m, cap) : (float)txt_largura(est, M[i].t);
    if (x + w - x0 > max) break;
    if (M[i].m >= 0) marca_linha_tinta((FormatoMarca)M[i].m, x, yc, cap, t, a); else ftv_texto(est, M[i].t, x, yc, w + 4, 0, f, 1, a);
    x += w + vao; visto |= 1 << M[i].g; n++;
  }
  return n ? x - x0 - vao : 0.0f;
}
// Os selos como a pessoa escolheu em Ajustes (pacote importado ou coloridos); senao, as marcas.
static float fonTvSelos(const Stream *s, float x, float yc, float h, float max, int res, float f, float a) {
  if (selosPacoteVisiveis((Stream *)s) && (selospacote_ativo() >= 0 || ajustes_selos_coloridos()))
    return desenharSelosPacote(s, x, yc - h * .5f, max, h, a, ftv_tinta(f) / 255.0f, 1);
  return fonTvMarcas(s, x, yc, h * .70f, max, res, f, a);
}
static const char *fonTvNota(int i, char *b, size_t n) {
  const Stream *s = &lista[i];
  if (!canalFolha && stream_vod_falhou_ha(i) >= 0) { snprintf(b, n, i18n("falhou há %d min"), (int)(stream_vod_falhou_ha(i) / 60)); return b; }
  if (i == atual) return i18n("Reproduzindo agora");
  if (i == preferida) return i18n("Sua escolha anterior");
  if (audioext_marcada(s->url)) return i18n("Áudio");
  if (fitPesada(i)) return i18n("Acima da conexão");
  if (s->foraCache && !cacheConfirmado(s)) return i18n("Fora do cache");
  if (s->naoVideo) return i18n("Não é vídeo");
  if (i == melhorFolha && nOrdem > 1) return i18n("Melhor para esta TV");
  return "";
}
static void fonTvIdioma(const Stream *s, char *b, size_t n) {
  char t[1024] = ""; const char *id;
  if (!stream_faixas_texto(s, 0, t, sizeof t)) audioInferido(s, t, sizeof t);
  if (!t[0] && (id = idiomaDa(s))) snprintf(t, sizeof t, "%s", i18n(id));
  snprintf(b, n, "%.*s", (int)n - 1, t);
}
static void fonTvProvedor(const Stream *s, char *b, size_t n) {
  if (!s->url[0] && s->infoHash[0] && s->temSemeadores) snprintf(b, n, "%d seeds \xc2\xb7 %s", s->semeadores, s->provedor);
  else snprintf(b, n, "%s", s->provedor);
}
static void fonTvEstado(const Stream *s, int i, float x, float yc, float f, float a) {
  int e = stream_fonte_estado(i);
  if (cacheConfirmado(s)) { ftv_icone("aj_zap", x - 4, yc, 20, f, 1, a); return; }
  if (ehServidor(s)) e = s->naoVideo || s->conferencia == FA_RUIM ? FA_RUIM : s->conferencia == FA_OK ? FA_OK : FA_NADA;
  vtui_estado_ponto(e, x + 1, yc - 5, a);
}
static void fonTvLinha(int i, GfxRect r, float f, float luz, float forca, float a, Uint32 agora) {
  const Stream *s = &lista[i];
  float cur, com, q = a * forca, tr = r.x + r.w - 22, tx = r.x + 22, w;
  char gb[24] = "", b[400], prov[180], idi[200], nt[80]; const char *nota = fonTvNota(i, nt, sizeof nt);
  float fc = anim_clamp(luz, 0, 1);
  if (s->naoVideo || (!canalFolha && stream_vod_falhou_ha(i) >= 0)) q *= .62f;
  ftv_viva_luz(r, luz, a); ftv_viva_textos(f, &cur, &com);
  formatarGBFonte(s, gb, sizeof gb); if (gb[0]) snprintf(gb + strlen(gb), sizeof gb - strlen(gb), " GB");
  fonTvProvedor(s, prov, sizeof prov); fonTvIdioma(s, idi, sizeof idi);
  if (cur > .01f) {
    float k = q * cur, y1 = r.y + 24, y2 = r.y + 53, wg;
    wg = ftv_texto(TXT_V2_LN_B, gb, tr, nota[0] ? y1 : r.y + 36, 200, 1, 0, 1, k);
    if (nota[0]) { float wn = ftv_texto(TXT_G18M, nota, tr, y2, 300, 1, 0, .74f, k); if (wn > wg) wg = wn; }
    if (fonTvTexto(s)) { snprintf(b, sizeof b, "%s", s->rotulo[0] ? s->rotulo : arquivoDa(s)); for (char *p = b; *p; p++) if ((unsigned char)*p < 32) *p = ' '; ftv_texto(TXT_G22M, b, tx, y1, r.w - 70 - wg, 0, 0, 1, k); }
    else fonTvSelos(s, tx, y1, 24, r.w - 70 - wg, 1, 0, k);
    fonTvEstado(s, i, tx, y2, 0, k);
    snprintf(b, sizeof b, "%s%s%s", prov, idi[0] && prov[0] ? " \xc2\xb7 " : "", idi);
    ftv_texto(TXT_G20M, b, tx + 24, y2, r.w - 92 - wg, 0, 0, .66f, k);
  }
  if (com > .01f) {
    float k = q * com, y = r.y + 10 * (1 - com), x; char nome[96], ep[64] = "", rs[16], fx[16], f1[160], f2[128]; int hd; StreamfitResultado fr; StreamfitClasse cl;
    GfxRecorteAnt conteudo = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
    // 1. o que esta fonte e para a pessoa; sem nada a dizer, o nome do conteudo
    x = tx;
    if (i == atual) { gfx_sobre_claro = 0; for (int j = 0; j < 4; j++) { float hb = tocandoAlt(j, agora), t = ftv_tinta(fc) / 255.0f; gfx_cor((GfxRect){ x + j * 6, y + 36 - hb, 3.5f, hb }, 1.75f / hb, t, t, t, k); } x += 34; }
    if (nota[0]) { int mel = i == melhorFolha && nOrdem > 1 && (i == atual || i == preferida) && !fitPesada(i); snprintf(b, sizeof b, "%s%s%s", nota, mel ? " \xc2\xb7 " : "", mel ? i18n("Melhor para esta TV") : ""); }
    else { tituloConteudo(s, nome, sizeof nome, ep, sizeof ep); snprintf(b, sizeof b, "%s%s%s", nome, ep[0] ? " \xc2\xb7 " : "", ep); }
    ftv_texto(TXT_G22M, b, x, y + 28, tr - x, 0, fc, .66f, k);
    // 2. a qualidade por extenso e o tamanho
    w = ftv_texto(TXT_PAPEL_DISPLAY, gb, tr, y + 66, 260, 1, fc, 1, k);
    rotuloQualidade(s, rs, sizeof rs, fx, sizeof fx, &hd);
    if (s->dolbyVision || !strcmp(fx, "DV") || (s->badges & badges_bit("v-dv"))) snprintf(b, sizeof b, "%s Dolby Vision", rs);
    else { int m = badges_fonte_hdr_marca(s->badges); snprintf(b, sizeof b, "%s %s", rs, m >= 0 ? marca_formato_nome((FormatoMarca)m) : fx); }
    if (!strcmp(rs, "?")) snprintf(b, sizeof b, "%s", s->rotulo[0] ? s->rotulo : prov);
    for (char *p = b; *p; p++) if ((unsigned char)*p < 32) *p = ' ';
    ftv_texto(TXT_PAPEL_DISPLAY, b, tx, y + 66, r.w - 70 - w, 0, fc, 1, k);
    // 3. as marcas, o idioma, e de onde vem
    w = ftv_texto(TXT_G22M, prov, tr, y + 114, 240, 1, fc, .74f, k);
    if (cacheConfirmado(s)) ftv_icone("aj_zap", tr - w - 28, y + 114, 20, fc, 1, k); else fonTvEstado(s, i, tr - w - 24, y + 114, fc, k);
    { float resto = r.w - 44 - w - 48, u = fonTvSelos(s, tx, y + 114, 28, resto, 0, fc, k);
      if (resto - u > 90) ftv_texto(TXT_G22M, idi, tx + u + (u > 0 ? 24 : 0), y + 114, resto - u - 24, 0, fc, .74f, k); }
    // 4. o arquivo e a conexao
    cl = fitTexto2(i, f1, sizeof f1, f2, sizeof f2); stream_fit_folha_estado(i, &fr);
    w = 0;
    if (fr.razao == SF_BITRATE_ESTIMADO && fr.otimoKbps > 0) {
      float cheio = anim_clamp((float)(fr.necessarioKbps / fr.otimoKbps), 0, 1), t = ftv_tinta(fc) / 255.0f; int mal = cl == SF_PESADA;
      w = ftv_texto(TXT_G18M, f2, tr, y + 149, 420, 1, fc, .74f, k); if (w < 200) w = 200;
      gfx_cor((GfxRect){ tr - 200, y + 166, 200, 6 }, .5f, t, t, t, .18f * k);
      gfx_cor((GfxRect){ tr - 200, y + 166, 200 * cheio, 6 }, .5f, mal ? .80f : t, mal ? .36f : t, mal ? .16f : t, k);
    }
    snprintf(b, sizeof b, "%.390s", arquivoDa(s)[0] ? arquivoDa(s) : s->rotulo); for (char *p = b; *p; p++) if ((unsigned char)*p < 32) *p = ' ';
    if (b[0]) ftv_texto(TXT_G18M, b, tx, y + 157, r.w - 44 - (w > 0 ? w + 24 : 0), 0, fc, .66f, k);
    else if (!(w > 0) && f1[0]) ftv_texto(TXT_G18M, f1, tx, y + 157, r.w - 44, 0, fc, .66f, k);
    gfx_recorte_voltar(conteudo);
  }
}
// Cabecalho de grupo: "4K HDR" a esquerda, quantas fontes a direita.
static void fonTvGrupo(GfxRect r, const char *nome, const char *sub, int n, float a) {
  char b[48]; float w = ftv_texto(TXT_V2_LN_B, nome, r.x + 22, r.y + 26, 400, 0, 0, 1, a);
  if (sub) ftv_texto(TXT_G20M, sub, r.x + 34 + w, r.y + 26, 200, 0, 0, .66f, a);
  snprintf(b, sizeof b, i18n(n == 1 ? "%d fonte" : "%d fontes"), n); ftv_texto(TXT_G20M, b, r.x + r.w - 22, r.y + 26, 200, 1, 0, .66f, a);
}
static FtvMola fonTvBt[BT_N];
static void fonTvBotao(GfxRect r, int k, const char *ic, int on, int ligado, float a) {
  static AnimRelogio t0; Uint32 t = SDL_GetTicks(); static float dt;   // o mesmo passo para todos os discos do quadro
  if (anim_quadro_id ? t0.quadro != anim_quadro_id : t != t0.ms) dt = anim_passo_peca(&t0, t, 200, .016f, .05f);
  ftv_foco(&fonTvBt[k], on, dt);
  ftv_item_ini(r, fonTvBt[k].x);
  if (ajustes_player_foco == 2 && !on) gfx_opacidade_grupo /= .52f;   // discos sozinhos nao recuam
  if (ajustes_vidro()) gfx_cor(r, .5f, 1, 1, 1, (ligado ? .30f : .09f) * a); else gfx_cor(r, .5f, ligado ? .33f : .16f, ligado ? .34f : .166f, ligado ? .37f : .192f, a);
  ftv_linha(r, r.h * .5f, fonTvBt[k].x, a);
  ftv_icone(ic, r.x + 12, r.y + 24, 24, fonTvBt[k].x, ligado ? 1 : .86f, a);
  ftv_item_fim();
}

// --- texto do addon -----------------------------------------------------------------
// Resumido: titulo e a primeira linha, e a linha em foco abre inteira. Completo: todas abertas,
// como o addon montou (quebras, emoji e tudo).
#define FTV_ADDON_W 660.0f
static int fonTvAddonSelos(const Stream *s) { return selosPacoteVisiveis((Stream *)s) || s->badges || s->dolbyVision; }
static float fonTvAlturaAddon(int i, float ab) {
  AlturasCartaoAddon m; float cheia; char nt[80];
  ESCALA_INI(); m = alturasCartaoAddon(i, FTV_ADDON_W); ESCALA_FIM();
  cheia = 14.0f + (fonTvNota(i, nt, sizeof nt)[0] ? 34.0f : 0.0f) + (fonTvAddonSelos(&lista[i]) ? 38.0f : 0.0f) + fmaxf(m.titulo, 60.0f) + 6.0f + m.completa + 16.0f;
  if (cheia < 96.0f) cheia = 96.0f;
  return ajustes_fonte_texto_completo() ? cheia : 72.0f + (cheia - 72.0f) * ab;
}
// A primeira linha do texto do addon. Com emoji, o desenho colorido (cortado); sem ele, reticencias.
static void fonTvPrimeira(TxtEstilo e, const char *s, float x, float yc, float m, int c, float a) {
  char b[300]; size_t n = strcspn(s, "\r\n"); int emoji = 0;
  if (n >= sizeof b) { n = sizeof b - 1; while (n && ((unsigned char)s[n] & 0xC0) == 0x80) n--; }
  memcpy(b, s, n); b[n] = 0;
  for (size_t i = 0; i < n; i++) if ((unsigned char)b[i] >= 0xF0 || ((unsigned char)b[i] == 0xE2 && (unsigned char)b[i + 1] >= 0x98 && (unsigned char)b[i + 1] <= 0xAD)) emoji = 1;
  if (!emoji) { TxtLinha l = txt_linha_corta(e, b, c, c, c, 255, m); txt_desenhar_alpha(l, x, yc - l.h * .5f, a); return; }
  { GfxRecorteAnt rec = gfx_recorte_dentro(x, fmaxf(FOLHA_TOPO - 1.0f, yc - 15), m, 30);
    txt_addon_bloco(e, b, x, yc - 13, 1600, c, a, NULL, FOLHA_TOPO - 1.0f, folhaBase); gfx_recorte_voltar(rec); }
}
static void fonTvAddon(int i, GfxRect r, float f, float forca, float a, Uint32 agora) {
  const Stream *s = &lista[i];
  int todo = ajustes_fonte_texto_completo(), c, cd;
  float F = anim_clamp(f, 0, 1), cur, com, tr = r.x + r.w - 22, tx = r.x + 22, fc = F, q = a * forca, topo = FOLHA_TOPO - 1.0f;
  char gb[24] = "", prov[180], nt[80]; const char *nota = fonTvNota(i, nt, sizeof nt);
  if (s->naoVideo || (!canalFolha && stream_vod_falhou_ha(i) >= 0)) q *= .62f;
  ftv_viva_luz(r, f, a);
  if (todo) { cur = 0; com = 1; if (F < 1) gfx_cor(r, 24.0f / r.h, 1, 1, 1, .045f * a * (1 - F)); } else ftv_viva_textos(f, &cur, &com);
  formatarGBFonte(s, gb, sizeof gb); if (gb[0]) snprintf(gb + strlen(gb), sizeof gb - strlen(gb), " GB");
  fonTvProvedor(s, prov, sizeof prov);
  c = fc > .5f && ajustes_player_foco != 2 ? 11 : 243; cd = c == 11 ? 62 : 186;
  if (cur > .01f) {   // duas linhas: o que passa delas fica para o foco
    float k = q * cur, w = ftv_texto(TXT_V2_LN_B, gb, tr, r.y + 24, 200, 1, 0, 1, k), w2 = ftv_texto(TXT_G18M, nota[0] ? nota : prov, tr, r.y + 53, 280, 1, 0, .74f, k), m = r.w - 70 - fmaxf(w, w2);
    fonTvPrimeira(TXT_G22M, s->rotulo, tx, r.y + 24, m, 243, k); fonTvPrimeira(TXT_G18M, s->descricao, tx, r.y + 53, m, 168, k);
  }
  if (com > .01f) {
    float k = q * com, y = r.y + 14, x = tx, w; int selos = fonTvAddonSelos(s), baixo = ajustes_selos_embaixo();
    GfxRecorteAnt rec = gfx_recorte_dentro(r.x, fmaxf(topo, r.y), r.w, r.h);
    if (nota[0]) {
      if (i == atual) { for (int j = 0; j < 4; j++) { float hb = tocandoAlt(j, agora), t = ftv_tinta(fc) / 255.0f; gfx_cor((GfxRect){ x + j * 6, y + 21 - hb, 3.5f, hb }, 1.75f / hb, t, t, t, k); } x += 34; }
      ftv_texto(TXT_G22M, nota, x, y + 12, r.w - 80, 0, fc, .70f, k); y += 34;
    }
    if (selos && !baixo) { fonTvSelos(s, tx, y + 14, 28, r.w - 230, 1, fc, k); y += 38; }
    w = ftv_texto(TXT_V2_LN_B, gb, tr, y + 16, 200, 1, fc, 1, k); (void)w;
    ftv_texto(TXT_G18M, prov, tr, y + 46, 180, 1, fc, .70f, k);
    y += fmaxf(txt_addon_bloco(TXT_V2_LN_B, s->rotulo, tx, y, FTV_ADDON_W - 190, c, k, NULL, topo, folhaBase), 60.0f) + 6;
    y += txt_addon_bloco(TXT_PG_FIM, s->descricao, tx, y, FTV_ADDON_W, cd, k, NULL, topo, folhaBase);
    if (selos && baixo) fonTvSelos(s, tx, y + 24, 28, r.w - 44, 1, fc, k);
    gfx_recorte_voltar(rec);
  }
}
// --- onde assistir ------------------------------------------------------------------
static void fonTvOnde(GfxRect r, const OndeVer *o, float f, float a) {
  int st = ondever_estado(o->nome); GLuint logo = o->logo[0] ? tex_obter_larg(o->logo, 56) : 0; float x = r.x + 22;
  const char *ac = st == ONDE_ABRIR ? "Abrir app" : st == ONDE_LOJA ? "Ver na loja" : st == ONDE_PROCURAR ? "Procurar na loja" : "Disponível neste serviço";
  ftv_linha(r, 24, f, a);
  if (logo) { gfx_rect((GfxRect){ r.x + 14, r.y + 10, 56, 56 }, logo, GFX_CARD, 0, 0, 0, .22f, 1, 1, 1, a); x += 66; }
  ftv_texto(TXT_V2_LN_B, o->nome, x, r.y + 25, 360, 0, f, 1, a);
  ftv_texto(TXT_G18M, i18n(o->gratis ? "Grátis / com anúncios" : "Na assinatura"), x, r.y + 54, 360, 0, f, .66f, a);
  ftv_texto(TXT_G22M, i18n(ac), r.x + r.w - 22, r.y + 38, 260, 1, f, .74f, a);
}
// --- nada na lista: buscando (linhas que respiram) ou o motivo, no meio da folha --------
// So P2P (prancha HM6vg): diz por que nao toca e leva aos Ajustes.
extern int player_aberto(void) __attribute__((weak));
extern void player_pedir_ajustes_fonte(void) __attribute__((weak));
static int fonTvSoP2p(void) { return fonTv() && n == 0 && !canalFolha && addons_estado() != ADD_BUSCANDO && filtro != -1 && stream_torrents_para_p2p() > 0; }
static int fonTvP2pSai(void) { return fonTvSoP2p() && player_aberto && player_pedir_ajustes_fonte && player_aberto(); }
static void fonTvP2pAbrir(void) { if (fonTvP2pSai()) { aberta = 0; player_pedir_ajustes_fonte(); } }
static void fonTvP2pPt(int i, int b) { (void)i; (void)b; fonTvP2pAbrir(); }
static void fonTvVazia(float x, float y, float w, const char *frase, int busca, int filtro_, float a) {
  if (!busca && fonTvSoP2p()) {
    ftv_icone("aj_share-2", x + w * .5f - 24, y + 40, 48, 0, .74f, a);
    ftv_texto(TXT_AJ_ITEM, i18n("Estas fontes s\xc3\xa3o P2P"), x + w * .5f, y + 102, w - 60, 2, 0, 1, a);
    txt_bloco(TXT_G22M, "Ligue o P2P em Ajustes ou conecte uma conta de debrid.", 190, 189, 186, x + w * .5f - 280, y + 126, 560, 30, a, 3);
    if (fonTvP2pSai()) { const char *t = i18n("Abrir Ajustes"); static FtvMola m; float bw = txt_largura(TXT_V2_LN_B, t) + 72; GfxRect b = { x + (w - bw) * .5f, y + 204, bw, 64 }; int on = grupo == 1 || grupo == 2;
      ftv_foco(&m, on, .016f); if (a > .99f) ponteiro_alvo(b.x, b.y, b.w, b.h, NULL, fonTvP2pPt, 0, 0); ftv_item_ini(b, m.x); ftv_cartao(b, 32, m.x, 4, a); ftv_texto(TXT_V2_LN_B, t, b.x + bw * .5f, b.y + 32, bw, 2, m.x, 1, a); ftv_item_fim(); }
    return;
  }
  if (busca) {
    float k = ajustes_animacoes_reduzidas() ? .5f : .5f + .5f * sinf(SDL_GetTicks() / 420.0f);
    static const float L[7] = { 300, 250, 330, 270, 310, 240, 300 };
    for (int j = 0; j < 3; j++) { float b = ajustes_animacoes_reduzidas() ? .7f : .35f + .65f * fmaxf(0, sinf(SDL_GetTicks() / 260.0f - j * .8f)); gfx_cor((GfxRect){ x + 10 + j * 12, y + 14, 7, 7 }, .5f, 1, 1, 1, a * b); }
    ftv_texto(TXT_G22M, i18n(frase), x + 58, y + 18, w - 66, 0, 0, .86f, a);
    for (int i = 0; i < 7; i++) { float yy = y + 62 + i * 76, z = a * (.055f + .05f * k) * (1 - i * .11f); if (yy + 50 > folhaBase) break;
      gfx_cor((GfxRect){ x + 22, yy, L[i], 22 }, .5f, 1, 1, 1, z); gfx_cor((GfxRect){ x + 22, yy + 32, 190, 14 }, .5f, 1, 1, 1, z * .8f); gfx_cor((GfxRect){ x + w - 102, yy + 4, 80, 22 }, .5f, 1, 1, 1, z); }
    return;
  }
  ftv_icone(filtro_ ? "aj_eye-off" : "pl_layers", x + w * .5f - 24, y + 90, 48, 0, .74f, a);
  { float g = gfx_opacidade_grupo, h, yy = y + 140, tw = 560; int lin; gfx_opacidade_grupo = 0; h = txt_bloco(TXT_AJ_ITEM, frase, 0, 0, 0, 0, 0, tw, 34, 1, 5); gfx_opacidade_grupo = g; lin = (int)(h / 34 + .5f);
    if (lin <= 1) ftv_texto(TXT_AJ_ITEM, i18n(frase), x + w * .5f, yy + 16, tw, 2, 0, .92f, a); else txt_bloco(TXT_AJ_ITEM, frase, 232, 231, 228, x + (w - tw) * .5f, yy, tw, 34, a, 5); }
}
// O fundo das janelas (Detalhes, Arquivos): a propria folha, opaca, sem cartao dentro de cartao.
static void fonTvJanela(GfxRect r, float a) { plrui_superficie(r, 36, .105f, a, .080f, a); }
