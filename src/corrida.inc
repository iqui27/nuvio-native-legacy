// PAGINA CORRIDA (29/12): o estilo de pagina que entrou no lugar da Orbita.
// Desenho: fluxo-detalhes.pen, pranchas "Pagina corrida". Mesmo motor da Vitrine
// (cinemab.inc): uma tela por vez, Cima/Baixo trocam. A diferenca: cada tela
// junta duas ou tres partes, e Cima/Baixo andam entre elas antes de trocar.
//
// Telas (o id e o da secao do motor que hospeda):
//   CB_EPI    Episodios (serie)          temporadas | episodios
//   CB_PROG   Progresso                  cenas | botoes
//   CB_AVAL   Avaliacoes                 reacoes | resenhas
//   CB_SOBRE  Sobre + Elenco             elenco
//   CB_COL    Colecao (ou Temporadas) + Trailers
//   CB_MUSICA Musica + Resenhas          player | resenhas | acoes
//   CB_CIT    Citacoes                   (a tela da Vitrine)
//   CB_DET    Ficha + Mais como este     botoes | cartazes
//
// Incluido por cinemab.inc: usa o estado e as teclas das secoes que ja existem.

static void cbIrPara(int pos);

enum { CR_UNICA, CR_CENAS, CR_BOTOES, CR_REACOES, CR_CARDS, CR_ACOES, CR_POSTERS, CR_TRAILERS,
       CR_PLAYER, CR_FICHA, CR_REL, CR_TRSOM, CR_VERFILMO, CR_FAIXAS, CR_EPTOCAR };
static int   cbCorFx;                          // Musica: faixa em foco na lista
static int   cbZona = CR_UNICA;
static int   cbCorSel = -1, cbCorBot;          // Progresso: cena escolhida (-1 = onde parou) e botao
static float cbCorPos, cbCorPosV;              // Progresso: a fita
static int   cbCorReFoco, cbCorReAcao;         // resenha em foco e acao (Ler, Util, Escrever, Todas)
static float cbCorRePos, cbCorRePosV;
static int   cbCorColIni;                      // o foco da colecao ja foi para a parte atual
static float cbCorTrPos, cbCorTrPosV, cbCorEpPos, cbCorEpPosV, cbCorTpPos, cbCorTpPosV;
static int   cbCorTpFoco, cbCorFicha;

#define CR_X    96.0f
#define CR_DIR  1824.0f
#define CR_LARG 1728.0f

static int cbCorrida(void) { return ajustes_pagina_corrida(); }

// ---- pecas ------------------------------------------------------------------
static void cbCorFundo(float a) {
  GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  if (a <= 0.002f) return;
  fundo_desenhar_modo(FUNDO_BORRADA, tela, 0.0f, arteDe(idx), a);
  gfx_cor(tela, 0.0f, 0.02f, 0.02f, 0.025f, 0.62f * a);
}
static void cbCorTitulo(const char *s, float y, float a) { cbTexto(TXT_CB_32B, s, NV_C_GLASS_FG, CR_X, y, a); }
static void cbCorDir(TxtEstilo est, const char *s, unsigned cor, float x, float y, float a) {
  cbTexto(est, s, cor, x - cbTextoLarg(est, s), y, a);
}
static float cbCorCorta(TxtEstilo est, const char *s, unsigned cor, float x, float y, float w, float a) {
  TxtLinha l;
  if (!s || !s[0] || a <= 0.002f) return 0.0f;
  l = txt_linha_corta_bruta(est, s, GFX_TOK_BYTES(cor), 255, w);
  txt_desenhar_alpha(l, x, y, a * GFX_TOK_A(cor));
  return (float)l.w;
}
static float cbCorBotao(float x, float y, const char *ico, const char *rot, float f, float a) {
  return bt(x, y, BT_FINO, ico, rot, NULL, 0, NULL, f, BT_PAGINA, a);
}
static float cbCorBotaoW(const char *ico, const char *rot) { return bt_larg(ico, rot, NULL, BT_FINO); }
// O tom claro do destaque (numeros e barras sobre o fundo) em tres degraus de
// nota: mesma cor, menos viva quando a nota e menor.
static int cbCorNivel(int n100) { return n100 > 82 ? 0 : n100 >= 70 ? 1 : 2; }
static void cbCorTom(int nivel, float *r, float *g, float *b) {
  static const float K[3] = { 0.0f, 0.30f, 0.62f }, D[3] = { 1.0f, 0.93f, 0.84f };
  float c[3], y;
  ajustes_acento_marca(&c[0], &c[1], &c[2]);
  y = 0.299f * c[0] + 0.587f * c[1] + 0.114f * c[2];
  *r = (c[0] + (y - c[0]) * K[nivel]) * D[nivel];
  *g = (c[1] + (y - c[1]) * K[nivel]) * D[nivel];
  *b = (c[2] + (y - c[2]) * K[nivel]) * D[nivel];
}
static unsigned cbCorTomCor(int nivel) {
  float c[3];
  cbCorTom(nivel, &c[0], &c[1], &c[2]);
  return cbRgb(c, 1.0f);
}
static float cbCorMola(float *pos, float *vel, float alvo) {
  if (anim_politica_reduzida) { *pos = alvo; *vel = 0.0f; }
  else *pos = anim_mola2(vel, *pos, alvo, cbDt, NV_MOTION_GLIDE_W);
  if (fabsf(*pos - alvo) < 0.002f && fabsf(*vel) < 0.01f) *pos = alvo;
  return *pos;
}
// Uma imagem em foco: sobe com a sombra justa (a mesma pose dos botoes).
static void cbCorFoto(const char *url, GfxRect r, float raio, float f, float a) {
  BtAntes ant = bt_ergue(r, raio, f, MOVF_BOTAO, a);
  cbRetrato(url, r, raio, a);
  bt_fio(r, raio, f, a);
  bt_fim(ant);
}

// ---- Progresso ---------------------------------------------------------------
#define CR_CENAS_MAX 200
typedef struct { char nome[120]; char img[600]; double ini, fim; int ep, t, e; } CrCena;
static CrCena crCena[CR_CENAS_MAX];
static int crN, crAtual;          // cenas e a que esta tocando
static double crPos, crDur;       // ponto onde a pessoa parou, em segundos
static int crSerie;

// Monta a fita: capitulos guardados (filme) ou os episodios da temporada atual
// (serie). 0 = nao ha o que mostrar e vale a tela da Vitrine.
static int cbCorProgLer(void) {
  const CatItem *ci = cat_item(idx);
  static MkvCap caps[MKV_MAX_CAPS];
  static char feito[64];
  static double dur;
  static int ncap;
  static Uint32 lido;
  char ch[64];
  int i;
  crN = 0; crAtual = 0; crSerie = ehSerie();
  if (!ci || !ci->imdb[0]) return 0;
  if (!crSerie) {
    Uint32 agora = SDL_GetTicks();
    if (ci->progresso <= 0) return 0;
    snprintf(ch, sizeof ch, "%s", ci->imdb);
    // O disco e lido ao trocar de titulo e de tempos em tempos (o player pode
    // ter acabado de gravar), nunca a cada quadro.
    if (strcmp(ch, feito) || agora - lido > 4000u) {
      snprintf(feito, sizeof feito, "%s", ch);
      ncap = captit_ler(ci->imdb, 0, 0, &dur, caps, MKV_MAX_CAPS);
      lido = agora;
    }
    if (ncap < 2) return 0;
    crDur = dur;
    crPos = ci->restanteMin > 0 && crDur > ci->restanteMin * 60.0 ? crDur - ci->restanteMin * 60.0
                                                                 : crDur * ci->progresso / 100.0;
    for (i = 0; i < ncap && i < CR_CENAS_MAX; i++) {
      CrCena *c = &crCena[crN++];
      const char *u = NULL;
      memset(c, 0, sizeof *c);
      if (caps[i].nome[0]) snprintf(c->nome, sizeof c->nome, "%s", caps[i].nome);
      else snprintf(c->nome, sizeof c->nome, i18n("Capítulo %d"), i + 1);
      c->ini = caps[i].inicio; c->fim = i + 1 < ncap ? caps[i + 1].inicio : crDur;
      // A foto do capitulo; sem ela, uma arte do titulo (nao e a cena).
      if (!captit_imagem(ci->imdb, 0, 0, i, c->img, sizeof c->img)) {
        int n = cbartes_n();
        u = n > 0 ? cbartes_url(i % n) : NULL;
        if (!u) u = arteDe(idx);
        snprintf(c->img, sizeof c->img, "%s", u ? u : "");
      }
    }
    crAtual = captit_em(caps, ncap, crPos);
    return crN;
  }
  { static CbProg p;
    double t = 0.0;
    int temp;
    cbProgDados(&p);
    if (p.atual < 0) return 0;
    temp = p.temp[p.atual];
    for (i = 0; i < p.n && crN < CR_CENAS_MAX; i++) {
      const CatEp *e;
      CrCena *c;
      if (p.temp[i] != temp || !(e = cat_episodio(idx, p.abs[i]))) continue;
      c = &crCena[crN];
      memset(c, 0, sizeof *c);
      snprintf(c->nome, sizeof c->nome, "%s", epOculto(e) ? i18n("Sem spoilers") : e->nome);
      snprintf(c->img, sizeof c->img, "%s", e->thumb[0] && !epOculto(e) ? e->thumb : arteDe(idx) ? arteDe(idx) : "");
      c->t = e->temporada; c->e = e->episodio;
      c->ini = t; t += p.min[i] * 60.0; c->fim = t;
      if (i == p.atual) { crAtual = crN; crPos = c->ini + (c->fim - c->ini) * p.atualPct / 100.0; }
      crN++;
    }
    crDur = t;
    return crN; }
}

// A fita e refeita no maximo a cada quarto de segundo: varias perguntas por
// quadro usam a mesma.
static int cbCorProgMontar(void) {
  static Uint32 quando;
  static int titulo = -1, n;
  Uint32 agora = SDL_GetTicks();
  if (titulo != idx || agora - quando > 250u) { titulo = idx; quando = agora; n = cbCorProgLer(); }
  return n;
}

