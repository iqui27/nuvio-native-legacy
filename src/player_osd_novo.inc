// OSD NOVO DO PLAYER NA TV (Fluxo 11, versao final de 24/12/2026).
// Incluido por player.c: usa os estados estaticos de la. Medidas em 1920 x 1080.
// So TV, filme e serie; canal ao vivo, toque e janela estreita seguem no OSD de antes.
// Foco nunca tem contorno: e superficie clara, tamanho e sombra.
#define OSDN_BARRA_Y 878.0f
#define OSDN_BARRA_H 10.0f
#define OSDN_BTN_CY  946.0f

// Cinco desenhos do grupo de botoes para comparar na TV; 5 = o OSD de antes.
#ifdef NV_PLAYER_DEBUG
static const char *OSDN_VAR_NOME[] = { "Sem caixa", "Material da Ilha", "Vidro liso", "Vidro com brilho", "Botão com nome", "Atual" };
static const char *OSDN_VEU_NOME[] = { "Leve", "Médio", "Forte" };
#endif
enum { OSDN_VAR_N = 6, OSDN_VEU_N = 3 };
static const struct { float i, g, p, z; int caixa, nome; } OSDN_VAR[] = {
  { 64, 12, 0, 34, 0, 0 }, { 52, 6, 6, 28, 1, 0 }, { 60, 4, 6, 28, 2, 0 }, { 60, 4, 6, 28, 3, 0 }, { 68, 16, 0, 28, 0, 1 } };
static int osdnVar = 0, osdnVeu = 1;

#ifdef NV_PLAYER_DEBUG
// A escolha da TV de teste sobrevive ao fechar do app.
static void osdnLer(void) {
  static int lido;
  char *t;
  if (lido) return;
  lido = 1;
  t = dados_ler("player-debug.txt");
  if (!t) return;
  { int v = 0, u = 1;
    if (sscanf(t, "%d %d", &v, &u) == 2) {
      if (v >= 0 && v < OSDN_VAR_N) osdnVar = v;
      if (u >= 0 && u < OSDN_VEU_N) osdnVeu = u;
    } }
  free(t);
}
static void osdnGravar(void) {
  char b[16];
  snprintf(b, sizeof b, "%d %d", osdnVar, osdnVeu);
  dados_gravar("player-debug.txt", b);
}
static const char *osdnTesteValor(int veu) { osdnLer(); return veu ? OSDN_VEU_NOME[osdnVeu] : OSDN_VAR_NOME[osdnVar]; }
static void osdnTesteCiclar(int veu) {
  osdnLer();
  if (veu) osdnVeu = (osdnVeu + 1) % OSDN_VEU_N; else osdnVar = (osdnVar + 1) % OSDN_VAR_N;
  osdnGravar();
}
#endif

static int osdNovo(void) {
#ifdef NV_PLAYER_DEBUG
  osdnLer();
#endif
  return osdnVar < 5 && layout_tv_ativo() && !telefoneui_ativo() && !ehCanal() &&
         NV_VTELA_W - PLR_MARGEM * 2.0f >= 1280.0f;
}

#define osdnMola anim_mola_exata
typedef struct { float x, v; } OsdnM;
static struct {
  OsdnM foco[PLR_NBTNS], dx[PLR_NBTNS], viz[PLR_NBTNS], larg[PLR_NBTNS], cab;
  int botao, info, pronto;
  float infoA, ini, fim;   // as pontas da barra: botoes e textos comecam e terminam nelas
  Uint32 t, trocou;
} osdn;

static const char *osdnIcone(int i) {
  switch (i) {
    case PLR_PLAY:      return tocando ? "po_pausa" : "po_play";
    case PLR_PROXIMO:   return "po_proximo";
    case PLR_CC:        return "po_legendas";
    case PLR_FONTES:    return "po_fontes";
    case PLR_EPISODIOS: return "po_episodios";
    case PLR_OPTIONS:   return "po_opcoes";
    default:            return iconeBotao(i);
  }
}
static int osdnEsquerda(int i) { return i == PLR_PLAY || i == PLR_PROXIMO || i == PLR_PARTE_ANT || i == PLR_PARTE_PROX; }

