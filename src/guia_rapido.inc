// GUIA RAPIDO SOBRE O VIDEO (O-04), a cara de TV: tres canais, um bloco por
// programa e o cartao claro no foco. Teclas, tempo e foco sao os mesmos da
// banda antiga (desenharBanda), que segue no celular e no desktop.
// A superficie vai de borda a borda e segue para fora da tela embaixo, como a do
// Guia: programas saem pela direita e o quarto canal aparece cortado.
// O que a tela virtual (escala.h) passa da real, e o que a margem da esquerda
// anda para ficar no mesmo pixel. Zero em 100%.
#define GR_DX    (NV_TELA_W - NV_LAYOUT_REAL_W)
#define GR_DY    (NV_TELA_H - NV_LAYOUT_REAL_H)
#define GR_ESQ   (ANC(76.0f) - 76.0f)
#define GR_Y     (716.0f + GR_DY)
#define GR_H     400.0f            // 36 px depois da borda: os cantos de baixo nao aparecem
#define GR_SEG  (1880.0f + GR_DX + 40.0f - ANC(40.0f))   // o texto para aqui
#define GR_FX   (386.0f + GR_ESQ)  // comeco da faixa de tempo
#define GR_FW   (1555.0f + GR_DX - GR_ESQ)   // ate depois da borda direita
#define GR_MIN  (192.0f + (GR_DX - GR_ESQ) / GR_PPM)   // minutos na faixa
#define GR_PPM     8.1f            // 486 px por hora
#define GR_PASSO  85.0f
#define GR_CRESCE 29.0f            // o que o cartao em foco tem a mais que os outros
#define GR_N       3

static float grOff, grCresce;      // rolagem em linhas; 0..1 do cartao em foco
static int grLin = -1, grCol = -1;