static void cbCorProgTocar(int i, int doInicio) {
  const CatItem *ci = cat_item(idx);
  if (!ci || i < 0 || i >= crN) return;
  if (crSerie) detail_selecionar_episodio(crCena[i].t, crCena[i].e);
  if (doInicio) { pedDoInicio = 1; return; }
  if (!crSerie && i != crAtual) player_pedir_posicao(ci->imdb, 0, 0, crCena[i].ini);
  pedReproduzir = 1; pedReproduzirExterno = 0;
}

static int cbCorProgTecla(SDL_Keycode k, int ok) {
  int sel = cbCorSel < 0 ? crAtual : cbCorSel;
  if (k == SDLK_LEFT || k == SDLK_RIGHT) {
    int d = k == SDLK_RIGHT ? 1 : -1;
    if (cbZona == CR_BOTOES) { if (cbCorBot + d < 0 || cbCorBot + d > 1) return 0; cbCorBot += d; return 1; }
    if (sel + d < 0 || sel + d >= crN) return 0;
    cbCorSel = sel + d == crAtual ? -1 : sel + d;
    return 1;
  }
  if (ok == 2) cbCorProgTocar(sel, cbZona == CR_BOTOES && cbCorBot == 1);
  return ok ? 1 : 0;
}

// Os lugares da fita, da segunda a esquerda ate a terceira a direita.
static GfxRect cbCorProgLugar(float d) {
  static const GfxRect L[6] = { { -232, 388, 320, 180 }, { 96, 388, 320, 180 }, { 440, 208, 960, 540 },
                                { 1424, 388, 320, 180 }, { 1768, 388, 320, 180 }, { 2112, 388, 320, 180 } };
  float x = anim_clamp(d + 2.0f, 0.0f, 5.0f), k;
  int i = (int)x;
  if (i > 4) i = 4;
  k = x - (float)i;
  return (GfxRect){ anim_mistura(L[i].x, L[i + 1].x, k), anim_mistura(L[i].y, L[i + 1].y, k),
                    anim_mistura(L[i].w, L[i + 1].w, k), anim_mistura(L[i].h, L[i + 1].h, k) };
}

static void cbCorProg(float a) {
  static char donoB, donoD;
  int sel, i, botoes = cbZona == CR_BOTOES;
  float pos, ar, ag, ab;
  char l[200], d1[32];
  if (cbCorSel >= crN) cbCorSel = -1;
  sel = cbCorSel < 0 ? crAtual : cbCorSel;
  if (cbRelogio < 0.02f) { cbCorPos = (float)sel; cbCorPosV = 0.0f; }
  pos = cbCorMola(&cbCorPos, &cbCorPosV, (float)sel);
  cbCorTom(0, &ar, &ag, &ab);
  cbCorTitulo(i18n("Progresso"), 128.0f, a);
  for (i = 0; i < crN; i++) {
    float d = (float)i - pos, longe, barra = 0.0f;
    GfxRect r, tr;
    if (d < -2.2f || d > 3.2f) continue;
    r = cbCorProgLugar(d);
    longe = anim_clamp(fabsf(d), 0.0f, 1.0f);
    if (r.x < NV_TELA_W && r.x + r.w > 0.0f) {
      float raio = anim_mistura(32.0f, 20.0f, longe);
      if (longe < 0.5f) { gfx_sombra_caixa(r, raio, 0, 24, 60, cbAlfa(NV_C_FLOW00_SHADOW, a * (1.0f - longe))); }
      cbRetrato(crCena[i].img, r, raio, a);
      if (longe > 0.01f) gfx_cor(r, raio / r.h, 0.0f, 0.0f, 0.0f, 0.45f * longe * a);
      if (i == sel && !botoes) gfx_anel(r, raio / r.h, 3.0f, GFX_TOK_RGB(NV_C_GLASS_FG), a * (1.0f - longe));
    }
    // A barra do capitulo, embaixo da cena dele: cheia ate onde a pessoa parou.
    tr = (GfxRect){ r.x, 796.0f, r.w, 6.0f };
    if (i < crAtual) barra = 1.0f;
    else if (i == crAtual && crCena[i].fim > crCena[i].ini)
      barra = anim_clamp((float)((crPos - crCena[i].ini) / (crCena[i].fim - crCena[i].ini)), 0.0f, 1.0f);
    gfx_cor(tr, 0.5f, 1, 1, 1, 0.22f * a);
    if (barra > 0.001f) { GfxRect ch = tr; ch.w *= barra; gfx_cor(ch, 0.5f, ar, ag, ab, a); }
    if (i == crAtual) gfx_cor((GfxRect){ tr.x + tr.w * barra - 12.0f, 787.0f, 24.0f, 24.0f }, 0.5f, ar, ag, ab, a);
  }
  // O disco de tocar no meio da cena grande.
  { float f = 1.0f - anim_clamp(fabsf(pos - (float)sel) * 3.0f, 0.0f, 1.0f);
    float q = foco_vivo(&donoD, 0, !botoes);
    GfxRect disco = { 872.0f, 430.0f, 96.0f, 96.0f };
    gfx_cor(disco, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), 0.92f * f * a);
    gfx_anel((GfxRect){ 856.0f, 414.0f, 128.0f, 128.0f }, 0.5f, 3.0f, GFX_TOK_RGB(NV_C_GLASS_FG), (0.35f + 0.65f * q) * f * a);
    gfx_icone((GfxRect){ 902.0f, 460.0f, 36.0f, 36.0f }, "aj_play", GFX_TOK_RGB(NV_C_BG_NEUTRAL), f * a); }
  cbCorCorta(TXT_CB_40B, crCena[sel].nome, NV_C_GLASS_FG, 440.0f, 832.0f, 640.0f, a);
  if (crSerie) snprintf(l, sizeof l, i18n("T%d:E%d"), crCena[sel].t, crCena[sel].e);
  else snprintf(l, sizeof l, i18n("Capítulo %d de %d"), sel + 1, crN);
  if (sel == crAtual) {
    double falta = (crSerie ? crCena[sel].fim : crDur) - crPos;
    char f[64];
    cbDuracao((int)(falta / 60.0 + 0.5), d1, sizeof d1);
    snprintf(f, sizeof f, i18n("faltam %s"), d1);
    snprintf(l + strlen(l), sizeof l - strlen(l), " \xc2\xb7 %s", f);
  } else {
    cbDuracao((int)((crCena[sel].fim - crCena[sel].ini) / 60.0 + 0.5), d1, sizeof d1);
    snprintf(l + strlen(l), sizeof l - strlen(l), " \xc2\xb7 %s", d1);
  }
  cbCorCorta(TXT_CB_22M, l, cbRgb((float[]){ ar, ag, ab }, 1.0f), 440.0f, 890.0f, 640.0f, a);
  { const char *r0 = sel == crAtual ? i18n("Continuar") : i18n("Assistir daqui"), *r1 = i18n("Do início");
    float w0 = bt_larg(NULL, r0, NULL, BT_ACAO), w1 = bt_larg(NULL, r1, NULL, BT_ACAO), x = 1400.0f - w0 - 12.0f - w1;
    bt(x, 844.0f, BT_ACAO, NULL, r0, NULL, 0, NULL, foco_vivo(&donoB, 0, botoes && cbCorBot == 0), BT_PAGINA, a);
    bt(x + w0 + 12.0f, 844.0f, BT_ACAO, NULL, r1, NULL, 0, NULL, foco_vivo(&donoB, 1, botoes && cbCorBot == 1), BT_PAGINA, a); }
}

// ---- resenhas em cartoes (Avaliacoes e Musica) -------------------------------
static int cbCorNRe(void) { int n = extras_n_comentarios(); return n > 24 ? 24 : n; }

// ---- Avaliacoes ----------------------------------------------------------------
static void cbCorReacoes(float a) {
  static char dono;
  const CatItem *ci = cat_item(idx);
  char chave[96];
  float w[DETHERO_NOTA_N], x = CR_DIR;
  int i, nota;
  if (!ci) return;
  cbReaGarantir();
  cbReaChave(chave);
  nota = chave[0] ? reacao_nota(chave) : 0;
  for (i = 0; i < DETHERO_NOTA_N; i++) { w[i] = cbCorBotaoW(CB_REA_ICO[i], i18n(CB_REA_ROT[i])); x -= w[i] + (i ? 12.0f : 0.0f); }
  for (i = 0; i < DETHERO_NOTA_N; i++) {
    int marcado = i == DETHERO_NOTA_SINO ? agenda_lembrete(ci->imdb) : nota > 0 && dethero_nota_item(nota) == i;
    cbCorBotao(x, 126.0f, CB_REA_ICO[i], i18n(CB_REA_ROT[i]), foco_vivo(&dono, i, cbZona == CR_REACOES && cbReaFoco == i), a);
    if (marcado) gfx_anel((GfxRect){ x, 126.0f, w[i], BT_FINO }, 0.5f, 2.0f, GFX_TOK_RGB(NV_C_GLASS_FG_88), a);
    x += w[i] + 12.0f;
  }
}