// Texto claro direto sobre o video: sombra curta de 1 px para a cena clara.
static void osdnTexto(TxtEstilo e, const char *s, float x, float y, float max, int dir, float a) {
  if (!s || !s[0] || a < 0.004f) return;
  { TxtLinha n = txt_linha_corta(e, s, 0, 0, 0, 255, max), l = txt_linha_corta(e, s, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, max);
    float xx = dir ? x - (float)l.w : x, yy = y - (float)l.h * 0.5f;
    txt_desenhar_alpha(n, xx, yy + 1.5f, a * 0.45f);
    txt_desenhar_alpha(l, xx, yy, a); }
}

static float osdnVeuK(void) { return osdnVeu == 0 ? 0.75f : 1.0f; }
static void osdnVeus(float a) {
  static const float p[] = { 0.0f, 0.45f, 1.0f }, pt[] = { 0.0f, 1.0f };
  float k = osdnVeuK() * a;
  unsigned c[3], t[2];
  c[0] = 0; c[1] = (unsigned)(0.35f * k * 255.0f); c[2] = (unsigned)(0.62f * k * 255.0f);
  gfx_degrade((GfxRect){ 0, 460, NV_VTELA_W, 620 }, 0, 0, 3, p, c);
  if (osdnVeu == 2) {
    c[1] = (unsigned)(0.18f * a * 255.0f); c[2] = (unsigned)(0.24f * a * 255.0f);
    gfx_degrade((GfxRect){ 0, 280, NV_VTELA_W, 800 }, 0, 0, 3, p, c);
  }
  if (cheio < 0.01f) return;   // so a barra: nada no alto, nada a escurecer
  t[0] = (unsigned)(0.35f * a * cheio * 255.0f); t[1] = 0;
  gfx_degrade((GfxRect){ 0, 0, NV_VTELA_W, 220 }, 0, 0, 2, pt, t);
}

static void osdnBarra(float x, float w, float frac, float buf, float atual, int fantasma, int foco,
                      const float *ticks, int nt, const float *marcas, int nm, float a) {
  float y = OSDN_BARRA_Y, h = OSDN_BARRA_H, ini[MKV_MAX_CAPS + 2], cy = y + h * 0.5f;
  int n = 0, i;
  ini[n++] = 0.0f;
  for (i = 0; i < nt && n < MKV_MAX_CAPS + 1; i++)
    if (ticks[i] > 0.005f && ticks[i] < 0.995f && ticks[i] - ini[n - 1] > 0.005f) ini[n++] = ticks[i];
  ini[n] = 1.0f;
  for (i = 0; i < n; i++) {
    float x0 = x + w * ini[i] + (i ? 2.0f : 0.0f), x1 = x + w * ini[i + 1] - (i + 1 < n ? 2.0f : 0.0f);
    float fim = fminf(x1, x + w * frac), bf = fminf(x1, x + w * buf);
    if (x1 - x0 < 2.0f) continue;
    gfx_cor((GfxRect){ x0, y, x1 - x0, h }, 0.25f, 1, 1, 1, 0.24f * a);
    if (bf > x0 + 1.0f && bf > fim) gfx_cor((GfxRect){ x0, y, bf - x0, h }, 0.25f, 1, 1, 1, 0.20f * a);
    if (fim > x0 + 1.0f) gfx_cor((GfxRect){ x0, y, fim - x0, h }, 0.25f, 0.97f, 0.97f, 0.98f, a);
  }
  for (i = 0; i < nm; i++)
    if (marcas[i] > 0.002f && marcas[i] < 0.998f)
      gfx_cor((GfxRect){ x + w * marcas[i] - 3.0f, y - 11.0f, 6.0f, 6.0f }, 0.5f, 1, 1, 1, 0.88f * a);
  if (fantasma && fabsf(atual - frac) * w >= 7.0f)
    gfx_cor((GfxRect){ x + w * atual - 2.0f, cy - 9.0f, 4.0f, 18.0f }, 0.5f, 1, 1, 1, 0.66f * a);
  { float r = 9.0f * (1.0f + 0.25f * osdn.cab.x), cx = x + w * frac;
    (void)foco;
    gfx_sombra_caixa((GfxRect){ cx - r, cy - r, r * 2, r * 2 }, r, 0, 1, 6, (unsigned)(0.5f * a * 255.0f));
    gfx_cor((GfxRect){ cx - r, cy - r, r * 2, r * 2 }, 0.5f, 1, 1, 1, a); }
}