static float grTx(TxtEstilo e, const char *s, unsigned tok, float x, float y, float max, float a) {
  TxtLinha l = txt_linha_corta_bruta(e, s, GFX_TOK_BYTES(tok), 255, max);
  txt_desenhar_alpha(l, x, y, a * GFX_TOK_A(tok));
  return (float)l.w;
}
static void grHoras(char *b, size_t n, const EpgProg *p) {
  char i[12], f[12];
  fmtHora(p->ini, i, sizeof i); fmtHora(p->fim, f, sizeof f);
  snprintf(b, n, "%s \xe2\x80\x93 %s", i, f);
}
static int grPosicao(void) {
  int i, n = focoCol;
  for (i = 0; i < focoLin; i++) n += linhaN(i);
  return n;
}
static int grTotal(void) {
  int i, n = 0, l = nLinhas();
  for (i = 0; i < l; i++) n += linhaN(i);
  return n;
}
// Um programa. `f` 1 = em foco: papel claro (ou o acento da pessoa) e 106 de alto.
static void grCelula(const EpgProg *p, float x0, float x1, float y, float h, int foc, time_t agoraT, float a) {
  GfxRect r = { x0, y, x1 - x0, h };
  char s[80];
  float tinta = ajustes_foco_acento() ? (float)plrui_tinta() / 255.0f : 0.045f, mx = fminf(x1, GR_SEG + 20.0f) - x0 - 40.0f;
  if (r.w < 12.0f) return;
  if (!foc) {
    gfx_cor(r, 14.0f / h, 1, 1, 1, 0.05f * a);
    if (mx < 60.0f) return;
    grTx(txt_papel_vod(22, 500), p->titulo, NV_C_TEXT_PRIMARY, x0 + 20.0f, y + 12.0f, mx, a);
    grHoras(s, sizeof s, p);
    if (mx > 100.0f) grTx(txt_papel_vod(16, 500), s, NV_C_GLASS_FG_66, x0 + 20.0f, y + 44.0f, mx, a);
    return;
  }
  if (ajustes_foco_acento()) plrui_linha_foco(r, 16.0f, a);
  else {
    gfx_rect((GfxRect){ r.x - 20.0f, r.y - 6.0f, r.w + 40.0f, r.h + 36.0f }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, 0, 0, 0, 0.4f * a);
    gfx_cor(r, 16.0f / h, GFX_TOK_RGB(NV_C_HOME21_C_F4F5F7FF), a);
  }
  if (mx < 30.0f) return;
  { TxtLinha l = txt_linha_corta_bruta(txt_papel_vod(24, 700), p->titulo, 255, 255, 255, 255, mx);
    float b = a * anim_clamp((h - 88.0f) / 16.0f, 0.0f, 1.0f);
    txt_desenhar_tom(l, x0 + 20.0f, y + 12.0f, tinta, tinta, tinta, a);
    grHoras(s, sizeof s, p);
    l = txt_linha_corta_bruta(txt_papel_vod(18, 500), s, 255, 255, 255, 255, mx);
    txt_desenhar_tom(l, x0 + 20.0f, y + 45.0f, tinta, tinta, tinta, a * 0.82f);
    if (agoraT >= p->ini && agoraT < p->fim) {
      char m[48];
      snprintf(m, sizeof m, i18n("faltam %d min"), (int)((p->fim - agoraT + 59) / 60));
      snprintf(s, sizeof s, "%s \xc2\xb7 %s", i18n("Ao vivo"), m);
    } else if (p->ini > agoraT) snprintf(s, sizeof s, i18n("Começa em %d min"), (int)((p->ini - agoraT + 59) / 60));
    else snprintf(s, sizeof s, "%s", i18n("Já passou"));
    l = txt_linha_corta_bruta(txt_papel_vod(18, 500), s, 255, 255, 255, 255, mx);
    txt_desenhar_tom(l, x0 + 20.0f, y + 71.0f, tinta, tinta, tinta, b * 0.82f);
    if (mx > (float)l.w + 170.0f) {
      TxtLinha v = txt_linha(txt_papel_vod(18, 600), i18n("Assistir"), 255, 255, 255, 255);
      TxtLinha o = txt_linha(txt_papel_vod(18, 700), "OK", 255, 255, 255, 255);
      float xv = fminf(x1, GR_SEG + 20.0f) - 20.0f - (float)v.w;
      txt_desenhar_tom(v, xv, y + 71.0f, tinta, tinta, tinta, b);
      txt_desenhar_tom(o, xv - 8.0f - (float)o.w, y + 71.0f, tinta, tinta, tinta, b);
    } }
}
static void grLinha(GCanal *c, float y, float cresce, int foc, time_t ini, time_t tFoco, time_t agoraT, float a) {
  EpgProg pr[16];
  char s[120], fn[48];
  float yc = y + GR_CRESCE * 0.5f * cresce;          // o canal e os outros blocos ficam no meio
  time_t fim = ini + (time_t)(GR_MIN * 60.0f);
  int i, n, tier = guia_canal_epg_tier(c->id, fn, sizeof fn);
  const char *logo = logoDe(c);
  GfxRect pl = { 92.0f + GR_ESQ, yc + 17.0f, 44.0f, 44.0f };
  guia_logo_placa(logo, canalNome(c), pl, 12.0f, 0.0f, 0.0f, a);
  grTx(txt_papel_vod(22, 500), canalNome(c), foc ? NV_C_GLASS_FG : NV_C_GLASS_FG_66, 150.0f + GR_ESQ, yc + 15.0f, c->fav ? 184.0f : 214.0f, a);
  { const char *t = tier == EPG_TIER_PROVEDOR ? "Provedor" : tier == EPG_TIER_PUBLICO ? "Público (guia)" : tier == EPG_TIER_MANUAL ? "Manual" : "Sem grade";
    char k[32];
    snprintf(k, sizeof k, i18n("Canal %d"), c->numero);
    if (c->numero > 0) snprintf(s, sizeof s, "%s \xc2\xb7 %s", k, i18n(t)); else snprintf(s, sizeof s, "%s", i18n(t));
    { char *ctx = strstr(s, " (guia)"); if (ctx) *ctx = 0; }   // a chave traz o contexto para a traducao
    grTx(txt_papel_vod(16, 500), s, NV_C_GLASS_FG_66, 150.0f + GR_ESQ, yc + 44.0f, 214.0f, a); }
  if (c->fav) gfx_icone((GfxRect){ 340.0f + GR_ESQ, yc + 28.0f, 22.0f, 22.0f }, "pl_star-f", GFX_TOK_RGB(NV_C_GOLD), a);
  n = gFaixa(c, ini, fim, pr, 16);
  { float alto = 77.0f, xl = GR_FX; int focado = 0;
    for (i = 0; i <= n; i++) {
      EpgProg v;
      float x0, x1;
      int f;
      // Vao sem programa (e o canal sem grade nenhuma): um bloco que diz isso.
      time_t de = i ? pr[i - 1].fim : ini, ate = i < n ? pr[i].ini : fim;
      if (de < ini) de = ini;
      if (ate > de + 5 * 60) {
        memset(&v, 0, sizeof v);
        v.titulo = i18n("Sem programação"); v.ini = de; v.fim = ate;
        x0 = GR_FX + (float)(de - ini) / 60.0f * GR_PPM; x1 = GR_FX + (float)(ate - ini) / 60.0f * GR_PPM - (i < n ? 10.0f : 0.0f);
        f = foc && !focado && tFoco >= de && tFoco < ate;
        focado |= f;
        grCelula(&v, x0, x1, f ? y : yc, f ? alto + GR_CRESCE * cresce : alto, f, agoraT, a * (f ? 1.0f : 0.6f));
      }
      if (i == n) break;
      x0 = fmaxf(xl, GR_FX + (float)(pr[i].ini - ini) / 60.0f * GR_PPM);
      x1 = GR_FX + (float)(pr[i].fim - ini) / 60.0f * GR_PPM;
      if (x1 >= GR_FX + GR_FW) x1 = GR_FX + GR_FW; else x1 -= 10.0f;
      f = foc && !focado && tFoco >= pr[i].ini && tFoco < pr[i].fim;
      focado |= f;
      grCelula(&pr[i], x0, x1, f ? y : yc, f ? alto + GR_CRESCE * cresce : alto, f, agoraT, a);
      xl = x1 + 10.0f;
    } }
}
static void grDesenhar(float a, Uint32 agora) {
  static Uint32 tick;
  time_t agoraT = time(NULL), iniAlvo = janelaIni(agoraT), ini, t;
  time_t tFoco = tempoDesloc() > 0 ? iniAlvo + 10 * 60 : agoraT;
  int direto = anim_politica_reduzida || anim_dt_quadro <= 0.0f, nasce = !tick || agora - tick > 200u;
  int ll[GR_N + 2], cc[GR_N + 2], n = 0, k, pos, total, sobe = 0, l, c, falta;
  float dy = direto ? 0.0f : 40.0f * (1.0f - a), y;
  char s[120], q[24];
  if (nLinhas() < 1 || !linhaItem(focoLin, focoCol)) return;
  tick = agora ? agora : 1;
  if (nasce || direto) { bandaMin = tempoDesloc(); bandaMinV = 0.0f; grOff = 0.0f; grCresce = 1.0f; }
  else {
    bandaMin = bandaRolar(&bandaMinV, bandaMin / (float)G_L_PASSO_MIN, tempoDesloc() / (float)G_L_PASSO_MIN) * (float)G_L_PASSO_MIN;
    if (focoLin != grLin || focoCol != grCol) {
      grOff += focoLin > grLin || (focoLin == grLin && focoCol > grCol) ? 1.0f : -1.0f;
      grOff = anim_clamp(grOff, -1.0f, 1.0f); grCresce = 0.35f;
    }
    grOff = anim_mola(grOff, 0.0f, anim_dt_quadro, 16.0f);
    grCresce = anim_mola(grCresce, 1.0f, anim_dt_quadro, 14.0f);
    if (fabsf(grOff) < 0.004f) grOff = 0.0f;
  }
  grLin = focoLin; grCol = focoCol;
  ini = iniAlvo + (time_t)lroundf((bandaMin - tempoDesloc()) * 60.0f);
  pos = grPosicao(); total = grTotal();
  gfx_veu_css((GfxRect){ 0, 480.0f + GR_DY, NV_TELA_W, NV_TELA_H - 480.0f - GR_DY }, 0, 0.0f, 1.0f, 0.86f * a);
  { GfxRect p = { 0.0f, GR_Y + dy, NV_TELA_W, GR_H };
    const float gp[2] = { 0.0f, 1.0f };
    const unsigned k0 = (unsigned)((ajustes_vidro() ? 0.88f : 1.0f) * a * 255.0f + 0.5f), k1 = (unsigned)((ajustes_vidro() ? 0.95f : 1.0f) * a * 255.0f + 0.5f);
    const unsigned gc[2] = { (NV_C_HOME21_C_1B2029 & ~255u) | k0, (NV_C_GLASS_TINTA & ~255u) | k1 };
    gfx_degrade(p, 32.0f, 0, 2, gp, gc); }
  plrilha_relogio(a, -1.0);
  // Regua: horas cheias, e o "Agora" por cima da que estiver embaixo dele.
  y = GR_Y + dy;
  { int de = pos - (GR_N - (total - pos) > 0 ? GR_N - (total - pos) : 0) + 1, ate;
    if (de < 1) de = 1;
    ate = de + GR_N - 1 > total ? total : de + GR_N - 1;
    snprintf(s, sizeof s, i18n("Canais · %d–%d de %d"), de, ate, total);
    grTx(txt_papel_vod(16, 500), s, NV_C_GLASS_FG_66, 76.0f + GR_ESQ, y + 18.0f, 300.0f, a); }
  { float xa = agoraT >= ini && agoraT < ini + (time_t)(GR_MIN * 60.0f) ? GR_FX + (float)(agoraT - ini) / 60.0f * GR_PPM : -1.0f, wa = 0.0f;
    if (xa >= 0.0f) {
      fmtHora(agoraT, q, sizeof q);
      snprintf(s, sizeof s, i18n("Agora %s"), q);
      wa = (float)txt_largura(txt_papel_vod(21, 700), s);
      xa = anim_clamp(xa, GR_FX + 5.0f, GR_SEG - wa - 14.0f);
      gfx_cor((GfxRect){ xa - 4.0f, y + 21.0f, 9.0f, 9.0f }, 0.5f, GFX_TOK_RGB(NV_C_PRESSURE_CRIT), a);
      grTx(txt_papel_vod(21, 700), s, NV_C_GLASS_FG, xa + 12.0f, y + 12.0f, 400.0f, a);
    }
    for (t = ini - ini % 1800 + (ini % 1800 ? 1800 : 0); t < ini + (time_t)(GR_MIN * 60.0f) - 900; t += 1800) {
      float x = GR_FX + (float)(t - ini) / 60.0f * GR_PPM;
      struct tm lt;
      localtime_r(&t, &lt);
      if (lt.tm_min && t != ini) continue;
      if (xa >= 0.0f && x + 90.0f > xa - 8.0f && x < xa + wa + 30.0f) continue;
      fmtHora(t, q, sizeof q);
      grTx(txt_papel_vod(22, 500), q, NV_C_GLASS_FG_88, x, y + 13.0f, 140.0f, a);
    } }
  // Tres canais, o em foco primeiro; no fim da lista ele desce.
  falta = GR_N - (total - pos);
  l = focoLin; c = focoCol;
  while (sobe < falta && vizinhoLista(&l, &c, -1)) sobe++;
  if (grOff > 0.0f && vizinhoLista(&l, &c, -1)) sobe++; else if (grOff > 0.0f) grOff = 0.0f;
  ll[0] = l; cc[0] = c; n = 1;
  while (n < GR_N + 1 + (grOff > 0.0f) && n < GR_N + 2 && vizinhoLista(&l, &c, 1)) { ll[n] = l; cc[n] = c; n++; }
  y += 50.0f + (grOff - (grOff > 0.0f ? 1.0f : 0.0f)) * GR_PASSO;
  { GfxRecorteAnt clip = gfx_recorte_dentro(0.0f, GR_Y + dy + 42.0f, NV_TELA_W, NV_TELA_H - GR_Y - dy - 42.0f);
    float fundo = NV_TELA_H;
    for (k = 0; k < n; k++) {
      int foc = k == sobe;
      float cr = foc ? grCresce : 0.0f;
      if (y > fundo) break;
      grLinha(linhaItem(ll[k], cc[k]), y, cr, foc, ini, tFoco, agoraT,
              a * anim_clamp((y - GR_Y - dy + 40.0f) / 60.0f, 0.0f, 1.0f));
      y += GR_PASSO + GR_CRESCE * cr;
    }
    { const float p[2] = { 0.0f, 1.0f };
      const unsigned v[2] = { NV_C_GLASS_TINTA & ~255u, (NV_C_GLASS_TINTA & ~255u) | (unsigned)(180.0f * a) };
      gfx_degrade((GfxRect){ 0.0f, 1020.0f + GR_DY, NV_TELA_W, 60.0f }, 0.0f, 0, 2, p, v); }
    gfx_recorte_voltar(clip); }
}