static void cbCorCartaoMedia(int media, int nf, int critica, int publico, float a) {
  GfxRect r = { CR_X, 216.0f, 600.0f, 768.0f };
  const Acetinado *m = cbAcet();
  static const float K[3] = { 0.0f, 0.24f, 0.52f }, D[3] = { 1.0f, 0.92f, 0.82f };
  const float p[2] = { 0, 1 };
  unsigned c[2], tinta = cbRgb(m->tinta, 1.0f);
  int i, nivel = cbCorNivel(media);
  char s[64];
  float ic = m->tinta[0];
  for (i = 0; i < 2; i++) {
    const float *o = i ? m->baixo : m->cima;
    float y = 0.299f * o[0] + 0.587f * o[1] + 0.114f * o[2], v[3];
    int k;
    for (k = 0; k < 3; k++) v[k] = (o[k] + (y - o[k]) * K[nivel]) * D[nivel];
    c[i] = cbRgb(v, a);
  }
  gfx_sombra_caixa(r, 24.0f, 0, 16, 36, movfoco_cor(0, 0, 0, 0.45f * a));
  gfx_degrade(r, 24.0f, 0, 2, p, c);
  for (i = 0; i < 2; i++) {
    const char *arq = extras_caminho_marca_nome(i ? "louro_d" : "louro_e");
    GLuint tex = tex_obter(arq);
    if (tex) { gfx_tex_aspect_atual = 0.0f;
      gfx_rect((GfxRect){ r.x + (i ? 374.0f : 26.0f), r.y + 86.0f, 200.0f, 350.0f }, tex, GFX_TEXTO, 0, 0, 0, 0.0f, m->tinta[0], m->tinta[1], m->tinta[2], a); }
  }
  snprintf(s, sizeof s, "%d", media);
  cbTexto(TXT_V2_NUM150, s, tinta, r.x + (r.w - cbTextoLarg(TXT_V2_NUM150, s)) * 0.5f, r.y + 160.0f, a);
  cbTexto(TXT_CB_28B, i18n("Média das fontes"), tinta, r.x + (r.w - cbTextoLarg(TXT_CB_28B, i18n("Média das fontes"))) * 0.5f, r.y + 470.0f, a);
  snprintf(s, sizeof s, i18n(nf == 1 ? "de 100 · %d fonte" : "de 100 · %d fontes"), nf);
  cbTexto(TXT_CB_22R, s, tinta, r.x + (r.w - cbTextoLarg(TXT_CB_22R, s)) * 0.5f, r.y + 522.0f, a * 0.86f);
  gfx_cor((GfxRect){ r.x + 48.0f, r.y + 590.0f, 504.0f, 1.0f }, 0, m->tinta[0], m->tinta[1], m->tinta[2], 0.2f * a);
  gfx_cor((GfxRect){ r.x + 300.0f, r.y + 626.0f, 1.0f, 96.0f }, 0, m->tinta[0], m->tinta[1], m->tinta[2], 0.2f * a);
  (void)ic;
  for (i = 0; i < 2; i++) {
    int v = i ? publico : critica;
    float x = r.x + (i ? 344.0f : 80.0f);
    if (v <= 0) continue;
    gfx_icone((GfxRect){ x, r.y + 648.0f, 52.0f, 52.0f }, i ? "aj_popcorn" : "aj_feather", m->tinta[0], m->tinta[1], m->tinta[2], a);
    snprintf(s, sizeof s, "%d", v);
    cbTexto(TXT_CB_52B, s, tinta, x + 72.0f, r.y + 636.0f, a);
    cbTexto(TXT_CB_19M, i18n(i ? "Público" : "Crítica"), tinta, x + 74.0f, r.y + 706.0f, a * 0.86f);
  }
}

static void cbCorFontes(int media, float a) {
  // "Critica" ou "Publico", mais o nome proprio da medida (que nao se traduz).
  static const struct { int f, publico; const char *nome, *medida; } F[5] = {
    { EX_TOMATOES, 0, "Rotten Tomatoes", "Tomatometer" }, { EX_IMDB, 1, "IMDb", "" }, { EX_TMDB, 1, "TMDB", "" },
    { EX_METACRITIC, 0, "Metacritic", "Metascore" }, { EX_AUDIENCE, 1, "Popcornmeter", "Rotten Tomatoes" } };
  GfxRect cx = { 728.0f, 216.0f, 1096.0f, 448.0f };
  int i, n = 0, qual[5];
  float h, y;
  for (i = 0; i < 5; i++) if (extras_nota(F[i].f) > 0) qual[n++] = i;
  if (!n) return;
  h = fminf(112.0f, cx.h / (float)n);
  gfx_cor(cx, 24.0f / cx.h, 1, 1, 1, 0.08f * a);
  for (i = 0; i < n; i++) {
    int f = F[qual[i]].f, v = extras_nota(f), pct = extras_fonte_percentual(f) ? v / 10 : v, niv = cbCorNivel(pct);
    const char *arq = extras_caminho_marca(f), *un;
    GLuint tex = arq && arq[0] && !tex_falhou(arq) ? tex_obter(arq) : 0;
    float cr, cg, cb, cy = cx.y + (float)i * h + h * 0.5f;
    char tx[16];
    y = cy - 56.0f;
    cbCorTom(niv, &cr, &cg, &cb);
    if (i) gfx_cor((GfxRect){ cx.x + 32.0f, cx.y + (float)i * h, 1032.0f, 1.0f }, 0, 1, 1, 1, 0.12f * a);
    if (tex) {
      float asp = tex_aspecto(arq), mh = 44.0f, mw;
      if (asp <= 0.0f) asp = 1.0f;
      mw = mh * asp; if (mw > 68.0f) { mw = 68.0f; mh = mw / asp; }
      gfx_tex_aspect_atual = 0.0f;
      gfx_rect((GfxRect){ cx.x + 32.0f + (68.0f - mw) * 0.5f, cy - mh * 0.5f, mw, mh }, tex, GFX_ARTE, 0, 0, 0, 0.0f, 1, 1, 1, a);
    }
    cbTexto(TXT_CB_22B, F[qual[i]].nome, NV_C_GLASS_FG, cx.x + 128.0f, y + 28.0f, a);
    { char tipo[96];
      const char *med = F[qual[i]].medida;
      snprintf(tipo, sizeof tipo, "%s%s%s", i18n(F[qual[i]].publico ? "Público" : "Crítica"), med[0] ? " \xc2\xb7 " : "", med);
      cbTexto(TXT_CB_19M, tipo, NV_C_GLASS_FG_62, cx.x + 128.0f, y + 62.0f, a); }
    { GfxRect tr = { cx.x + 460.0f, cy - 5.0f, 440.0f, 10.0f };
      gfx_cor(tr, 0.5f, 1, 1, 1, 0.12f * a);
      tr.w *= anim_clamp((float)pct / 100.0f, 0.02f, 1.0f);
      gfx_cor(tr, 0.5f, cr, cg, cb, a);
      gfx_cor((GfxRect){ cx.x + 460.0f + 440.0f * (float)media / 100.0f, cy - 16.0f, 2.0f, 32.0f }, 0, 1, 1, 1, 0.7f * a); }
    if (f == EX_METACRITIC) { snprintf(tx, sizeof tx, "%d", pct); un = "/100"; }
    else if (f == EX_IMDB || f == EX_TMDB) { badge_nota_texto(tx, sizeof tx, pct); un = "/10"; }
    else { snprintf(tx, sizeof tx, "%d", pct); un = "%"; }
    cbCorDir(TXT_CB_40B, tx, cbRgb((float[]){ cr, cg, cb }, 1.0f), cx.x + 1016.0f, cy - 26.0f, a);
    cbTexto(TXT_CB_19M, un, NV_C_GLASS_FG_62, cx.x + 1022.0f, cy - 6.0f, a);
  }
  { char m[32];
    snprintf(m, sizeof m, i18n("média %d"), media);
    cbTexto(TXT_CB_18S, m, NV_C_GLASS_FG_62, cx.x + 460.0f + 440.0f * (float)media / 100.0f - cbTextoLarg(TXT_CB_18S, m) * 0.5f, cx.y + 10.0f, a); }
}

static void cbCorAval(float a) {
  static char dono;
  int n = 0, cr = 0, pu = 0, i, nre = cbCorNRe();
  float med = cbFontesMedia(&n, &cr, &pu);
  int media = (int)(med + 0.5f);
  cbCorTitulo(i18n("Avaliações"), 124.0f, a);
  cbCorReacoes(a);
  if (n > 0) { cbCorCartaoMedia(media, n, cr, pu, a); cbCorFontes(media, a); }
  else cbTexto(TXT_CB_24M, i18n("Ainda não há notas para este título"), NV_C_GLASS_FG_66, CR_X, 232.0f, a);
  if (cbCorReFoco >= nre) cbCorReFoco = nre > 0 ? nre - 1 : 0;
  for (i = 0; i < 3 && i < nre; i++) {
    // Os tres cartoes andam junto quando o foco passa do terceiro.
    int k = cbCorReFoco > 2 ? cbCorReFoco - 2 + i : i, nota = extras_comentario_nota(k);
    GfxRect r = { 728.0f + (float)i * 370.67f, 696.0f, 354.67f, 288.0f };
    float f = foco_vivo(&dono, k, cbZona == CR_CARDS && k == cbCorReFoco);
    const char *quem = extras_comentario_usuario(k);
    char s[160];
    BtAntes ant = bt_ergue(r, 24.0f, f, MOVF_BOTAO, a);
    gfx_cor(r, 24.0f / r.h, 1, 1, 1, anim_mistura(0.08f, 0.18f, f) * a);
    if (nota > 0) { snprintf(s, sizeof s, "%d/10", nota); cbTexto(TXT_CB_40B, s, cbCorTomCor(cbCorNivel(nota * 10)), r.x + 32.0f, r.y + 28.0f, a); }
    cbReTrecho(k, r.x + 32.0f, r.y + 96.0f, TXT_CB_22B, 292.0f, 32.0f, 0.0f, 4, a);
    snprintf(s, sizeof s, "%s", quem && quem[0] ? quem : "Trakt");
    cbCorCorta(TXT_CB_19M, s, NV_C_GLASS_FG_62, r.x + 32.0f, r.y + 240.0f, 292.0f, a);
    movfoco_fio_imagem(r, 24.0f, 9.0f, f * a);   // cartao de texto: so o fio, sem o reflexo
    bt_fim(ant);
  }
}

static int cbCorAvalTecla(SDL_Keycode k, int ok) {
  int n = cbCorNRe();
  if (cbZona == CR_REACOES) return cbReaTecla(k, ok);
  if (k == SDLK_LEFT || k == SDLK_RIGHT) {
    int d = k == SDLK_RIGHT ? 1 : -1;
    if (cbCorReFoco + d < 0 || cbCorReFoco + d >= n) return 0;
    cbCorReFoco += d; return 1;
  }
  if (ok == 2 && n > 0) { cbReFoco = cbCorReFoco; cbRwAbrir(CB_RW_LER); }
  return ok ? 1 : 0;
}