// O que o botao em foco faz e em que estado esta: funcao em cima, estado embaixo.
static void osdnInfo(Uint32 agora, int id, const CatItem *c, float dy, float a) {
  float xr = osdn.fim, y1 = 764.0f + dy, y2 = 812.0f + dy;
  char b[220] = "";
  if (a < 0.004f) return;
  if (id == PLR_PLAY) {
    float lw = 0.0f, h = fileiraFormato(agora, 0, 0, a, 1, &lw), x = xr;
    if (h > 0.0f) { x -= lw; fileiraFormato(agora, x, y2 - h * 0.5f, a, 0, NULL); x -= 18.0f; }
    if (c && c->meta[0]) {
      const char *f = strstr(c->meta, " \xc2\xb7 ");
      int n = f ? (int)(f - c->meta) : (int)strlen(c->meta);
      snprintf(b, sizeof b, "%.*s", n > 60 ? 60 : n, c->meta);
      if (h > 0.0f) { gfx_cor((GfxRect){ x, y2 - 12.0f, 1, 24 }, 0, 1, 1, 1, 0.24f * a); x -= 18.0f; }
      osdnTexto(TXT_V2_LN, b, x, y2, 300, 1, a * 0.88f);
    }
    return;
  }
  if (id == PLR_PROXIMO) {
    const CatEp *e = player_proximo_episodio();
    GLuint t;
    if (!e) return;
    t = e->thumb[0] ? tex_obter_larg_qualquer(e->thumb, 480) : 0;
    if (t) {
      GfxRect r = { xr - 208.0f, 718.0f + dy, 208.0f, 117.0f };
      gfx_tex_aspect_atual = tex_aspecto(e->thumb);
      gfx_rect(r, t, GFX_ARTE_M6, 0, 0, 0, 14.0f / 117.0f, 1, 1, 1, a);
      gfx_tex_aspect_atual = 0.0f;
      xr -= 232.0f;
    }
    snprintf(b, sizeof b, i18n("T%d:E%d"), e->temporada, e->episodio);
    { char k[260]; snprintf(k, sizeof k, "%s  \xc2\xb7  %s", i18n("A seguir"), b); osdnTexto(TXT_V2_LN, k, xr, y1 - 8.0f, 620, 1, a * 0.88f); }
    osdnTexto(TXT_G30B, e->nome, xr, y2 - 12.0f, 620, 1, a);
    return;
  }
  if (id == PLR_CC) {
    int i = video_legenda_atual();
    const VideoFaixa *f = i >= 0 ? video_legenda(i) : NULL;
    const char *au = rotuloAudioOsd();
    snprintf(b, sizeof b, "%s", f && f->rotulo[0] ? f->rotulo : i18n(i >= 0 || legenda_ligada_em(legenda_geracao()) ? "Ligada" : "Desligada"));
    if (au[0]) { osdnTexto(TXT_V2_LN, i18n("\xc3\x81udio"), xr, y1, 260, 1, a * 0.88f); osdnTexto(TXT_G30B, au, xr, y2, 300, 1, a);
      { float w = fmaxf((float)txt_largura(TXT_G30B, au), (float)txt_largura(TXT_V2_LN, i18n("\xc3\x81udio")));
        xr -= fminf(w, 300.0f) + 40.0f; }
      gfx_cor((GfxRect){ xr, y1 - 14.0f, 1, 76 }, 0, 1, 1, 1, 0.20f * a); xr -= 40.0f; }
    osdnTexto(TXT_V2_LN, i18n("Legendas"), xr, y1, 260, 1, a * 0.88f);
    osdnTexto(TXT_G30B, b, xr, y2, 420, 1, a);
    return;
  }
  if (id == PLR_FONTES) {
    // O que esta tocando, medido: resolucao, HDR e som.
    int res = selotoca_resolucao(video_largura(), video_altura()), hd = selotoca_hdr(video_hdr(), video_tem_dolby_vision(), -1);
    snprintf(b, sizeof b, "%s%s%s%s%s", res >= 0 ? marca_formato_nome((FormatoMarca)res) : "", res >= 0 && hd >= 0 ? " " : "",
             hd >= 0 ? marca_formato_nome((FormatoMarca)hd) : "", video_tem_atmos() ? (res >= 0 || hd >= 0 ? ", " : "") : "", video_tem_atmos() ? "Atmos" : "");
  } else if (id == PLR_EPISODIOS && epE > 0) snprintf(b, sizeof b, i18n("T%d:E%d"), epT, epE);
  else if (id == PLR_OPTIONS) snprintf(b, sizeof b, "%s", i18n("Proporção, cenas, estatísticas"));
  if (b[0]) { osdnTexto(TXT_V2_LN, i18n(rotuloBotao(id)), xr, y1, 620, 1, a * 0.88f); osdnTexto(TXT_V2_36B, b, xr, y2, 860, 1, a); }
  else osdnTexto(TXT_V2_36B, i18n(rotuloBotao(id)), xr, y2, 620, 1, a);
}