// ---- Sobre + Elenco ------------------------------------------------------------
#define CB_COR_ROSTO    208.0f
#define CB_COR_PASSO    253.0f
#define CB_COR_VISIVEIS 7
static void cbCorSobre(float a) {
  const CatItem *ci = cat_item(idx);
  const char *sin = sinopseDe(idx), *frase = extras_ficha_frase();
  GfxRect ficha = { 1120.0f, 204.0f, 704.0f, 232.0f };
  int n, i;
  float desl;
  if (!ci) return;
  n = ci->nElenco;
  cbCorTitulo(i18n("Sobre"), 128.0f, a);
  if (frase && frase[0]) txt_cabe_bruta(TXT_CB_52B, frase, GFX_TOK_BYTES(NV_C_GLASS_FG), 96.0f, 196.0f, 960.0f, 0.6f, a);
  if (sin && sin[0])
    txt_bloco_corta_bruto(TXT_CB_24R, sin, GFX_TOK_BYTES(NV_C_GLASS_FG_88), 96.0f, frase && frase[0] ? 286.0f : 196.0f,
                          936.0f, 40.0f, a * GFX_TOK_A(NV_C_GLASS_FG_88), 5);
  { const char *g = generoDe(idx), *gen = g ? g : "", *pt;
    const char *rot[4] = { "Gênero", "Direção", "Roteiro", "Música" };
    const char *val[4] = { "", extras_ficha_direcao()[0] ? extras_ficha_direcao() : ci->direcao,
                           extras_ficha_roteiro(), extras_ficha_musica() };
    float alt[4] = { 0, 0, 0, 0 }, h0, h1, y2;
    // "Filme \xc2\xb7 Terror": o tipo nao e genero.
    if (!strncmp(gen, "Programa de TV", 14) || !strncmp(gen, "Filme", 5) || !strncmp(gen, "Movie", 5) ||
        !strncmp(gen, i18n("Filme"), strlen(i18n("Filme"))) || !strncmp(gen, i18n("Programa de TV"), strlen(i18n("Programa de TV"))))
      if ((pt = strstr(gen, "\xc2\xb7")) != NULL) { gen = pt + 2; while (*gen == ' ') gen++; }
    val[0] = gen;
    if (ehSerie()) {
      static char criador[192], periodo[24];
      extras_ficha_creditos(ci->imdb, criador, sizeof criador, periodo, sizeof periodo);
      rot[2] = "Criação"; val[2] = criador;
    }
    // Nomes longos quebram em duas linhas; a placa cresce com eles.
    for (i = 0; i < 4; i++)
      if (val[i] && val[i][0])
        alt[i] = txt_bloco_corta_bruto(TXT_CB_22B, val[i], 255, 255, 255, 0.0f, 0.0f, 304.0f, 30.0f, 0.0f, 2);
    h0 = fmaxf(30.0f, fmaxf(alt[0], alt[1]));
    h1 = fmaxf(30.0f, fmaxf(alt[2], alt[3]));
    y2 = 62.0f + h0 + 18.0f;
    ficha.h = y2 + 46.0f + h1 + 30.0f;
    gfx_cor(ficha, 24.0f / ficha.h, 1, 1, 1, 0.08f * a);
    gfx_cor((GfxRect){ ficha.x + 32.0f, ficha.y + y2, ficha.w - 64.0f, 1.0f }, 0.0f, 1, 1, 1, 0.08f * a);
    for (i = 0; i < 4; i++) {
      float x = ficha.x + 32.0f + (float)(i % 2) * 336.0f, y = ficha.y + (i < 2 ? 36.0f : y2 + 20.0f);
      if (!val[i] || !val[i][0]) continue;
      cbTexto(TXT_CB_19M, i18n(rot[i]), NV_C_GLASS_FG_62, x, y, a);
      txt_bloco_corta_bruto(TXT_CB_22B, val[i], GFX_TOK_BYTES(NV_C_GLASS_FG), x, y + 26.0f, 304.0f, 30.0f, a, 2);
    } }
  if (n < 1) return;
  equipe_pedir(ci);
  if (cbElFoco >= n) cbElFoco = n - 1;
  cbFilaPasso(&cbElPos, &cbElPosV, cbElFoco);
  desl = fmaxf(0.0f, cbElPos - (CB_COR_VISIVEIS - 1)) * CB_COR_PASSO;
  gfx_cor((GfxRect){ 96.0f, 516.0f, 1728.0f, 1.0f }, 0.0f, 1, 1, 1, 0.08f * a);
  cbCorTitulo(i18n("Elenco"), 560.0f, a);
  for (i = 0; i < n; i++) {
    GfxRect r = { 96.0f + (float)i * CB_COR_PASSO - desl, 634.0f, CB_COR_ROSTO, CB_COR_ROSTO };
    float cx = r.x + r.w * 0.5f, f = i == cbElFoco && cbZona != CR_VERFILMO ? 1.0f : 0.0f, av = a;
    char p[64];
    BtAntes ant;
    if (r.x > NV_TELA_W || r.x + r.w < 0.0f) continue;
    if (r.x < 96.0f) av *= anim_clamp(1.0f - (96.0f - r.x) / 120.0f, 0.0f, 1.0f);   // quem sai pela esquerda apaga
    ant = bt_ergue(r, r.w * 0.5f, f, MOVF_FOCO_ROSTO, av);
    cbRetrato(ci->elenco[i].foto, r, r.w * 0.5f, av);
    if (!ci->elenco[i].foto[0]) gfx_icone((GfxRect){ cx - 40.0f, r.y + 64.0f, 80.0f, 80.0f }, "aj_user", GFX_TOK_RGB(NV_C_GLASS_FG), 0.5f * av);
    bt_fim(ant);
    cbLiMeio(TXT_CB_22B, ci->elenco[i].nome, cx, 862.0f, CB_COR_PASSO - 14.0f, f > 0 ? 1.0f : 0.82f, av);
    cbPapel(ci->elenco[i].papel, p, sizeof p);
    cbLiMeio(TXT_CB_19M, p, cx, 896.0f, CB_COR_PASSO - 14.0f, f > 0 ? 0.82f : 0.55f, av);
  }
  { static char dono;
    cbCorBotao(CR_X, 954.0f, NULL, i18n("Ver filmografia"), foco_vivo(&dono, 0, cbZona == CR_VERFILMO), a); }
}

// ---- Colecao (ou Temporadas) + Trailers ----------------------------------------
typedef struct { int temp, eps, vistos, ep1; char thumb[512]; } CrTemp;
static CrTemp crTemp[CAT_TEMP_MAX];
static int crNT;
static void cbCorTemporadas(void) {
  int i, k, n = cat_n_episodios(idx);
  crNT = 0;
  for (i = 0; i < n; i++) {
    const CatEp *e = cat_episodio(idx, i);
    if (!e || e->temporada <= 0) continue;
    for (k = 0; k < crNT && crTemp[k].temp != e->temporada; k++) {}
    if (k == crNT) {
      if (crNT >= CAT_TEMP_MAX) continue;
      memset(&crTemp[k], 0, sizeof crTemp[k]);
      crTemp[k].temp = e->temporada; crTemp[k].ep1 = e->episodio;
      snprintf(crTemp[k].thumb, sizeof crTemp[k].thumb, "%s", e->thumb);
      crNT++;
    }
    crTemp[k].eps++;
    if (cbEpVisto(e)) crTemp[k].vistos++;
  }
}
static int cbCorTemColecao(void) {
  if (ehSerie()) { cbCorTemporadas(); return crNT > 1; }
  return extras_n_colecao() > 1 && !extras_colecao_do_autor();
}

static void cbCorColecao(float a) {
  static char dono, donoT;
  int temCol = cbCorTemColecao(), ntr = extras_n_trailers(), i;
  float yTr = temCol ? 588.0f : 128.0f;
  if (temCol && !ehSerie()) {
    int n = extras_n_colecao(), atual = parteAtualColecao();
    float desl, xFim;
    char t[160];
    if (!cbCorColIni) { cbCorColIni = 1; if (atual >= 0 && !cbColFoco) cbColFoco = atual; cbColPos = (float)cbColFoco; }
    if (cbColFoco > n) cbColFoco = n;
    cbCorMola(&cbColPos, &cbColPosV, (float)cbColFoco);
    desl = fmaxf(0.0f, cbColPos - 5.0f) * 232.0f;
    snprintf(t, sizeof t, "%s", extras_colecao_nome()[0] ? extras_colecao_nome() : i18n("Coleção"));
    cbCorTitulo(t, 128.0f, a);
    for (i = 0; i < n; i++) {
      GfxRect r = { CR_X + (float)i * 232.0f - desl, 188.0f, 200.0f, 300.0f };
      float f = foco_vivo(&dono, i, cbZona == CR_POSTERS && i == cbColFoco), av = a;
      char l[96], an[32];
      if (r.x > NV_TELA_W || r.x + r.w < 0.0f) continue;
      if (r.x < CR_X) av *= anim_clamp(1.0f - (CR_X - r.x) / 120.0f, 0.0f, 1.0f);
      cbCorFoto(extras_colecao_poster(i), r, 16.0f, f, av);
      if (i == atual) snprintf(l, sizeof l, "%s", i18n("Você está aqui"));
      else {
        snprintf(an, sizeof an, "%s", extras_colecao_ano(i) ? extras_colecao_ano(i) : "");
        if (extras_colecao_min(i) > 0) { char d[32]; cbDuracao(extras_colecao_min(i), d, sizeof d); snprintf(l, sizeof l, "%s%s%s", an, an[0] ? " \xc2\xb7 " : "", d); }
        else snprintf(l, sizeof l, "%s", an);
      }
      cbLiMeio(TXT_CB_19M, l, r.x + r.w * 0.5f, 512.0f, 220.0f, i == atual ? 1.0f : 0.7f, av);
      if (i == atual) { float cr, cg, cb; cbCorTom(0, &cr, &cg, &cb); gfx_cor((GfxRect){ r.x + 76.0f, 544.0f, 48.0f, 4.0f }, 0.5f, cr, cg, cb, av); }
    }
    xFim = CR_X + (float)n * 232.0f - desl - 16.0f;
    if (xFim < CR_DIR - 160.0f)
      cbCorBotao(xFim, 316.0f, NULL, i18n("Ver coleção"), foco_vivo(&dono, n, cbZona == CR_POSTERS && cbColFoco == n), a);
  } else if (temCol) {
    float desl;
    cbCorTemporadas();
    if (cbCorTpFoco >= crNT) cbCorTpFoco = crNT - 1;
    cbCorMola(&cbCorTpPos, &cbCorTpPosV, (float)cbCorTpFoco);
    desl = fmaxf(0.0f, cbCorTpPos - 3.0f) * 426.0f;
    cbCorTitulo(i18n("Temporadas"), 128.0f, a);
    for (i = 0; i < crNT; i++) {
      GfxRect r = { CR_X + (float)i * 426.0f - desl, 196.0f, 394.0f, 222.0f };
      float f = foco_vivo(&dono, i, cbZona == CR_POSTERS && i == cbCorTpFoco), av = a;
      char l[96];
      if (r.x > NV_TELA_W || r.x + r.w < 0.0f) continue;
      if (r.x < CR_X) av *= anim_clamp(1.0f - (CR_X - r.x) / 160.0f, 0.0f, 1.0f);
      cbCorFoto(crTemp[i].thumb[0] ? crTemp[i].thumb : arteDe(idx), r, 16.0f, f, av);
      snprintf(l, sizeof l, i18n("Temporada %d"), crTemp[i].temp);
      cbTexto(TXT_CB_22B, l, NV_C_GLASS_FG, r.x, r.y + r.h + 22.0f, av);
      snprintf(l, sizeof l, i18n("%d episódios · %d vistos"), crTemp[i].eps, crTemp[i].vistos);
      cbTexto(TXT_CB_19M, l, NV_C_GLASS_FG_62, r.x, r.y + r.h + 56.0f, av);
    }
  }
  if (ntr > 0) {
    float desl;
    if (cbTrFoco >= ntr) cbTrFoco = ntr - 1;
    cbCorMola(&cbCorTrPos, &cbCorTrPosV, (float)cbTrFoco);
    desl = fmaxf(0.0f, cbCorTrPos - 3.0f) * 426.0f;
    cbCorTitulo(i18n("Trailers"), yTr, a);
    for (i = 0; i < ntr; i++) {
      GfxRect r = { CR_X + (float)i * 426.0f - desl, yTr + 60.0f, 394.0f, 222.0f };
      float f = foco_vivo(&donoT, i, cbZona == CR_TRAILERS && i == cbTrFoco), av = a;
      const char *nm = extras_trailer_nome(i);
      int ano = extras_trailer_ano(i);
      char l[160];
      if (r.x > NV_TELA_W || r.x + r.w < 0.0f) continue;
      if (r.x < CR_X) av *= anim_clamp(1.0f - (CR_X - r.x) / 160.0f, 0.0f, 1.0f);
      cbCorFoto(extras_trailer_miniatura(i), r, 16.0f, f, av);
      if (ano > 0) snprintf(l, sizeof l, "%s \xc2\xb7 %d", nm && nm[0] ? nm : "Trailer", ano);
      else snprintf(l, sizeof l, "%s", nm && nm[0] ? nm : "Trailer");
      cbCorCorta(f > 0.5f ? TXT_CB_22B : TXT_CB_22M, l, f > 0.5f ? NV_C_GLASS_FG : NV_C_GLASS_FG_62, r.x, r.y + r.h + 22.0f, 394.0f, av);
    }
    { static char donoS;
      cbCorBotao(CR_X, yTr + 382.0f, NULL, i18n("Assistir com som"), foco_vivo(&donoS, 0, cbZona == CR_TRSOM), a); }
  }
}

static int cbCorColTecla(SDL_Keycode k, int ok) {
  int d = k == SDLK_RIGHT ? 1 : -1;
  if (cbZona == CR_TRSOM) {
    if (k == SDLK_LEFT || k == SDLK_RIGHT) return 0;
    if (ok == 2) { cbAcZ = 0; return cbTrTecla(SDLK_RETURN, 2); }
    return ok ? 1 : 0;
  }
  if (cbZona == CR_TRAILERS) {
    if (k == SDLK_LEFT || k == SDLK_RIGHT) {
      if (cbTrFoco + d < 0 || cbTrFoco + d >= extras_n_trailers()) return 0;
      cbTrFechar(); cbTrFoco += d; return 1;
    }
    if (ok == 2) { cbAcZ = 0; return cbTrTecla(SDLK_RETURN, 2); }
    return ok ? 1 : 0;
  }
  if (ehSerie()) {
    if (k == SDLK_LEFT || k == SDLK_RIGHT) {
      if (cbCorTpFoco + d < 0 || cbCorTpFoco + d >= crNT) return 0;
      cbCorTpFoco += d; return 1;
    }
    if (ok == 2 && cbCorTpFoco < crNT) {
      int p;
      detail_selecionar_episodio(crTemp[cbCorTpFoco].temp, crTemp[cbCorTpFoco].ep1);
      for (p = 1; p <= cbN; p++) if (cbLista[p] == CB_EPI) { cbIrPara(p); cbEpSincronizar(); break; }
    }
    return ok ? 1 : 0;
  }
  { int n = extras_n_colecao();
    if (k == SDLK_LEFT || k == SDLK_RIGHT) {
      if (cbColFoco + d < 0 || cbColFoco + d > n) return 0;
      cbColFoco += d; return 1;
    }
    if (ok == 2) {
      if (cbColFoco >= n) abrirListaColecao();
      else if (cbColFoco == parteAtualColecao()) { pedReproduzir = 1; pedReproduzirExterno = 0; }
      else { colListaFoco = cbColFoco; abrirParteColecao(); }
    }
    return ok ? 1 : 0; }
}

// ---- Musica + Resenhas ----------------------------------------------------------
static void cbCorOnda(float x, float y, float frac, int tocando, float a) {
  static const unsigned char H[40] = { 10,18,30,22,40,52,34,20,28,46,38,24,14,26,42,50,32,18,12,22,36,48,40,26,16,30,44,54,36,22,14,26,34,46,28,18,24,16,12,8 };
  float cr, cg, cb, t = nv_tempo_viva;
  int i;
  cbCorTom(0, &cr, &cg, &cb);
  for (i = 0; i < 40; i++) {
    int passou = (float)i < frac * 40.0f;
    float h = (float)H[i];
    if (tocando && passou) h *= 0.82f + 0.18f * sinf(t * 7.0f + (float)i * 0.7f);
    gfx_cor((GfxRect){ x + (float)i * 10.0f, y + (56.0f - h) * 0.5f, 5.0f, h }, 2.5f / h,
            passou ? cr : 1.0f, passou ? cg : 1.0f, passou ? cb : 1.0f, (passou ? 1.0f : 0.28f) * a);
  }
}