static void osdnCaixa(int tipo, GfxRect r, float a) {
  int solido = !ajustes_vidro();
  float raio = r.h * 0.5f;
  if (tipo == 1) plrui_material_video(r, raio, a);
  else if (solido) gfx_cor(r, 0.5f, tipo == 2 ? 0.204f : 0.075f, tipo == 2 ? 0.212f : 0.078f, tipo == 2 ? 0.243f : 0.090f, a);
  else if (tipo == 2) gfx_cor(r, 0.5f, 1, 1, 1, 0.14f * a);
  else {
    plrui_superficie(r, raio, 1.0f, 0.18f * a, 1.0f, 0.08f * a);
    gfx_anel(r, 0.5f, 1.0f, 1, 1, 1, 0.22f * a);
  }
}

static void osdnBotoes(Uint32 agora, float dt, float a) {
  const float vI = OSDN_VAR[osdnVar].i, vG = OSDN_VAR[osdnVar].g, vP = OSDN_VAR[osdnVar].p, vZ = OSDN_VAR[osdnVar].z;
  const int nome = OSDN_VAR[osdnVar].nome, red = playerAnimReduzida();
  PlrAcao ac[PLR_NBTNS];
  int n = transporteAcoes(ac), k, foco = !barraFoco && !capFoco && !scrubbing && !skipFoco ? botao : -1, pf = -1, seg;
  float x[PLR_NBTNS], w[PLR_NBTNS], e = osdn.ini + vP, d = osdn.fim - vP;   // o circulo do foco encosta nas pontas da barra
  int ne = 0;
  for (k = 0; k < n; k++) { if (ac[k].id == foco) pf = k; if (osdnEsquerda(ac[k].id)) ne++; }
  // Seta segurada: a luz so acende e apaga, sem mola nem vizinho.
  seg = agora - osdn.trocou < 140;
  if (foco != osdn.botao) {
    int de = -1;
    for (k = 0; k < n; k++) if (ac[k].id == osdn.botao) de = k;
    if (!red && !seg && de >= 0 && pf >= 0 && osdnEsquerda(osdn.botao) == osdnEsquerda(foco))
      osdn.dx[foco].x = pf > de ? -9.0f : 9.0f;
    osdn.trocou = agora; osdn.botao = foco;
  }
  for (k = 0; k < n; k++) {
    int i = ac[k].id, on = i == foco;
    float alvoW = nome && on ? 20.0f + vZ + 10.0f + (float)txt_largura(TXT_G23B, i18n(rotuloBotao(i))) + 24.0f : vI;
    float viz = !red && !seg && pf >= 0 && abs(k - pf) == 1 && osdnEsquerda(i) == osdnEsquerda(foco) ? (k > pf ? 3.0f : -3.0f) : 0.0f;
    if (osdn.larg[i].x < 1.0f || osdn.pronto != osdnVar + 1) { osdn.larg[i].x = alvoW; osdn.larg[i].v = 0; }
    if (red) {
      osdn.foco[i].x = passoFadeReduzido(osdn.foco[i].x, on ? 1.0f : 0.0f, dt); osdn.foco[i].v = 0;
      osdn.larg[i].x = alvoW; osdn.dx[i].x = osdn.viz[i].x = 0.0f;
    } else {
      osdnMola(&osdn.foco[i].x, &osdn.foco[i].v, on ? 1.0f : 0.0f, dt, 22.0f, on && !seg ? 0.72f : 1.0f);
      osdnMola(&osdn.larg[i].x, &osdn.larg[i].v, alvoW, dt, 18.0f, 0.90f);
      osdnMola(&osdn.dx[i].x, &osdn.dx[i].v, 0.0f, dt, 20.0f, 0.86f);
      osdnMola(&osdn.viz[i].x, &osdn.viz[i].v, viz, dt, 20.0f, 0.90f);
    }
    w[k] = osdn.larg[i].x;
  }
  osdn.pronto = osdnVar + 1;
  for (k = 0; k < ne; k++) { x[k] = e; e += w[k] + vG; }
  for (k = n - 1; k >= ne; k--) { d -= w[k]; x[k] = d; d -= vG; }
  if (OSDN_VAR[osdnVar].caixa) {
    float y = OSDN_BTN_CY - vI * 0.5f - vP, h = vI + vP * 2.0f;
    if (ne > 0) osdnCaixa(OSDN_VAR[osdnVar].caixa, (GfxRect){ x[0] - vP, y, x[ne - 1] + w[ne - 1] - x[0] + vP * 2.0f, h }, a);
    if (n > ne) osdnCaixa(OSDN_VAR[osdnVar].caixa, (GfxRect){ x[ne] - vP, y, x[n - 1] + w[n - 1] - x[ne] + vP * 2.0f, h }, a);
  }
  for (seg = 0; seg < 2; seg++) for (k = 0; k < n; k++) {
    int i = ac[k].id;
    if ((i == foco) != seg) continue;   // o focado por ultimo, por cima dos vizinhos
    { float f = osdn.foco[i].x, fc = anim_clamp(f, 0.0f, 1.0f), al = a * (ac[k].habilitada ? 1.0f : 0.35f);
      float z = red ? 1.0f : 1.0f + (nome ? 0.04f : 0.10f) * f, W = w[k] * z, H = vI * z, ic = vZ * z;
      float cx = x[k] + w[k] * 0.5f + osdn.dx[i].x + osdn.viz[i].x, cy = OSDN_BTN_CY - (red ? 0.0f : 2.5f * f);
      GfxRect r = { cx - W * 0.5f, cy - H * 0.5f, W, H };
      int aberto_ = nome && w[k] > vI + 1.0f;
      float ix = r.x + (aberto_ ? 20.0f * z : (H - ic) * 0.5f), t = 0.953f + (0.043f - 0.953f) * fc;
      if (nome) {
        if (ajustes_vidro()) plrui_superficie(r, H * 0.5f, 1.0f, 0.18f * al * (1 - fc), 1.0f, 0.08f * al * (1 - fc));
        else gfx_cor(r, 0.5f, 0.114f, 0.118f, 0.137f, al * (1 - fc));
      }
      if (fc > 0.01f) {
        gfx_sombra_caixa(r, H * 0.5f, 0, 6, 20, (unsigned)(0.35f * al * fc * 255.0f));
        plrui_superficie(r, H * 0.5f, 1.0f, al * fc, 0.925f, al * fc);
      }
      if (fc < 0.99f && !nome && !OSDN_VAR[osdnVar].caixa)
        gfx_icone((GfxRect){ ix, cy - ic * 0.5f + 1.5f, ic, ic }, osdnIcone(i), 0, 0, 0, al * 0.45f * (1 - fc));
      gfx_icone((GfxRect){ ix, cy - ic * 0.5f, ic, ic }, osdnIcone(i), t, t, t, al);
      if (aberto_ && fc > 0.05f) {
        TxtLinha l = txt_linha(TXT_G23B, i18n(rotuloBotao(i)), 11, 12, 14, 255);
        gfx_recorte(r.x, r.y, r.w, r.h);
        txt_desenhar_alpha(l, ix + ic + 10.0f, cy - (float)l.h * 0.5f, al * anim_clamp((fc - 0.45f) / 0.4f, 0, 1));
        gfx_sem_recorte();
      }
      if (ponteiroNoPlayer() && a > 0.3f)
        ponteiro_alvo(r.x, r.y, r.w, r.h, ac[k].habilitada ? ponteiroBotao : NULL,
                      ac[k].habilitada ? ponteiroAtivarBotao : ponteiroBotaoInativo, i, 0);
    }
  }
}