static void cbCorMusica(float a) {
  static MusAlbum al;
  static char dono, donoR, donoA;
  int tem = cbMuAlbum(&al), nre = cbCorNRe(), i;
  float yRe = tem ? 564.0f : 128.0f;
  if (tem) {
    int atual, toca, ini;
    float x = 440.0f, frac = 0.0f;
    char l[220], p[48];
    if (!cbMuTentou && cbRelogio * 1000.0f >= (float)NV_MOTION_DWELL_MS && !musicaui_visivel()) { cbMuTentou = 1; cbMuTocar(cbMuFaixa); }
    atual = musicaui_previa_atual();
    if (atual >= 0) cbMuFaixa = atual;
    if (cbMuFaixa >= al.n) cbMuFaixa = 0;
    toca = atual >= 0 && !musicaui_previa_pausada();
    if (atual >= 0) frac = anim_clamp((float)(musicaui_previa_pos() / 30.0), 0.0f, 1.0f);
    cbCorTitulo(i18n("Música"), 128.0f, a);
    { GfxRect capa = { CR_X, 188.0f, 304.0f, 304.0f };
      gfx_sombra_caixa(capa, 24.0f, 0, 16, 36, movfoco_cor(0, 0, 0, 0.45f * a));
      cbRetrato(al.capa, capa, 24.0f, a); }
    snprintf(p, sizeof p, i18n("Faixa %d de %d"), cbMuFaixa + 1, al.n);
    snprintf(l, sizeof l, "%s \xc2\xb7 %s", p, al.faixa[cbMuFaixa].artista[0] ? al.faixa[cbMuFaixa].artista : al.artista);
    cbCorCorta(TXT_CB_22M, l, NV_C_GLASS_FG_88, x, 204.0f, 820.0f, a);
    cbCorCorta(TXT_CB_40B, al.faixa[cbMuFaixa].titulo, NV_C_GLASS_FG, x, 244.0f, 820.0f, a);
    cbCorCorta(TXT_CB_24R, al.titulo, NV_C_GLASS_FG_66, x, 308.0f, 820.0f, a);
    cbCorOnda(x, 364.0f, frac, toca, a);
    cbTexto(TXT_CB_19M, i18n("Prévia  ·  0:30"), NV_C_GLASS_FG_62, 860.0f, 382.0f, a);
    { const char *ico[4] = { "aj_skip-back", toca ? "aj_pause" : "aj_play", "aj_skip-forward", "aj_list-music" };
      const char *rot[4] = { i18n("Anterior"), toca ? i18n("Pausar") : i18n("Reproduzir"), i18n("Próxima"), i18n("Ver faixas") };
      float bx = x;
      for (i = 0; i < 4; i++) bx += cbCorBotao(bx, 448.0f, ico[i], rot[i], foco_vivo(&dono, i, cbZona == CR_PLAYER && cbMuFoco == i), a) + 12.0f;
      { const char *m = extras_caminho_marca_nome("apple-music-ouca");
        GLuint tm = m[0] ? tex_obter(m) : 0;
        float asp = tm ? tex_aspecto(m) : 4.64f, bw = 28.0f * (asp > 0 ? asp : 4.64f), fo = foco_vivo(&dono, 4, cbZona == CR_PLAYER && cbMuFoco == 4);
        GfxRect b = { bx, 448.0f, bw + 32.0f, BT_FINO };
        BtAntes ant = bt_fundo(b, b.h * 0.5f, 0, 0.0f, BT_PAGINA, a);
        if (fo > 0.0f) gfx_anel(b, 0.5f, NV_FOCUS_RING_W, GFX_TOK_RGB(NV_C_GLASS_FG), a * fo);
        if (tm) { gfx_tex_aspect_atual = 0.0f; gfx_rect((GfxRect){ bx + 16.0f, 456.0f, bw, 28.0f }, tm, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, a); }
        bt_fim(ant); } }
    // As quatro faixas em volta da que toca.
    if (cbZona == CR_FAIXAS) { if (cbCorFx >= al.n) cbCorFx = al.n - 1; ini = cbCorFx > 3 ? cbCorFx - 3 : 0; }
    else ini = cbMuFaixa > al.n - 4 ? al.n - 4 : cbMuFaixa;
    if (ini < 0) ini = 0;
    for (i = 0; i < 4 && ini + i < al.n; i++) {
      GfxRect r = { 1304.0f, 188.0f + (float)i * 64.0f, 520.0f, 64.0f };
      static char donoFx;
      int k = ini + i;
      float fo = foco_vivo(&donoFx, k, cbZona == CR_FAIXAS && k == cbCorFx);
      unsigned tinta = fo > 0.5f ? NV_C_GLASS_BG : NV_C_GLASS_FG;
      if (k == cbMuFaixa) gfx_cor(r, 20.0f / r.h, 1, 1, 1, 0.12f * a * (1.0f - fo));
      if (fo > 0.004f) gfx_cor(r, 20.0f / r.h, 0.953f, 0.949f, 0.937f, a * fo);   // foco de lista: branco
      if (k == cbMuFaixa && toca) {
        float cr, cg, cb; int b;
        cbCorTom(0, &cr, &cg, &cb);
        for (b = 0; b < 4; b++) {
          float h = 8.0f + 16.0f * fabsf(sinf(nv_tempo_viva * 5.0f + (float)b * 1.3f));
          gfx_cor((GfxRect){ r.x + 16.0f + (float)b * 9.0f, r.y + 32.0f - h * 0.5f, 5.0f, h }, 2.5f / h,
                  fo > 0.5f ? 0.08f : cr, fo > 0.5f ? 0.08f : cg, fo > 0.5f ? 0.09f : cb, a);
        }
      } else { snprintf(p, sizeof p, "%d", k + 1); cbTexto(TXT_CB_22M, p, fo > 0.5f ? tinta : NV_C_GLASS_FG_62, r.x + 20.0f, r.y + 20.0f, a); }
      cbCorCorta(k == cbMuFaixa ? TXT_CB_22B : TXT_CB_22M, al.faixa[k].titulo, tinta, r.x + 76.0f, r.y + 20.0f, 420.0f, a);
    }
    if (al.n > 4) { snprintf(p, sizeof p, i18n("Mais %d faixas"), al.n - 4); cbTexto(TXT_CB_19M, p, NV_C_GLASS_FG_62, 1324.0f, 460.0f, a); }
  }
  if (nre < 1) return;
  if (cbCorReFoco >= nre) cbCorReFoco = nre - 1;
  cbCorMola(&cbCorRePos, &cbCorRePosV, (float)cbCorReFoco);
  cbCorTitulo(i18n("Resenhas"), yRe, a);
  { float desl = fmaxf(0.0f, cbCorRePos - 2.0f) * 584.0f;
    for (i = 0; i < nre; i++) {
      GfxRect r = { CR_X + (float)i * 584.0f - desl, yRe + 60.0f, 560.0f, 228.0f };
      float f = i == cbCorReFoco ? foco_vivo(&donoR, i, cbZona == CR_CARDS) : 0.0f, av = a;
      int nota = extras_comentario_nota(i);
      const char *quem = extras_comentario_usuario(i);
      char s[200], q[96];
      BtAntes ant;
      if (r.x > NV_TELA_W || r.x + r.w < 0.0f) continue;
      if (r.x < CR_X) av *= anim_clamp(1.0f - (CR_X - r.x) / 200.0f, 0.0f, 1.0f);
      ant = bt_ergue(r, 24.0f, f, MOVF_BOTAO, av);
      gfx_cor(r, 24.0f / r.h, 1, 1, 1, (i == cbCorReFoco ? anim_mistura(0.14f, 0.20f, f) : 0.08f) * av);
      if (nota > 0) snprintf(s, sizeof s, "%s \xc2\xb7 %d/10", quem && quem[0] ? quem : "Trakt", nota);
      else snprintf(s, sizeof s, "%s", quem && quem[0] ? quem : "Trakt");
      cbCorCorta(TXT_CB_19M, s, NV_C_GLASS_FG_66, r.x + 32.0f, r.y + 28.0f, 496.0f, av);
      cbReTrecho(i, r.x + 32.0f, r.y + 66.0f, TXT_CB_24B, 496.0f, 34.0f, 0.0f, 3, av);
      cbReQuando(i, q, sizeof q);
      cbCorCorta(TXT_CB_19M, q, NV_C_GLASS_FG_62, r.x + 32.0f, r.y + 184.0f, 496.0f, av);
      movfoco_fio_imagem(r, 24.0f, 9.0f, f * av);
      bt_fim(ant);
    } }
  { float bx = CR_X, y = yRe + 316.0f;
    char util[64], todas[64];
    cbReUtil(cbCorReFoco, util, sizeof util);
    snprintf(todas, sizeof todas, i18n("Ver todas · %d"), extras_n_comentarios());
    { const char *ico[4] = { "aj_book-open", "aj_thumbs-up", "aj_pencil", "aj_list" };
      const char *rot[4] = { i18n("Ler resenha"), util, i18n("Escrever resenha"), todas };
      static const int ID[4] = { CB_RE_LER, CB_RE_UTIL, CB_RE_ESCREVER, CB_RE_TODAS };
      for (i = 0; i < 4; i++) bx += cbCorBotao(bx, y, ico[i], rot[i], foco_vivo(&donoA, i, cbZona == CR_ACOES && cbCorReAcao == ID[i]), a) + 12.0f; } }
}

static int cbCorMusicaTecla(SDL_Keycode k, int ok) {
  int d = k == SDLK_RIGHT ? 1 : -1, n = cbCorNRe();
  if (cbZona == CR_PLAYER) {
    // Depois do ultimo botao vem a lista de faixas.
    if (k == SDLK_RIGHT && cbMuFoco >= 4) {
      static MusAlbum al;
      if (cbMuAlbum(&al)) { cbZona = CR_FAIXAS; cbCorFx = cbMuFaixa; return 1; }
    }
    return cbMuTecla(k, ok);
  }
  if (cbZona == CR_FAIXAS) {
    if (k == SDLK_LEFT) { cbZona = CR_PLAYER; return 1; }
    if (k == SDLK_RIGHT) return 0;
    if (ok == 2) { cbMuTentou = 1; cbMuTocar(cbCorFx); }
    return ok ? 1 : 0;
  }
  if (cbZona == CR_CARDS) {
    if (k == SDLK_LEFT || k == SDLK_RIGHT) {
      if (cbCorReFoco + d < 0 || cbCorReFoco + d >= n) return 0;
      cbCorReFoco += d; return 1;
    }
    if (ok == 2 && n > 0) { cbReFoco = cbCorReFoco; cbRwAbrir(CB_RW_LER); }
    return ok ? 1 : 0;
  }
  if (k == SDLK_LEFT || k == SDLK_RIGHT) {
    static const int ID[4] = { CB_RE_LER, CB_RE_UTIL, CB_RE_ESCREVER, CB_RE_TODAS };
    int i;
    for (i = 0; i < 4 && ID[i] != cbCorReAcao; i++) {}
    if (i >= 4) i = 0;
    if (i + d < 0 || i + d > 3) return 0;
    cbCorReAcao = ID[i + d]; return 1;
  }
  if (ok == 2 && n > 0) {
    cbReFoco = cbCorReFoco;
    switch (cbCorReAcao) {
      case CB_RE_UTIL:     cbRwCurtir(cbReFoco); break;
      case CB_RE_ESCREVER: cbRwAbrir(CB_RW_ESCREVER); break;
      case CB_RE_TODAS:    cbFoAbrir(CB_RESEN); break;
      default:             cbRwAbrir(CB_RW_LER); break;
    }
  }
  return ok ? 1 : 0;
}

// ---- Ficha + Mais como este -----------------------------------------------------
static int cbCorNEst(void) { cbDeMontar(); return cbDeNp > 0 ? 1 : 0; }
static void cbCorFichaTela(float a) {
  static char dono, donoR;
  static CbDeLinha l[CB_DE_MAX];
  const CatItem *ci = cat_item(idx);
  int n, i, k = 0, serie = ehSerie(), ne = cbCorNEst(), nr = cbRelN();
  double orc = extras_ficha_orcamento(), bil = extras_ficha_bilheteria();
  if (!ci) return;
  cbCorTitulo(i18n(serie ? "Ficha da série" : "Ficha do filme"), 128.0f, a);
  gfx_cor((GfxRect){ CR_X, 196.0f, 600.0f, 1.0f }, 0, 1, 1, 1, 0.14f * a);
  { char v[64] = "", c[160] = "";
    float cr, cg, cb;
    cbCorTom(0, &cr, &cg, &cb);
    if (serie) {
      int eps = 0, vis = 0;
      cbCorTemporadas();
      for (i = 0; i < crNT; i++) { eps += crTemp[i].eps; vis += crTemp[i].vistos; }
      cbTexto(TXT_CB_19M, i18n("Episódios"), NV_C_GLASS_FG_62, CR_X, 214.0f, a);
      snprintf(v, sizeof v, i18n("%d episódios"), eps);
      if (eps) {
        GfxRect tr = { CR_X, 340.0f, 600.0f, 6.0f };
        gfx_cor(tr, 0.5f, 1, 1, 1, 0.16f * a);
        tr.w *= (float)vis / (float)eps;
        if (tr.w > 1.0f) gfx_cor(tr, 0.5f, cr, cg, cb, a);
        snprintf(c, sizeof c, i18n("Você viu %d de %d"), vis, eps);
      }
    } else if (bil > 0.0) {
      cbTexto(TXT_CB_19M, i18n("Bilheteria"), NV_C_GLASS_FG_62, CR_X, 214.0f, a);
      cbDinheiro(bil, v, sizeof v);
      if (orc > 0.0) {
        float m = (float)(bil > orc ? bil : orc);
        char o[48];
        gfx_cor((GfxRect){ CR_X, 340.0f, 600.0f, 6.0f }, 0.5f, 1, 1, 1, 0.10f * a);
        gfx_cor((GfxRect){ CR_X, 340.0f, 600.0f * (float)bil / m, 6.0f }, 0.5f, cr, cg, cb, a);
        gfx_cor((GfxRect){ CR_X, 356.0f, 600.0f * (float)orc / m, 6.0f }, 0.5f, 1, 1, 1, 0.45f * a);
        cbDinheiro(orc, o, sizeof o);
        { char x[16]; badge_nota_texto(x, sizeof x, (int)(bil / orc * 10.0 + 0.5));
          snprintf(c, sizeof c, i18n("Orçamento de %s \xc2\xb7 rendeu %s vezes isso"), o, x); }
      }
    } else {
      cbTexto(TXT_CB_19M, i18n("Gênero"), NV_C_GLASS_FG_62, CR_X, 214.0f, a);
      snprintf(v, sizeof v, "%s", generoDe(idx) ? generoDe(idx) : "");
    }
    cbCorCorta(TXT_CB_64B, v, NV_C_GLASS_FG, CR_X, 244.0f, 620.0f, a);
    if (c[0]) cbCorCorta(TXT_CB_19M, c, NV_C_GLASS_FG_66, CR_X, 376.0f, 620.0f, a); }
  n = cbDeLinhas(l);
  for (i = 0; i < n && k < 6; i++) {
    float x = k < 3 ? 776.0f : 1324.0f, y = 196.0f + (float)(k % 3) * 92.0f;
    char rot[96];
    if (!strcmp(l[i].rot, "Orçamento") || !strcmp(l[i].rot, "Bilheteria") || !strcmp(l[i].rot, "Episódios")) continue;
    gfx_cor((GfxRect){ x, y, 500.0f, 1.0f }, 0, 1, 1, 1, 0.14f * a);
    snprintf(rot, sizeof rot, "%s", i18n(l[i].rot));
    if (cbDeOrigem && l[i].fonte[0]) snprintf(rot + strlen(rot), sizeof rot - strlen(rot), " \xc2\xb7 %s", l[i].fonte);
    cbCorCorta(TXT_CB_19M, rot, NV_C_GLASS_FG_62, x, y + 18.0f, 500.0f, a);
    cbCorCorta(TXT_CB_26B, l[i].val, NV_C_GLASS_FG, x, y + 46.0f, 500.0f, a);
    k++;
  }
  { float bx = CR_X;
    if (cbCorFicha > ne) cbCorFicha = ne;
    for (i = 0; i < ne; i++) {
      char rot[128], nome[96];
      size_t len;
      snprintf(nome, sizeof nome, "%s", extras_estudio_nome(cbDePl[i]));
      len = strlen(nome);
      // Cabe na coluna da bilheteria, junto do "Origem dos dados".
      for (;;) {
        snprintf(rot, sizeof rot, i18n("Títulos da %s"), nome);
        if (len < 4 || cbCorBotaoW(NULL, rot) <= 420.0f) break;
        do len--; while (len && ((unsigned char)nome[len] & 0xC0) == 0x80);
        snprintf(nome + len, sizeof nome - len, "\xe2\x80\xa6");
      }
      bx += cbCorBotao(bx, 428.0f, NULL, rot, foco_vivo(&dono, i, cbZona == CR_FICHA && cbCorFicha == i), a) + 12.0f;
    }
    cbCorBotao(bx, 428.0f, NULL, i18n("Origem dos dados"), foco_vivo(&dono, ne, cbZona == CR_FICHA && cbCorFicha == ne), a); }
  if (nr > 0) {
    float desl;
    if (cbRelFoco >= nr) cbRelFoco = nr - 1;
    cbCorMola(&cbRelPos, &cbRelPosV, (float)cbRelFoco);
    desl = fmaxf(0.0f, cbRelPos - 5.0f) * 292.0f;
    cbCorTitulo(i18n("Mais como este"), 542.0f, a);
    for (i = 0; i < nr; i++) {
      GfxRect r = { CR_X + (float)i * 292.0f - desl, 608.0f, 248.0f, 372.0f };
      float f = foco_vivo(&donoR, i, cbZona == CR_REL && i == cbRelFoco), av = a;
      if (r.x > NV_TELA_W || r.x + r.w < 0.0f) continue;
      if (r.x < CR_X) av *= anim_clamp(1.0f - (CR_X - r.x) / 120.0f, 0.0f, 1.0f);
      cbCorFoto(cbPosterG(extras_relacionado_poster(i)), r, 16.0f, f, av);
      cbLiMeio(TXT_CB_19M, extras_relacionado_titulo(i), r.x + r.w * 0.5f, 1004.0f, 268.0f, f > 0.5f ? 1.0f : 0.66f, av);
    }
  }
}

static int cbCorFichaTecla(SDL_Keycode k, int ok) {
  int d = k == SDLK_RIGHT ? 1 : -1;
  if (cbZona == CR_REL) {
    if (k == SDLK_LEFT || k == SDLK_RIGHT) {
      if (cbRelFoco + d < 0 || cbRelFoco + d >= cbRelN()) return 0;
      cbRelFoco += d; return 1;
    }
    if (ok == 2) cbAbrirRelacionado(cbRelFoco);
    return ok ? 1 : 0;
  }
  { int ne = cbCorNEst();
    if (k == SDLK_LEFT || k == SDLK_RIGHT) {
      if (cbCorFicha + d < 0 || cbCorFicha + d > ne) return 0;
      cbCorFicha += d; return 1;
    }
    if (ok == 2) { if (cbCorFicha < ne) abrirEstudio(cbDePl[cbCorFicha]); else { cbDeOrigem = !cbDeOrigem; cbDeOT = 0.0f; } }
    return ok ? 1 : 0; }
}

// ---- Citacoes --------------------------------------------------------------------
// Sobre a arte nitida (o fundo da secao): o titulo no tom do destaque, a fala
// grande, quem disse e as acoes. As teclas sao as da Vitrine (cbCiTecla).
static void cbCorCitacoes(float a) {
  static char dono;
  const CatItem *ci = cat_item(idx);
  int n = seriefrases_n(), ator, longa;
  const char *quem;
  char buf[1200], l[200];
  float h, al, x = CR_X, lh, cr, cg, cb;
  TxtEstilo est;
  if (n < 1 || !ci) return;
  if (cbCiFoco >= n) cbCiFoco = n - 1;
  cbTrocaT(&cbCiT);
  cbTrocaPasso(&cbCiTxt, cbDt);
  al = a * cbTrocaLinha(&cbCiTxt, 0);
  quem = seriefrases_quem(cbCiFoco);
  ator = cbCiAtor(quem);
  snprintf(buf, sizeof buf, "\xe2\x80\x9c%s\xe2\x80\x9d", seriefrases_texto(cbCiFoco));
  longa = strlen(buf) > 90;
  est = longa ? TXT_CB_40M : TXT_CB_64B;
  lh = longa ? 52.0f : 80.0f;
  h = txt_bloco_corta_bruto(est, buf, 255, 255, 255, CR_X, 0.0f, 1000.0f, lh, 0.0f, 5);
  cbCorTom(0, &cr, &cg, &cb);
  cbTexto(TXT_CB_24B, i18n("Citações"), cbRgb((float[]){ cr, cg, cb }, 1.0f), CR_X, 830.0f - h - 48.0f, a);
  txt_bloco_corta_bruto(est, buf, GFX_TOK_BYTES(NV_C_GLASS_FG), CR_X, 830.0f - h, 1000.0f, lh, al, 5);
  if (quem && quem[0]) {
    if (ator >= 0) snprintf(l, sizeof l, "%s  \xc2\xb7  %s", quem, ci->elenco[ator].nome);
    else snprintf(l, sizeof l, "%s", quem);
    cbCorCorta(TXT_CB_22M, l, NV_C_GLASS_FG_66, CR_X, 856.0f, 1000.0f, al);
  }
  x += cbCorBotao(x, 936.0f, "aj_play", i18n("Ver a cena"), foco_vivo(&dono, 0, cbCiAcao == 0), a) + 12.0f;
  x += cbCorBotao(x, 936.0f, "aj_bookmark", i18n("Salvar fala"), foco_vivo(&dono, 1, cbCiAcao == 1), a) + 12.0f;
  if (cbCiFoco + 1 < n) cbCorBotao(x, 936.0f, "aj_chevron-right", i18n("Próxima"), foco_vivo(&dono, 2, cbCiAcao == 2), a);
}