// A margem da barra, igual dos dois lados: cabe o tempo restante a direita dela.
static float osdnMargem(float dur) {
  char g[24];
  plrui_tempo(g, sizeof g, dur);
  for (int i = 0; g[i]; i++) if (g[i] != ':') g[i] = '0';   // largura fixa: a barra nao anda com os segundos
  return PLR_MARGEM + (float)txt_largura(TXT_G26B, g) + (float)txt_largura(TXT_G26B, "\xe2\x88\x92") + 24.0f;
}
// A barra, com capitulos, cortes, marcas e os dois tempos. O OSD e o painel de pausa usam a mesma.
typedef struct { MkvCap cc[MKV_MAX_CAPS]; int nc, filme; float x0, x1, frac; double off, tot; } OsdnGeo;
static void osdnTrilho(Uint32 agora, float dt, float a, OsdnGeo *G) {
  double off = 0, tot = 0, dur, val;
  int filme = barraFilme(&off, &tot), red = playerAnimReduzida(), nc = 0, nCaps = 0, nT = 0, nM = 0, i;
  float frac, atual, buf, caps[16], ticks[MKV_MAX_CAPS + 16], marcas[16], x0, x1;
  char t1[24], t2[24], tr[28];
  MkvCap *cc = G->cc;
  dur = filme ? tot : (double)duracaoSeg;
  if (dur < 1.0) dur = 1.0;
  if (!filme) { off = 0.0; nc = duracaoSeg > 1.0f ? capitulosDoArquivo(cc, MKV_MAX_CAPS) : 0; }
  atual = anim_clamp((float)((off + (scrubbing ? scrubInicio : posVis)) / dur), 0.0f, 1.0f);
  frac = anim_clamp((float)((off + posVis) / dur), 0.0f, 1.0f);
  buf = anim_clamp((float)((off + video_buffer_fim()) / dur), 0.0f, 1.0f);
  if (capAnim > 0.005f && nc >= 2) {   // a cabeca acompanha o capitulo em foco
    float p = anim_clamp(capPos, 0.0f, (float)(nc - 1));
    int a0 = (int)floorf(p), a1 = a0 + 1 < nc ? a0 + 1 : a0;
    double t = cc[a0].inicio + (cc[a1].inicio - cc[a0].inicio) * (p - (float)a0);
    frac = anim_mistura(frac, anim_clamp((float)(t / dur), 0.0f, 1.0f), capAnim);
  }
  // Capitulos do arquivo e cortes da abertura/creditos, em ordem.
  if (filme) nCaps = partes_barra_limites(duracaoSeg, caps, 7);
  { IntroTrecho it[8]; int nt = intro_trechos(it, 8);
    for (i = 0; i < nt && nCaps < 15; i++) {
      caps[nCaps++] = (float)((off + it[i].inicio) / dur);
      if (it[i].fim > 0.0 && nCaps < 16) caps[nCaps++] = (float)((off + it[i].fim) / dur);
    } }
  for (i = 0; i < nc; i++) if (cc[i].inicio > 0.5) ticks[nT++] = (float)(cc[i].inicio / dur);
  for (i = 0; i < nCaps; i++) ticks[nT++] = caps[i];
  for (i = 1; i < nT; i++) { float v = ticks[i]; int j = i; while (j > 0 && ticks[j - 1] > v) { ticks[j] = ticks[j - 1]; j--; } ticks[j] = v; }
  if (ajustes_marcar_cena()) nM = cenasMarcasBarra(marcas, 16, 0.0, dur, NULL, NULL);
  // Os dois tempos moram na linha da barra: o decorrido e o que falta.
  val = frac * dur;
  plrui_tempo(t1, sizeof t1, (float)val);
  plrui_tempo(t2, sizeof t2, (float)(dur - val));
  snprintf(tr, sizeof tr, "\xe2\x88\x92%s", t2);
  x0 = osdnMargem((float)dur); x1 = NV_VTELA_W - x0;
  { float alvo = barraFoco || scrubbing || capFoco ? 1.0f : 0.0f;
    if (red) osdn.cab.x = alvo; else osdnMola(&osdn.cab.x, &osdn.cab.v, alvo, dt, 22.0f, 0.72f); }
  barraPtrX = x0; barraPtrW = x1 - x0; osdn.ini = x0; osdn.fim = x1;
  if (ponteiroNoPlayer() && a > 0.3f) {
    ponteiro_alvo(x0, OSDN_BARRA_Y - 14.0f, x1 - x0, OSDN_BARRA_H + 28.0f, ponteiroBarra, ponteiroBuscar, 0, 0);
    ponteiro_alvo_arrastavel();
  }
  osdnBarra(x0, x1 - x0, frac, buf, atual, scrubbing || capAnim > 0.01f, barraFoco, ticks, nT, marcas, nM, a);
  // O decorrido acompanha a bolinha, e so quando a barra esta em uso. Com miniatura
  // (ou a fileira de capitulos) o tempo ja esta em cima do quadro.
  { int mini = (scrubbing || seekAnim > 0.01f) && ajustes_seekr_habilitado() && seekr_tem_chave() && seekr_estado() == SEEKR_PRONTO;
    float m = (float)txt_largura(TXT_G26B, t1) * 0.5f, f = osdn.cab.x * (1.0f - capAnim);
    if (!mini && f > 0.01f)
      osdnTexto(TXT_G26B, t1, anim_clamp(x0 + (x1 - x0) * frac, x0 + m, x1 - m) - m, OSDN_BARRA_Y - 30.0f + (red ? 0.0f : 8.0f * (1.0f - anim_clamp(f, 0, 1))), 260, 0, a * anim_clamp(f, 0, 1)); }
  osdnTexto(TXT_G26B, tr, NV_VTELA_W - PLR_MARGEM, OSDN_BARRA_Y + 5.0f, 260, 1, a);
  desenharCapitulos(agora, x0, x1 - x0, OSDN_BARRA_Y, a, -1.0f);   // so a mola e os limites da fileira
  G->nc = nc; G->filme = filme; G->x0 = x0; G->x1 = x1; G->frac = frac; G->off = off; G->tot = tot;
}
static float osdnDt(Uint32 agora) {
  float dt = osdn.t && agora - osdn.t < 200 ? (float)(agora - osdn.t) / 1000.0f : 0.016f;
  osdn.t = agora;
  return dt > 0.05f ? 0.05f : dt;
}
static void osdnTrilhoPausa(Uint32 agora, float a) {
  static OsdnGeo g;
  if (a <= 0.004f || !osdNovo()) return;
  ESCALA_INI(); osdnTrilho(agora, osdnDt(agora), a, &g); ESCALA_FIM();
}
static void osdNovoDesenhar(Uint32 agora, float a, float ac, const CatItem *c) {
  static OsdnGeo g;
  const MkvCap *cc = g.cc;
  float dt = osdnDt(agora), abre = fmaxf(seekAnim, capAnim), solto = ac * (1.0f - abre), x0, x1, frac;
  int red = playerAnimReduzida(), nc, filme;
  double off, tot;
  osdnTrilho(agora, dt, a, &g);
  nc = g.nc; filme = g.filme; x0 = g.x0; x1 = g.x1; frac = g.frac; off = g.off; tot = g.tot;

  // Titulo no alto: logo, filete e episodio. Com a Ilha a esquerda, comeca depois dela.
  if (ac > 0.005f) {
    const char *marca = c ? artehero_logo_sessao(c) : NULL;
    GLuint logo = marca ? tex_obter_larg_qualquer(marca, 480) : 0;
    float x = PLR_MARGEM, cy = 63.0f;
    GfxRect ir;
    if (!plrilha_direita() && plrilha_rect(&ir)) x = ir.x + ir.w + 32.0f;
    if (logo) {
      float ar = tex_aspecto(marca), h = 40.0f, w = ar > 0.0f ? h * ar : 240.0f;
      // Logo quase quadrado ganha altura; o muito comprido para em 300 px.
      if (w < 120.0f) { h = 64.0f; w = ar > 0.0f ? h * ar : w; }
      if (w > 300.0f) { w = 300.0f; h = w / ar; }
      gfx_rect((GfxRect){ x, cy - h * 0.5f, w, h }, logo, tex_marca_escura(marca) ? GFX_MARCA : GFX_TEXTO, 0, 0, 0, 0, .95f, .95f, .97f, ac);
      x += w;
    } else if (c && c->titulo[0]) {
      osdnTexto(TXT_G30B, c->titulo, x, cy, 620, 0, ac);
      x += fminf((float)txt_largura(TXT_G30B, c->titulo), 620.0f);
    }
    { char ep[300]; const char *pr = partesRotulo();
      snprintf(ep, sizeof ep, "%s", linhaEp[0] ? linhaEp : pr);
      if (ep[0]) {
        gfx_cor((GfxRect){ x + 24.0f, cy - 15.0f, 1, 30 }, 0, 1, 1, 1, 0.24f * ac);
        osdnTexto(TXT_TV_ROTULO, ep, x + 49.0f, cy, 700, 0, ac);
      } }
  }
  // Capitulo que toca, a esquerda; a direita, o que o botao em foco faz.
  if (solto > 0.005f && nc >= 2) {
    int k = capituloEm(cc, nc, posSeg);
    char b[40], nb[48];
    if (k >= 0) {
      snprintf(b, sizeof b, i18n("Capítulo %d"), k + 1);
      if (cc[k].nome[0]) { osdnTexto(TXT_V2_LN, b, x0, 764.0f, 600, 0, solto * 0.88f); osdnTexto(TXT_V2_36B, capituloNome(cc, k, nb, sizeof nb), x0, 812.0f, 770, 0, solto); }
      else osdnTexto(TXT_V2_36B, b, x0, 812.0f, 600, 0, solto);
      // Clicar no nome abre a fileira (Magic Remote). Para antes da faixa da barra: arrastar no trilho continua buscando.
      if (ponteiroNoPlayer() && a > 0.3f && !capFoco) {
        float w = fminf((float)txt_largura(TXT_V2_36B, cc[k].nome[0] ? capituloNome(cc, k, nb, sizeof nb) : b), 770.0f);
        ponteiro_alvo(x0 - 6.0f, 744.0f, w + 12.0f, 96.0f, NULL, ponteiroAbrirCapitulos, 0, 0);
      }
    }
  }
  { int alvo = OSDN_VAR[osdnVar].nome ? PLR_PLAY : botao;
    if (alvo != osdn.info) { osdn.info = alvo; osdn.infoA = 0.0f; }
    osdn.infoA = red ? passoFadeReduzido(osdn.infoA, 1.0f, dt) : anim_mola(osdn.infoA, 1.0f, dt, 18.0f);
    if (solto > 0.005f && !barraFoco) {
      osdnInfo(agora, osdn.info, c, red ? 0.0f : 12.0f * (1.0f - osdn.infoA), solto * osdn.infoA);
    } }
  seekrMiniatura(x0, x1 - x0, frac, OSDN_BARRA_Y, a);
  desenharFileiraCap(agora, x0, x1 - x0, frac, OSDN_BARRA_Y, a);
  if (ac > 0.01f) osdnBotoes(agora, dt, ac);
  plrilha_relogio(a * fmaxf(cheio, abre),
                  vel_tempo_real((filme ? tot - off : (double)duracaoSeg) - (scrubbing ? scrubInicio : (double)posSeg), velMed.efetiva));
}