// ---- Episodios (serie) -----------------------------------------------------------
static void cbCorEpisodios(float a) {
  static char dono;
  int n, i;
  float desl;
  cbEpSincronizar();
  cbEpTempo += cbDt; cbEpTrocaT += cbDt;
  if ((cbEpTempT += cbDt) >= CB_EP_TEMP_PARA_S) cbEpTempAplicar();
  cbCorTitulo(i18n("Episódios"), 128.0f, a);
  cbEpTempY = 198.0f;
  cbEpTemporadas(a);
  cbTodos(194.0f, cbEpNaTemp == 2, a);
  cbEpTempY = CB_EP_TEMP_Y;
  n = epVisiveis();
  if (n < 1) {
    cbTexto(TXT_CB_24M, i18n(desc_episodios_carregando(idx) ? "Carregando episódios…" : "Esta temporada ainda não tem episódios"), NV_C_GLASS_FG_88, CR_X, 320.0f, a);
    return;
  }
  cbCorMola(&cbCorEpPos, &cbCorEpPosV, (float)cbEpCol);
  desl = fmaxf(0.0f, cbCorEpPos - 1.0f) * 592.0f;
  for (i = 0; i < n; i++) {
    const CatEp *e = cbEp(i);
    GfxRect r = { CR_X + (float)i * 592.0f - desl, 288.0f, 560.0f, 315.0f };
    float f, av = a, y;
    int oculto, pct;
    char l[200], d[32];
    if (!e || r.x > NV_TELA_W || r.x + r.w < 0.0f) continue;
    if (r.x < CR_X) av *= anim_clamp(1.0f - (CR_X - r.x) / 240.0f, 0.0f, 1.0f);
    f = foco_vivo(&dono, i, !cbEpNaTemp && cbZona != CR_EPTOCAR && i == cbEpCol);
    oculto = epOculto(e); pct = cbEpPct(e);
    { BtAntes ant = bt_ergue(r, 24.0f, f, MOVF_BOTAO, av);
      cbRetrato(e->thumb[0] ? e->thumb : arteDe(idx), r, 24.0f, av);
      if (oculto) gfx_cor(r, 24.0f / r.h, 0.04f, 0.04f, 0.05f, 0.9f * av);
      if (pct > 0) {
        float cr, cg, cb;
        GfxRect tr = { r.x + 24.0f, r.y + r.h - 24.0f, r.w - 48.0f, 6.0f };
        cbCorTom(0, &cr, &cg, &cb);
        gfx_cor(tr, 0.5f, 0, 0, 0, 0.55f * av);
        tr.w *= (float)pct / 100.0f;
        gfx_cor(tr, 0.5f, cr, cg, cb, av);
      }
      bt_fio(r, 24.0f, f, av);
      bt_fim(ant); }
    y = r.y + r.h + 28.0f;
    snprintf(l, sizeof l, "%d. %s", e->episodio, oculto ? i18n("Sem spoilers") : e->nome);
    cbCorCorta(TXT_CB_28B, l, NV_C_GLASS_FG, r.x, y, r.w, av);
    { int min = minutosDe(e->duracao);
      size_t o = 0;
      l[0] = 0;
      if (min > 0) { cbDuracao(min, d, sizeof d); o = (size_t)snprintf(l, sizeof l, "%s", d); }
      if (e->data[0]) o += (size_t)snprintf(l + o, sizeof l - o, "%s%s", o ? " \xc2\xb7 " : "", e->data);
      if (pct <= 0 && cbEpVisto(e)) snprintf(l + o, sizeof l - o, "%s%s", o ? " \xc2\xb7 " : "", i18n("Visto")); }
    cbCorCorta(TXT_CB_19M, l, NV_C_GLASS_FG_62, r.x, y + 44.0f, r.w, av);
    if (!oculto && e->sinopse[0])
      txt_bloco_corta_bruto(TXT_CB_22R, e->sinopse, GFX_TOK_BYTES(NV_C_GLASS_FG_88), r.x, y + 82.0f, r.w, 34.0f,
                            av * (i == cbEpCol ? 0.95f : 0.55f), 4);
  }
  { static char donoP;
    const CatEp *e = cbEp(cbEpCol);
    char rot[96], cod[32] = "";
    // O botao diz de qual episodio e: com o foco nele o cartao nao esta aceso.
    if (e) snprintf(cod, sizeof cod, i18n("T%d:E%d"), e->temporada, e->episodio);
    snprintf(rot, sizeof rot, "%s%s%s", e && cbEpPct(e) > 0 ? i18n("Continuar") : i18n("Assistir"), cod[0] ? " \xc2\xb7 " : "", cod);
    cbCorBotao(CR_X, 958.0f, "aj_play", rot, foco_vivo(&donoP, 0, cbZona == CR_EPTOCAR), a); }
}

// ---- telas e zonas --------------------------------------------------------------
static int cbCorComposta(int s) {
  if (!cbCorrida()) return 0;
  switch (s) {
    case CB_EPI: return cbFoE <= 0.0f;       // com a lista aberta vale a da Vitrine
    case CB_PROG: return cbCorProgMontar() >= 2;
    case CB_AVAL: case CB_SOBRE: case CB_COL: case CB_MUSICA: case CB_DET: return 1;
    default: return 0;
  }
}
// As partes da tela, de cima para baixo.
static int cbCorZonas(int s, int *z) {
  int n = 0;
  switch (s) {
    case CB_PROG: z[n++] = CR_CENAS; z[n++] = CR_BOTOES; break;
    case CB_AVAL: z[n++] = CR_REACOES; if (cbCorNRe() > 0) z[n++] = CR_CARDS; break;
    case CB_EPI: z[n++] = CR_UNICA; z[n++] = CR_EPTOCAR; break;
    case CB_SOBRE: { const CatItem *ci = cat_item(idx);
      z[n++] = CR_UNICA; if (ci && ci->nElenco > 0) z[n++] = CR_VERFILMO; } break;
    case CB_COL: if (cbCorTemColecao()) z[n++] = CR_POSTERS;
      if (extras_n_trailers() > 0) { z[n++] = CR_TRAILERS; z[n++] = CR_TRSOM; } break;
    case CB_MUSICA: { static MusAlbum al; if (cbMuAlbum(&al)) z[n++] = CR_PLAYER; }
      if (cbCorNRe() > 0) { z[n++] = CR_CARDS; z[n++] = CR_ACOES; } break;
    case CB_DET: z[n++] = CR_FICHA; if (cbRelN() > 0) z[n++] = CR_REL; break;
    default: break;
  }
  if (!n) z[n++] = CR_UNICA;
  return n;
}
static void cbCorConferirZona(int s) {
  int z[4], n = cbCorZonas(s, z), i;
  for (i = 0; i < n; i++) if (z[i] == cbZona) return;
  if (s == CB_MUSICA && cbZona == CR_FAIXAS) return;   // a lista, ao lado do player
  cbZona = s == CB_PROG ? CR_BOTOES : z[0];
}
// Ao chegar numa tela: vindo de cima, a primeira parte (no Progresso, os
// botoes); vindo de baixo, a ultima.
static void cbCorEntrar(int s, int dir) {
  int z[4], n;
  if (!cbCorrida()) return;
  n = cbCorZonas(s, z);
  cbZona = s == CB_PROG && dir > 0 ? CR_BOTOES : dir > 0 || s == CB_EPI || s == CB_SOBRE ? z[0] : z[n - 1];
  cbCorSel = -1; cbCorBot = 0;
}
static int cbCorVertical(int s, SDL_Keycode k) {
  int z[4], n, i;
  if (!cbCorrida() || (k != SDLK_UP && k != SDLK_DOWN) || !cbCorComposta(s)) return 0;
  cbCorConferirZona(s);
  // Episodios: a linha das temporadas tem as proprias teclas (cbEvento).
  if (s == CB_EPI && (cbEpNaTemp || (k == SDLK_UP && cbZona == CR_UNICA) || epVisiveis() < 1)) return 0;
  if (cbZona == CR_FAIXAS) {
    static MusAlbum al;
    if (cbMuAlbum(&al)) {
      if (k == SDLK_UP && cbCorFx > 0) { cbCorFx--; return 1; }
      if (k == SDLK_DOWN && cbCorFx + 1 < al.n) { cbCorFx++; return 1; }
    }
    if (k == SDLK_DOWN && cbCorNRe() > 0) { cbZona = CR_CARDS; return 1; }
    return 0;
  }
  n = cbCorZonas(s, z);
  for (i = 0; i < n && z[i] != cbZona; i++) {}
  if (k == SDLK_DOWN && i + 1 < n) { cbZona = z[i + 1]; return 1; }
  if (k == SDLK_UP && i > 0) { cbZona = z[i - 1]; return 1; }
  return 0;
}
// Devolve -1 quando a tela nao e da pagina corrida (vale a tecla da secao).
static int cbCorTecla(int s, SDL_Keycode k, int ok) {
  if (s == CB_EPI) {   // no botao, ← → nao andam os cartoes; OK toca o episodio em foco
    if (cbCorrida() && cbZona == CR_EPTOCAR && (k == SDLK_LEFT || k == SDLK_RIGHT)) return 0;
    return -1;
  }
  if (!cbCorComposta(s)) return -1;
  cbCorConferirZona(s);
  switch (s) {
    case CB_PROG:   return cbCorProgTecla(k, ok);
    case CB_AVAL:   return cbCorAvalTecla(k, ok);
    case CB_SOBRE:
      if (cbZona == CR_VERFILMO) {
        if (k == SDLK_LEFT || k == SDLK_RIGHT) return 0;
        if (ok == 2) cbElAbrir(cbElFoco);
        return ok ? 1 : 0;
      }
      return cbElTecla(k, ok);
    case CB_COL:    return cbCorColTecla(k, ok);
    case CB_MUSICA: return cbCorMusicaTecla(k, ok);
    case CB_DET:    return cbCorFichaTecla(k, ok);
    default: return -1;
  }
}
static int cbCorConteudo(int s, float a) {
  if (cbCorrida() && s == CB_CIT) { cbCorCitacoes(a); return 1; }
  if (!cbCorComposta(s)) return 0;
  // Lendo ou escrevendo uma resenha, a tela sai de tras (como na Vitrine).
  if (s == CB_AVAL || s == CB_MUSICA) a *= 1.0f - anim_clamp(cbRwE, 0, 1);
  if (!cbSaindoConteudo) cbCorConferirZona(s);
  switch (s) {
    case CB_EPI:    cbCorEpisodios(a); break;
    case CB_PROG:   cbCorProg(a); break;
    case CB_AVAL:   cbCorAval(a); break;
    case CB_SOBRE:  cbCorSobre(a); break;
    case CB_COL:    cbCorColecao(a); break;
    case CB_MUSICA: cbCorMusica(a); break;
    case CB_DET:    cbCorFichaTela(a); break;
    default: return 0;
  }
  return 1;
}
static int cbCorItem(int s) { return s == CB_SOBRE ? cbElFoco : cbZona == CR_REL ? cbRelFoco : 0; }
static void cbCorVolta(int s, int item) {
  if (s == CB_SOBRE) cbElPos = (float)(cbElFoco = item);
  else { cbRelPos = (float)(cbRelFoco = item); cbZona = CR_REL; }
}
static void cbCorZerar(void) {
  cbZona = CR_UNICA; cbCorSel = -1; cbCorBot = 0; cbCorPos = cbCorPosV = 0.0f;
  cbCorReFoco = 0; cbCorReAcao = CB_RE_LER; cbCorRePos = cbCorRePosV = 0.0f;
  cbCorColIni = 0; cbCorTrPos = cbCorTrPosV = cbCorEpPos = cbCorEpPosV = cbCorTpPos = cbCorTpPosV = 0.0f;
  cbCorTpFoco = 0; cbCorFicha = 0; cbCorFx = 0;
}
