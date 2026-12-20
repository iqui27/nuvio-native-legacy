// CINEMA B · FICHA DA PESSOA (Fluxo 02, cinema-b.md, lote CB-11).
//
// Com o estilo Vitrine (detail_cinema_b), a ficha da pessoa troca de desenho:
// barra de cima com o retrato, o nome e as quatro abas em pilula; o relogio e
// o da ilha. Os dados sao os mesmos da ficha 2.1 (fd_ficha, fm_*); so o
// desenho e as teclas mudam. As folhas (opcoes do titulo, quiz, biografia
// paginada) continuam as da ficha 2.1, na ilha.
//
//   Historia    CF-06 ZObBP / CS-01 ZxDJ3: um titulo por vez sobre a arte dele,
//               a fila dos seguintes e a regua da carreira com o filtro Papel
//               (decisao 24 do dono, 17/12/2026: o filtro vale para a regua).
//   Filmografia CF-07..09 rKJcS jHrHD K462aa / CS-02..04: os cinco filtros e a
//               grade de 6 colunas.
//   Sobre       CF-10 uwAMe / CS-05 KKt1W: retrato, biografia, parcerias,
//               premios e familia; bloco sem dado some.
//   Conquistas  CF-11 ALN2V / CS-06 L4KRcV: a trilha com os niveis, o proximo
//               a ver, as outras conquistas e "Como conta".
//
// Movimento: M-14 (troca de titulo na Historia) e M-15 (abas e filtros), com
// os tokens NV_MOTION_*.
//
// Incluido por filmo.c (le os estaticos da ficha): nada aqui e publico.

#define FC_TXT_X   576.0f     // coluna de texto ao lado do cartaz
#define FC_FILA_X 1280.0f     // fila / coluna da direita
#define FC_FIM    1800.0f     // margem direita (120 da borda)
#define FC_GR_COLS 6
#define FC_GR_PASSO_X 285.0f
#define FC_GR_W 256.0f
#define FC_GR_H 384.0f
#define FC_GR_Y 276.0f
#define FC_GR_PASSO_Y 573.0f

static int   fcZona = 1, fcCol, fcAcao, fcPapel, fcAtual = -1, fcAnt = -1, fcDir;
static int   fcOrd[FM_MAX], fcNo;           // sequencia da Historia (por data)
static long  fcPessoa = -1;
static float fcTroca = 10.0f;               // segundos desde a troca de titulo
static float fcAbaT = 10.0f;                // segundos desde a troca de aba/filtro
static float fcMarcaX, fcMarcaV, fcMarcaW, fcMarcaWV; static int fcMarcaPronta;
static float fcBotX, fcBotV; static int fcBotPronto;     // bolinha da regua
static float fcFila, fcFilaV;               // a fila anda um passo (M-14)
// M-14: o cartaz novo cresce por mola ($motion-glide-w); o fundo cruza por
// mola ($motion-veil-k) a partir de 120 ms. M-15: a capsula do filtro afunda.
static float fcCartazK = 1.0f, fcCartazV, fcFundoK = 1.0f, fcFiltroAfunda;
static float fcTrilha, fcTrilhaV;           // Conquistas: a regua enche (M-15)
static float fcRolar, fcRolarV;             // grade
static float fcFocoGr[FM_MAX];
static AnimBorda fcBorda;
static float fcDt;
static float fcFiltroT = 10.0f; static int fcFiltroUlt = -1, fcColChip = 2, fcAbaAnt = -1;
static void fcRegua(const FdFicha *d, float a);
static float fcTabX[4], fcTabW[4];
// Atualizacao R (17/12/2026): Seguir e Cacar no cabecalho, nas quatro abas
// (zona 4); na Historia a regua tem foco proprio (zona 5).
static int   fcHdr;

// ---- pecas ------------------------------------------------------------------
static float fcTexto(TxtEstilo est, const char *s, unsigned cor, float x, float y, float a) {
  TxtLinha l;
  if (!s || !s[0]) return 0.0f;
  l = txt_linha_bruta(est, s, GFX_TOK_BYTES(cor), 255);
  if (a > 0.002f) txt_desenhar_alpha(l, x, y, a * GFX_TOK_A(cor));
  return (float)l.w;
}
static float fcTextoCorta(TxtEstilo est, const char *s, unsigned cor, float x, float y, float w, float a) {
  TxtLinha l;
  if (!s || !s[0]) return 0.0f;
  l = txt_linha_corta_bruta(est, s, GFX_TOK_BYTES(cor), 255, w);
  if (a > 0.002f) txt_desenhar_alpha(l, x, y, a * GFX_TOK_A(cor));
  return (float)l.w;
}
static float fcLarg(TxtEstilo est, const char *s) { return s && s[0] ? (float)txt_largura(est, s) : 0.0f; }
static void fcIcone(const char *nome, float x, float y, float t, unsigned cor, float a) {
  if (a > 0.002f) gfx_icone((GfxRect){ x, y, t, t }, nome, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
}
static float fcSep(TxtEstilo est, float x, float y, float a) {
  return 16.0f + fcTexto(est, "·", NV_C_GLASS_FG_62, x + 16.0f, y, a) + 16.0f;
}
static void fcCapsula(GfxRect r, unsigned cor, float a) {
  if (a <= 0.002f || r.w <= 0) return;
  if (ajustes_vidro()) gfx_vidro_chip(r, 0.5f, 0.0f, a);
  gfx_cor(r, 0.5f, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
}
static const char *fcUrlTam(const char *u, const char *tam) {
  static char buf[4][512];
  static int k;
  const char *p, *barra;
  char *o;
  if (!u || !u[0] || !(p = strstr(u, "image.tmdb.org/t/p/"))) return u;
  p += strlen("image.tmdb.org/t/p/");
  if (!(barra = strchr(p, '/'))) return u;
  o = buf[k++ % 4];
  snprintf(o, sizeof buf[0], "%.*s%s%s", (int)(p - u), u, tam, barra);
  return o;
}
static float fcRampa(float t, float de, float dur) { return anim_clamp((t - de) / dur, 0, 1); }
// Acao em capsula de vidro, 64 de altura (as mesmas do Cinema B).
static float fcAcaoW(const char *rot) { return 20.0f + 32.0f + 12.0f + fcLarg(TXT_CB_24B, rot) + 30.0f; }
static float fcAcaoBotao(float x, float y, const char *ico, const char *rot, const char *extra, int foco, float a) {
  float w = fcAcaoW(rot) + (extra ? fcLarg(TXT_CB_24B, extra) + 40.0f : 0.0f);
  GfxRect b = { x, y, w, 64.0f };
  if (a <= 0.002f) return w;
  fcCapsula(b, foco ? NV_C_GLASS_SEG_ON : NV_C_GLASS_CHIP, a);
  fcIcone(ico, x + 20.0f, y + 16.0f, 32.0f, NV_C_GLASS_FG, a);
  x += 64.0f + fcTexto(TXT_CB_24B, rot, NV_C_GLASS_FG, x + 64.0f, y + 15.0f, a);
  if (extra) {
    x += fcSep(TXT_CB_24B, x, y + 15.0f, a);
    fcTexto(TXT_CB_24B, extra, NV_C_GLASS_FG, x, y + 15.0f, a);
  }
  return w;
}
// Cartaz com a arte do TMDB; sem arte, o nome no lugar (CS-02).
static void fcCartaz(const FmCredito *c, GfxRect r, const char *tam, float a) {
  const char *u = c->poster[0] ? fcUrlTam(c->poster, tam) : "";
  GLuint t = u[0] ? tex_obter_larg(u, (int)r.w) : 0;
  float raio = ajustes_raio_poster_px() / r.h;
  if (a <= 0.002f) return;
  // O tamanho maior ainda chegando: o da fila (w342), que ja esta na memoria.
  if (!t && u[0] && strcmp(tam, "w342")) { u = fcUrlTam(c->poster, "w342"); t = tex_obter_larg(u, 240); }
  if (t) {
    gfx_tex_aspect_atual = tex_aspecto(u);
    gfx_rect(r, t, GFX_CARD, 0, 0, 0, raio, 0, 0, 0, a);
    gfx_tex_aspect_atual = 0.0f;
  } else {
    gfx_cor(r, raio, GFX_TOK_RGB(NV_C_GLASS_SOLID), a);
    txt_bloco_centro_bruto(TXT_CB_24B, c->titulo, GFX_TOK_BYTES(NV_C_GLASS_FG_88), r.x + 20.0f,
                           r.y + r.h * 0.5f - 34.0f, r.w - 40.0f, 34.0f, a, 3);
  }
}

// ---- dados --------------------------------------------------------------------
static float fcDataNum(const FmCredito *c) {
  int y = 0, m = 1, d = 1;
  if (c->lancamento[0] && sscanf(c->lancamento, "%d-%d-%d", &y, &m, &d) >= 1 && y > 0)
    return (float)y + (float)(m - 1) / 12.0f + (float)(d - 1) / 365.0f;
  return c->ano > 0 ? (float)c->ano + 0.5f : 0.0f;
}
// Papel do filtro da Historia (as mesmas cinco opcoes da grade).
static int fcPassa(const FmCredito *c, int papel) {
  switch (papel) {
    case FM_P_ATUA: return (c->papeis & FM_ATUA) && !c->voz;
    case FM_P_DIR:  return (c->papeis & FM_DIR) != 0;
    case FM_P_ROT:  return (c->papeis & FM_ROT) != 0;
    case FM_P_VOZ:  return (c->papeis & FM_ATUA) && c->voz;
    default:        return 1;
  }
}
// Sequencia da Historia: o nucleo (sem participacoes) com o papel do filtro,
// em ordem de data; sem data, no fim.
static void fcMontar(const FdFicha *d) {
  fcNo = 0;
  for (int i = 0; i < d->n; i++)
    if (!d->c[i].ruido && fcPassa(&d->c[i], fcPapel)) fcOrd[fcNo++] = i;
  for (int i = 1; i < fcNo; i++) {
    int v = fcOrd[i], j = i;
    float dv = fcDataNum(&d->c[v]);
    if (dv <= 0) dv = 99999.0f;
    while (j > 0) {
      float du = fcDataNum(&d->c[fcOrd[j - 1]]);
      if (du <= 0) du = 99999.0f;
      if (du <= dv) break;
      fcOrd[j] = fcOrd[j - 1]; j--;
    }
    fcOrd[j] = v;
  }
}
static int fcPos(int idx) { for (int i = 0; i < fcNo; i++) if (fcOrd[i] == idx) return i; return -1; }
static void fcVistoPapel(const FdFicha *d, int papel, int *visto, int *total) {
  *visto = *total = 0;
  for (int i = 0; i < d->n; i++) {
    const FmCredito *c = &d->c[i];
    if (c->ruido || c->proximo || !fcPassa(c, papel)) continue;
    (*total)++;
    *visto += d->st[i].estado == FM_VISTO;
  }
}
static void fcMin(int min, char *dst, size_t n) {
  if (min >= 60 && min % 60) snprintf(dst, n, i18n("%d h %d min"), min / 60, min % 60);
  else if (min >= 60) snprintf(dst, n, i18n("%d h"), min / 60);
  else snprintf(dst, n, i18n("%d min"), min);
}
// "Parou em 1 h 32 min · 1 h 12 min restantes" (filme) ou "Parou em T2 E4 ·
// faltam 5 episódios" (serie). Devolve 0 se nao ha andamento a dizer.
static int fcAndamento(const FmCredito *c, const FmEstado *s, char *a1, size_t n1, char *a2, size_t n2) {
  int ci = c->imdb[0] ? cat_indice_por_imdb(c->imdb) : -1;
  const CatItem *it = ci >= 0 ? cat_item(ci) : NULL;
  a1[0] = a2[0] = 0;
  if (s->estado != FM_ANDA) return 0;
  if (c->tv) {
    int falta = c->eps > s->epsVistos ? c->eps - s->epsVistos : 0;
    if (it && it->temporada > 0) snprintf(a1, n1, i18n("Parou em T%d E%d"), it->temporada, it->episodio);
    else snprintf(a1, n1, i18n("%d de %d episódios"), s->epsVistos, c->eps);
    if (falta == 1) snprintf(a2, n2, "%s", i18n("falta 1 episódio"));
    else if (falta > 1) snprintf(a2, n2, i18n("faltam %d episódios"), falta);
    return 1;
  }
  if (it && it->restanteMin > 0 && it->progresso > 0 && it->progresso < 100) {
    int total = (int)((float)it->restanteMin * 100.0f / (float)(100 - it->progresso) + 0.5f);
    char t1[40], t2[40];
    fcMin(total - it->restanteMin, t1, sizeof t1);
    fcMin(it->restanteMin, t2, sizeof t2);
    snprintf(a1, n1, i18n("Parou em %s"), t1);
    snprintf(a2, n2, i18n("%s restantes"), t2);
    return 1;
  }
  snprintf(a1, n1, i18n("%d%% assistido"), s->pct);
  return 1;
}
// Parcerias: colegas de elenco em mais de um titulo do nucleo.
typedef struct { char nome[40]; int n, ordem; } FcPar;
static int fcParcerias(const FdFicha *d, FcPar *out, int max) {
  static FcPar p[256];
  int np = 0, k = 0;
  for (int i = 0; i < d->n; i++) {
    const FmCredito *c = &d->c[i];
    if (c->ruido) continue;
    for (int j = 0; j < c->nCom; j++) {
      int q = 0;
      if (!c->com[j][0] || !strcmp(c->com[j], pessoa_nome())) continue;
      while (q < np && strcmp(p[q].nome, c->com[j])) q++;
      if (q == np) { if (np == 256) continue; snprintf(p[np].nome, sizeof p[np].nome, "%s", c->com[j]); p[np].n = 0; p[np].ordem = np; np++; }
      p[q].n++;
    }
  }
  for (int i = 1; i < np; i++) {
    FcPar v = p[i]; int j = i;
    while (j > 0 && (p[j - 1].n < v.n || (p[j - 1].n == v.n && p[j - 1].ordem > v.ordem))) { p[j] = p[j - 1]; j--; }
    p[j] = v;
  }
  for (int i = 0; i < np && k < max; i++) if (p[i].n >= 2) out[k++] = p[i];
  return k;
}

// ---- estado ------------------------------------------------------------------
static void fcEntrar(const FdFicha *d) {
  FmConquista cq[FM_CQ_MAX];
  int motivo, nivel, nc;
  fcMontar(d);
  nc = fm_conquistas(d->pessoa, pessoa_nome(), d->c, d->st, d->n, cq);
  fcAtual = fm_proximo(d->c, d->st, d->n, FM_ATUA, cq, nc, &motivo, &nivel);
  if (fcAtual < 0 || fcPos(fcAtual) < 0) fcAtual = fcNo ? fcOrd[fcNo - 1] : -1;
  fcAnt = -1; fcTroca = 10.0f; fcBotPronto = 0; fcFila = 0; fcFilaV = 0; fcCartazK = fcFundoK = 1.0f; fcCartazV = 0.0f;
}
static void fcAbrirFicha(void) {
  if (fcPessoa != pessoa_id()) {
    fcPessoa = pessoa_id();
    fcPapel = 0; fcAtual = -1; fcAcao = 0; fcCol = 0;
  }
  fcZona = 1; fcAbaT = 0.0f; fcMarcaPronta = 0; fcBotPronto = 0;
  fcRolar = fcRolarV = 0; memset(fcFocoGr, 0, sizeof fcFocoGr);
  memset(&fcBorda, 0, sizeof fcBorda);
}
static void fcTrocarTitulo(int novo, int dir) {
  if (novo == fcAtual) return;
  fcAnt = fcAtual; fcAtual = novo; fcDir = dir; fcTroca = 0.0f;
  if (!anim_politica_reduzida) { fcFila = (float)dir * 264.0f; fcFilaV = 0.0f; fcCartazK = 0.0f; fcCartazV = 0.0f; fcFundoK = 0.0f; }
}
static void fcBater(int dir) { anim_borda_bater(&fcBorda, (float)(dir * NV_MOTION_SHAKE_PX)); }
static void fcTrocarAba(int nova) {
  if (nova == aba) return;
  aba = nova; fcAbaT = 0.0f; topo = 0; filtro.ano = 0; fcRolar = 0;
  if (aba == 2) fd_sobre();
  fcTrilha = 0.0f; fcTrilhaV = 0.0f;
}
static void fcAtualizar(float dt) {
  const FdFicha *d = fd_ficha();
  fcDt = dt; fcTroca += dt; fcAbaT += dt; fcFiltroT += dt;
  if (d->pronto && (fcAtual < 0 || fcAtual >= d->n)) fcEntrar(d);
  fcFila = anim_mola2(&fcFilaV, fcFila, 0.0f, dt, NV_MOTION_GLIDE_W);
  if (anim_politica_reduzida) { fcCartazK = fcFundoK = 1.0f; fcCartazV = 0.0f; }
  else {
    fcCartazK = anim_mola2(&fcCartazV, fcCartazK, 1.0f, dt, NV_MOTION_GLIDE_W);
    if (fcTroca >= 0.12f) fcFundoK = anim_mola(fcFundoK, 1.0f, dt, NV_MOTION_VEIL_K);
  }
  fcFiltroAfunda = anim_rampa(fcFiltroAfunda, 0.0f, dt, 160.0f);
  anim_borda_passo(&fcBorda, dt, anim_politica_reduzida);
  { int linha = aba == 1 && fcZona == 2 ? fcCol / FC_GR_COLS : 0;
    fcRolar = anim_mola2(&fcRolarV, fcRolar, (float)linha * FC_GR_PASSO_Y, dt, NV_MOTION_GLIDE_W); }
  for (int i = 0; i < FM_MAX; i++) {
    int f = aba == 1 && fcZona == 2 && !camada && i < ni && i == fcCol;
    fcFocoGr[i] = anim_politica_reduzida ? (float)f : anim_mola(fcFocoGr[i], (float)f, dt, NV_MOTION_FOCUS_K);
  }
}

// ---- barra de cima ----------------------------------------------------------
// Cacar: a mesma acao da ficha 2.1 (filmo.c, zona 0), com o aviso da ilha.
static int fcCacaTipo(void) { return !strcmp(pessoa_area(), "Direção") ? CACA_DIRECAO : CACA_ATUACAO; }
static void fcCacar(const FdFicha *d) {
  int i;
  caca_previa(fcCacaTipo(), d->pessoa, pessoa_nome(), pessoa_foto());
  i = caca_previa_cacar();
  if (i >= 0) {
    CacaInfo c;
    if (caca_info(i, &c)) {
      IlhaAcao ac;
      char frase[160];
      snprintf(frase, sizeof frase, i18n("Caçando %s"), c.nome);
      memset(&ac, 0, sizeof ac);
      ac.icone = "aj_crosshair"; ac.frase = frase; ac.titulo = c.nome; ac.onde = i18n("Perfil · Caça");
      ac.thumb = c.foto; ac.voar = c.foto[0] != 0; ac.tipo = ILHA_ACENTO;
      ilhaacao_feita(&ac);
    }
  }
}
// Capsula do cabecalho: 56 de altura, 20 | icone 32 | 12 | rotulo 28/600 | 28.
static float fcHdrW(const char *rot) { return 20.0f + 32.0f + 12.0f + fcLarg(TXT_CB_24S, rot) + 28.0f; }
static void fcHdrBotao(float x, const char *ico, const char *rot, int foco, float a) {
  float w = fcHdrW(rot);
  TxtLinha l = txt_linha_bruta(TXT_CB_24S, rot, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  fcCapsula((GfxRect){ x, 34.0f, w, 56.0f }, foco ? NV_C_GLASS_SEG_ON : NV_C_GLASS_CHIP, a);
  fcIcone(ico, x + 20.0f, 46.0f, 32.0f, NV_C_GLASS_FG, a);
  if (a > 0.002f) txt_desenhar_alpha(l, x + 64.0f, 62.0f - (float)l.h * 0.5f, a * GFX_TOK_A(NV_C_GLASS_FG));
}
static void fcBarra(float a) {
  const FdFicha *d = fd_ficha();
  const char *f = pessoa_foto();
  GfxRect av = { 120.0f, 34.0f, 56.0f, 56.0f };
  GLuint t = f[0] ? tex_obter_larg(f, 56) : 0;
  float total = 12.0f, x, selX = 0, selW = 0, tabX, wS, wC, xS, xC, cw[4];
  const char *seg = i18n(d->seguindo ? "Seguindo" : "Seguir");
  const char *cac = i18n(caca_achar(fcCacaTipo(), d->pessoa, "") >= 0 ? "Na caçada" : "Caçar");
  char cont[4][24], sub[48], anos[32];
  int core = 0, a0 = 0, a1 = 0;
  // Contagens das abas e o subtitulo («42 títulos · 1989 – 2028»).
  memset(cont, 0, sizeof cont); sub[0] = anos[0] = 0;
  if (d->pronto) {
    FmConquista cq[FM_CQ_MAX];
    int nc = fm_conquistas(d->pessoa, pessoa_nome(), d->c, d->st, d->n, cq), feitas = 0;
    for (int i = 0; i < d->n; i++) {
      if (d->c[i].ruido) continue;
      core++;
      if (d->c[i].ano > 0 && (!a0 || d->c[i].ano < a0)) a0 = d->c[i].ano;
      if (d->c[i].ano > a1) a1 = d->c[i].ano;
    }
    for (int i = 0; i < nc; i++) feitas += cq[i].nivel > 0;
    if (core) snprintf(cont[1], sizeof cont[1], "%d", core);
    if (nc) snprintf(cont[3], sizeof cont[3], "%d/%d", feitas, nc);
    if (core) {
      snprintf(sub, sizeof sub, i18n(core == 1 ? "%d título" : "%d títulos"), core);
      if (a0 && a1 > a0) snprintf(anos, sizeof anos, "%d – %d", a0, a1);
      else if (a0) snprintf(anos, sizeof anos, "%d", a0);
    }
  }
  // Seguir e Cacar encostados no relogio (Cacar termina em x 1727).
  wS = fcHdrW(seg); wC = fcHdrW(cac);
  xC = 1727.0f - wC;
  // A ilha do relogio cresce com o avatar do perfil ou a enquete: Cacar
  // termina 16 antes dela (a prancha: x 1727 com a ilha em x 1743). Mede o
  // relogio em repouso, nao a pilula: um aviso da ilha passa por cima sem
  // mexer no cabecalho.
  if (ajustes_relogio_ligado()) {
    float esq = (NV_LAYOUT_REAL_W - NV_ILHA_MARGEM_D - ilha_relogio_largura()) * NV_TELA_W / NV_LAYOUT_REAL_W;
    if (esq - 16.0f < 1727.0f) xC = esq - 16.0f - wC;
  }
  xS = xC - 12.0f - wS;
  for (int i = 0; i < 4; i++) {
    cw[i] = cont[i][0] ? 10.0f + fcLarg(TXT_CB_22M, cont[i]) : 0.0f;
    fcTabW[i] = fcLarg(TXT_CB_24B, i18n(abas[i])) + cw[i] + 48.0f; total += fcTabW[i];
  }
  // As abas ficam no centro; se Seguindo / Na caçada (ou texto ampliado)
  // encostariam, as abas recuam e o nome corta antes delas.
  tabX = (NV_TELA_W - total) * 0.5f;
  if (tabX + total > xS - 24.0f) tabX = xS - 24.0f - total;
  if (t) {
    gfx_tex_aspect_atual = tex_aspecto(f);
    gfx_rect(av, t, GFX_CARD, 0, 0, 0, 0.5f, 0, 0, 0, a);
    gfx_tex_aspect_atual = 0.0f;
  } else gfx_cor(av, 0.5f, GFX_TOK_RGB(NV_C_GLASS_CHIP), GFX_TOK_A(NV_C_GLASS_CHIP) * a);
  { float nw = tabX - 24.0f - 192.0f;
    if (nw > 40.0f) {
      fcTextoCorta(TXT_CB_24B, pessoa_nome(), NV_C_GLASS_FG, 192.0f, sub[0] ? 32.0f : 46.0f, nw, a);
      if (sub[0]) {
        float sx = 192.0f + fcTextoCorta(TXT_CB_22M, sub, NV_C_GLASS_FG_62, 192.0f, 66.0f, nw, a);
        if (anos[0] && sx + 48.0f + fcLarg(TXT_CB_22M, anos) <= 192.0f + nw) {
          sx += fcSep(TXT_CB_22M, sx, 66.0f, a);
          fcTexto(TXT_CB_22M, anos, NV_C_GLASS_FG_62, sx, 66.0f, a);
        }
      }
    } }
  x = tabX;
  fcCapsula((GfxRect){ x, 28.0f, total, 67.0f }, NV_C_GLASS_SEG, a);
  x += 6.0f;
  for (int i = 0; i < 4; i++) { fcTabX[i] = x; if (i == aba) { selX = x; selW = fcTabW[i]; } x += fcTabW[i]; }
  if (!fcMarcaPronta) { fcMarcaX = selX; fcMarcaW = selW; fcMarcaV = fcMarcaWV = 0; fcMarcaPronta = 1; }
  // M-15: a marca desliza ate a aba nova (NV_MOLA_FOCO); reduzido, de uma vez.
  if (anim_politica_reduzida) { fcMarcaX = selX; fcMarcaW = selW; }
  else { fcMarcaX = anim_mola(fcMarcaX, selX, fcDt, NV_MOLA_FOCO); fcMarcaW = anim_mola(fcMarcaW, selW, fcDt, NV_MOLA_FOCO); }
  { GfxRect m = { fcMarcaX, 34.0f, fcMarcaW, 55.0f };
    gfx_cor(m, 0.5f, GFX_TOK_RGB(NV_C_GLASS_SEG_ON), GFX_TOK_A(NV_C_GLASS_SEG_ON) * a);
    // Com o foco nas abas, a marca acende mais um degrau (sem contorno).
    if (fcZona == 0 && !camada)
      gfx_cor(m, 0.5f, GFX_TOK_RGB(NV_C_GLASS_SEG_ON), GFX_TOK_A(NV_C_GLASS_SEG_ON) * a); }
  for (int i = 0; i < 4; i++) {
    int dd = abs(i - aba);
    unsigned cor = dd == 0 ? NV_C_GLASS_FG : dd == 1 ? NV_C_GLASS_FG_88 : NV_C_GLASS_FG_62;
    float w = fcTexto(TXT_CB_24B, i18n(abas[i]), cor, fcTabX[i] + 24.0f, 46.0f, a);
    if (cont[i][0]) fcTexto(TXT_CB_22M, cont[i], NV_C_GLASS_FG_62, fcTabX[i] + 34.0f + w, 48.0f, a);
  }
  fcHdrBotao(xS, d->seguindo ? "visto" : "mais", seg, fcZona == 4 && fcHdr == 0 && !camada, a);
  fcHdrBotao(xC, "aj_crosshair", cac, fcZona == 4 && fcHdr == 1 && !camada, a);
}

// ---- Historia (CF-06, CS-01) ------------------------------------------------
static void fcFundo(const FdFicha *d, float a) {
  float k = anim_politica_reduzida ? 1.0f : anim_clamp(fcFundoK, 0.0f, 1.0f);
  int lado[2] = { fcAnt, fcAtual };
  float al[2] = { 1.0f - k, k };
  for (int s = 0; s < 2; s++) {
    const FmCredito *c = lado[s] >= 0 && lado[s] < d->n ? &d->c[lado[s]] : NULL;
    GLuint t;
    if (!c || !c->fundo[0] || al[s] <= 0.002f) continue;
    t = tex_obter_larg(c->fundo, 1280);
    if (!t) continue;
    gfx_tex_aspect_atual = tex_aspecto(c->fundo);
    gfx_rect((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, t, GFX_CARD, 0, 0, 0, 0, 0, 0, 0, a * al[s] * 0.30f);
    gfx_tex_aspect_atual = 0.0f;
  }
  // Base escura: a arte fica de textura, o texto le em cima.
  { float pos[3] = { 0, 0.55f, 1 };
    unsigned cor[3] = { NV_C_FLOW00_HERO_SCRIM_35, NV_C_FLOW00_HERO_SCRIM_70, NV_C_BG_NEUTRAL };
    for (int i = 0; i < 3; i++) cor[i] = (cor[i] & 0xFFFFFF00u) | (unsigned)((float)(cor[i] & 255u) * a);
    gfx_degrade((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, 0, 3, pos, cor); }
}
static void fcTituloTexto(const FdFicha *d, int idx, float a, float dy) {
  const FmCredito *c = &d->c[idx];
  const FmEstado *s = &d->st[idx];
  char b[160], p[200], a1[80], a2[80];
  float x = FC_TXT_X, y = 418.0f + dy;
  if (a <= 0.002f) return;
  if (c->ano > 0) {
    snprintf(b, sizeof b, "%d", c->ano);
    fcIcone("aj_calendar", x, y + 2.0f, 30.0f, NV_C_GLASS_FG_88, a);
    x += 40.0f + fcTexto(TXT_CB_24B, b, NV_C_GLASS_FG_88, x + 40.0f, y, a) + 28.0f;
  }
  fm_rotulo(c, p, sizeof p, i18n);
  fcIcone("aj_star", x, y + 2.0f, 30.0f, NV_C_GLASS_FG_88, a);
  x += 40.0f + fcTexto(TXT_CB_24B, p, NV_C_GLASS_FG_88, x + 40.0f, y, a) + 28.0f;
  if (c->nota > 0) {
    GfxRect selo = { x, y - 2.0f, 16.0f + fcLarg(TXT_G16B, "TMDB"), 38.0f };
    snprintf(b, sizeof b, "%d,%d", c->nota / 10, c->nota % 10);
    fcCapsula(selo, NV_C_GLASS_CHIP, a);
    fcTexto(TXT_G16B, "TMDB", NV_C_GLASS_FG_88, selo.x + 8.0f, selo.y + 9.0f, a);
    fcTexto(TXT_CB_24B, b, NV_C_GLASS_FG, selo.x + selo.w + 10.0f, y, a);
  }
  txt_cabe_bruta(TXT_CB_52B, c->titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), FC_TXT_X, 452.0f + dy, FC_FILA_X - FC_TXT_X - 40.0f, 0.6f, a);
  if (c->personagem[0] && (c->papeis & FM_ATUA)) {
    char per[FM_PAP];
    fm_personagem(c, per, sizeof per);
    snprintf(b, sizeof b, i18n("como %s"), per[0] ? per : c->personagem);
  } else snprintf(b, sizeof b, "%s", p);
  fcTextoCorta(TXT_CB_32L, b, NV_C_GLASS_FG_88, FC_TXT_X, 548.0f + dy, FC_FILA_X - FC_TXT_X - 40.0f, a);
  x = FC_TXT_X; y = 610.0f + dy;
  if (fcAndamento(c, s, a1, sizeof a1, a2, sizeof a2)) {
    fcIcone("aj_clock", x, y + 2.0f, 30.0f, NV_C_GLASS_FG_88, a);
    x += 42.0f + fcTexto(TXT_CB_24M, a1, NV_C_GLASS_FG_88, x + 42.0f, y, a);
    if (a2[0]) { x += fcSep(TXT_CB_24M, x, y, a); fcTexto(TXT_CB_24M, a2, NV_C_GLASS_FG_88, x, y, a); }
  } else if (s->estado == FM_EM_BREVE || c->proximo) {
    fcIcone("aj_calendar", x, y + 2.0f, 30.0f, NV_C_GLASS_FG_62, a);
    fcTexto(TXT_CB_24M, i18n("Em breve"), NV_C_GLASS_FG_62, x + 42.0f, y, a);
  } else if (s->estado == FM_VISTO) {
    fcIcone("aj_circle-check", x, y + 2.0f, 30.0f, NV_C_GLASS_FG_88, a);
    fcTexto(TXT_CB_24M, i18n("Visto"), NV_C_GLASS_FG_88, x + 42.0f, y, a);
  }
}
static const char *fcRotuloAcao(const FmEstado *s) {
  return s->estado == FM_ANDA ? "Continuar" : s->estado == FM_VISTO ? "Ver de novo" : "Assistir";
}
static void fcHistoria(const FdFicha *d, float a) {
  static const char *const PAPEL[5] = { "Todas", "Atuação", "Direção", "Roteiro", "Voz" };
  float ar, ag, ab, kTxtSai, kTxtEntra, kCartaz;
  int pos;
  if (fcAtual < 0 || fcAtual >= d->n) return;
  if (fcPos(fcAtual) < 0) fcMontar(d);
  pos = fcPos(fcAtual);
  ajustes_acento(&ar, &ag, &ab);
  kTxtSai = anim_politica_reduzida ? (fcTroca * 1000.0f >= NV_MOTION_FADE_REDUCED_MS ? 0.0f : 1.0f - fcTroca * 1000.0f / NV_MOTION_FADE_REDUCED_MS)
                                   : 1.0f - fcRampa(fcTroca, 0.0f, NV_MOTION_EXIT_MS / 1000.0f);
  kTxtEntra = anim_politica_reduzida ? fcRampa(fcTroca, 0.0f, NV_MOTION_FADE_REDUCED_MS / 1000.0f)
                                     : fcRampa(fcTroca, 0.36f, 0.40f);
  kCartaz = anim_politica_reduzida ? 1.0f : anim_clamp(fcCartazK, 0.0f, 1.0f);
  // Cartaz grande, 400x600, e o andamento embaixo.
  { const FmCredito *c = &d->c[fcAtual];
    const FmEstado *s = &d->st[fcAtual];
    GfxRect r = { 120.0f, 140.0f, 400.0f, 600.0f };
    if (fcAnt >= 0 && fcAnt < d->n && kCartaz < 1.0f) fcCartaz(&d->c[fcAnt], r, "w500", a * (1.0f - kCartaz));
    { float e = 0.94f + 0.06f * fcCartazK;   // a mola pode passar um pouco: o cartaz assenta
      GfxRect g = { r.x + r.w * (1 - e) * 0.5f, r.y + r.h * (1 - e) * 0.5f, r.w * e, r.h * e };
      fcCartaz(c, g, "w500", a * kCartaz); }
    if (s->estado == FM_ANDA || s->estado == FM_VISTO) {
      float v = s->estado == FM_VISTO ? 1.0f : c->tv && c->eps ? (float)s->epsVistos / (float)c->eps : (float)s->pct / 100.0f;
      GfxRect tr = { 120.0f, 756.0f, 400.0f, 6.0f };
      gfx_cor(tr, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG_32), GFX_TOK_A(NV_C_GLASS_FG_32) * a);
      tr.w = 400.0f * anim_clamp(v, 0, 1);
      if (tr.w > 0.5f) gfx_cor(tr, 0.5f, ar, ag, ab, a);
    }
  }
  // Texto: o antigo sai, o novo entra subindo (M-14).
  if (fcAnt >= 0 && fcAnt < d->n && kTxtSai > 0.002f) fcTituloTexto(d, fcAnt, a * kTxtSai, 0.0f);
  fcTituloTexto(d, fcAtual, a * kTxtEntra, (1.0f - kTxtEntra) * NV_MOTION_ENTER_DY);
  // Acoes.
  { const FmEstado *s = &d->st[fcAtual];
    char n[16];
    float x = FC_TXT_X;
    int vv, tt;
    fcVistoPapel(d, fcPapel, &vv, &tt);   // sem os lancamentos futuros, como o "Você viu"
    snprintf(n, sizeof n, "%d", tt);
    x += fcAcaoBotao(x, 676.0f, "aj_play", i18n(fcRotuloAcao(s)), NULL, fcZona == 1 && fcAcao == 0 && !camada, a) + 16.0f;
    fcAcaoBotao(x, 676.0f, "aj_layout-grid", i18n("Ver todos"), n, fcZona == 1 && fcAcao == 1 && !camada, a); }
  // Fila: os seguintes na ordem, 240x360; anda um passo na troca.
  for (int k = 0; k < 4 && pos + 1 + k < fcNo; k++) {
    int idx = fcOrd[pos + 1 + k];
    const FmCredito *c = &d->c[idx];
    float x = FC_FILA_X + 264.0f * (float)k + fcFila;
    GfxRect r = { x, 380.0f, 240.0f, 360.0f };
    char b[200], p[120];
    float al = a * (k == 0 && fcFila < 0 ? anim_clamp(1.0f + fcFila / 264.0f, 0, 1) : 1.0f);
    if (x > NV_TELA_W) break;
    fcCartaz(c, r, "w342", al);
    if (d->st[idx].estado == FM_VISTO) badges_check_cartao(r, 0, al);
    else if (d->st[idx].estado == FM_ANDA) {
      float v = c->tv && c->eps ? (float)d->st[idx].epsVistos / (float)c->eps : (float)d->st[idx].pct / 100.0f;
      GfxRect tr = { r.x + 12.0f, r.y + r.h - 16.0f, r.w - 24.0f, 5.0f };
      gfx_cor(tr, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG_32), GFX_TOK_A(NV_C_GLASS_FG_32) * al);
      tr.w *= anim_clamp(v, 0, 1); if (tr.w > 0.5f) gfx_cor(tr, 0.5f, ar, ag, ab, al);
    }
    fm_rotulo(c, p, sizeof p, i18n);
    if (c->ano > 0) snprintf(b, sizeof b, "%d · %s", c->ano, p); else snprintf(b, sizeof b, "%s", p);
    fcTextoCorta(TXT_CB_22M, b, NV_C_GLASS_FG_62, x, 758.0f, 240.0f, al);
    txt_bloco_corta_bruto(TXT_CB_24X, c->titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), x, 790.0f, 240.0f, 34.0f, al, 2);
  }
  // Pe: "Voce viu" e os papeis, o capitulo a direita, a regua embaixo.
  { float x = 120.0f, y = 878.0f, cx, total = 0, larg[5];
    int v[5], t[5];
    char b[32];
    x += fcTexto(TXT_CB_24M, i18n("Você viu"), NV_C_GLASS_FG_62, x, y, a) + 14.0f;
    for (int i = 0; i < 5; i++) {
      fcVistoPapel(d, i, &v[i], &t[i]);
      snprintf(b, sizeof b, "%d/%d", v[i], t[i]);
      larg[i] = 44.0f + fcLarg(TXT_CB_24B, i18n(PAPEL[i])) + 10.0f + fcLarg(TXT_CB_22M, b);
      total += larg[i];
    }
    fcCapsula((GfxRect){ x, 868.0f, total + 8.0f, 52.0f }, NV_C_GLASS_SEG, a);
    cx = x + 4.0f;
    for (int i = 0; i < 5; i++) {
      GfxRect r = { cx, 872.0f, larg[i], 44.0f };
      if (i == fcPapel) {
        gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_GLASS_SEG_ON), GFX_TOK_A(NV_C_GLASS_SEG_ON) * a);
        if (fcZona == 2 && !camada) gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_GLASS_SEG_ON), GFX_TOK_A(NV_C_GLASS_SEG_ON) * a);
      }
      snprintf(b, sizeof b, "%d/%d", v[i], t[i]);
      { float w = fcTexto(TXT_CB_24B, i18n(PAPEL[i]), i == fcPapel ? NV_C_GLASS_FG : NV_C_GLASS_FG_88, cx + 22.0f, y - 2.0f, a);
        fcTexto(TXT_CB_22M, b, NV_C_GLASS_FG_62, cx + 22.0f + w + 10.0f, y, a); }
      cx += larg[i];
    }
  }
  fcRegua(d, a);
}

// Regua da carreira (atualizacao R, quadro y 868): os capitulos em trechos (o
// do titulo em foco claro), sob cada um o ano de inicio e o marco que o abre,
// um traco por titulo da sequencia (marco mais alto; visto claro, em
// andamento no acento, nao visto apagado, futuro em ponto) e a bolinha no
// titulo em foco. Acima, a direita, «capítulo · você viu X de Y».
#define FC_RG_Y 868.0f
static float fcReguaX(float v, float y0, float y1) {
  return 120.0f + (FC_FIM - 120.0f) * anim_clamp((v - y0) / (y1 - y0), 0, 1);
}
static int fcCaps(const FdFicha *d, FmMarco *m, int *nm, FmCap *caps) {
  *nm = fm_marcos(d->c, d->n, m, FM_MARCOS_MAX);
  return fm_capitulos(d->c, d->n, m, *nm, caps, FM_CAP_MAX);
}
static int fcCapDe(const FmCap *caps, int nc, int ano) {
  for (int i = 0; i < nc; i++) if (ano >= caps[i].de && ano <= caps[i].ate) return i;
  return -1;
}
// Forma curta do marco sob o trecho: os nomes inteiros nao cabem.
static const char *fcMarcoCurto(int tipo) {
  if (tipo == FM_M_PROTAG) return "Papel principal";
  if (tipo == FM_M_DIRECAO) return "Direção";
  if (tipo == FM_M_AGORA || tipo == FM_C_UNICO) return "";
  return fm_marco_nome(tipo);
}
// Na regua, ← → vao ao primeiro titulo do capitulo vizinho que tenha titulo na
// sequencia (o filtro Papel vale). Devolve 0 no limite.
static int fcCapPasso(const FdFicha *d, int dir) {
  FmMarco m[FM_MARCOS_MAX];
  FmCap caps[FM_CAP_MAX];
  int nm, nc = fcCaps(d, m, &nm, caps), ci;
  if (!nc || fcAtual < 0 || !fcNo) return 0;
  ci = d->c[fcAtual].ano > 0 ? fcCapDe(caps, nc, d->c[fcAtual].ano) : nc;
  for (int j = ci + dir; j >= 0 && j < nc; j += dir)
    for (int k = 0; k < fcNo; k++) {
      int ano = d->c[fcOrd[k]].ano;
      if (ano >= caps[j].de && ano <= caps[j].ate) { fcTrocarTitulo(fcOrd[k], dir); return 1; }
    }
  return 0;
}
static void fcRegua(const FdFicha *d, float a) {
  FmMarco m[FM_MARCOS_MAX];
  FmCap caps[FM_CAP_MAX];
  int nm, nc = fcCaps(d, m, &nm, caps), a0 = 0, a1 = 0, ci = -1, marco[FM_CAP_MAX];
  float y0, y1, ar, ag, ab, xs[FM_CAP_MAX + 1];
  int foco = fcZona == 5 && !camada;
  char b[96];
  const FmCredito *cur = &d->c[fcAtual];
  for (int i = 0; i < d->n; i++) {
    if (d->c[i].ruido || d->c[i].ano <= 0) continue;
    if (!a0 || d->c[i].ano < a0) a0 = d->c[i].ano;
    if (d->c[i].ano > a1) a1 = d->c[i].ano;
  }
  if (!a0) return;
  y0 = (float)a0; y1 = (float)a1 + 1.0f;
  ajustes_acento(&ar, &ag, &ab);
  if (cur->ano > 0) ci = fcCapDe(caps, nc, cur->ano);
  // O titulo marco de cada capitulo (o traco alto).
  for (int i = 0; i < nc; i++) {
    marco[i] = -1;
    for (int j = 0; j < nm; j++) if (m[j].tipo == caps[i].tipo && m[j].ano == caps[i].de) marco[i] = m[j].idx;
  }
  // «Capítulo · você viu X de Y» (titulos da sequencia no capitulo).
  if (ci >= 0) {
    int v = 0, t = 0;
    float w;
    for (int k = 0; k < fcNo; k++) {
      const FmCredito *c = &d->c[fcOrd[k]];
      if (c->ano < caps[ci].de || c->ano > caps[ci].ate) continue;
      t++; v += d->st[fcOrd[k]].estado == FM_VISTO;
    }
    snprintf(b, sizeof b, i18n("%s · você viu %d de %d"), i18n(fm_capitulo_nome(caps[ci].tipo)), v, t);
    w = fcLarg(TXT_CB_22B, b);
    if (w > 700.0f) w = 700.0f;
    fcTextoCorta(TXT_CB_22B, b, NV_C_GLASS_FG, FC_FIM - w, FC_RG_Y + 9.0f, 700.0f, a);
  }
  // Trechos.
  for (int i = 0; i < nc; i++) {
    float x0 = fcReguaX((float)caps[i].de, y0, y1) + (i ? 3.0f : 0.0f);
    float x1 = fcReguaX((float)caps[i].ate + 1.0f, y0, y1) - (i < nc - 1 ? 3.0f : 0.0f);
    unsigned cor = i == ci ? (foco ? NV_C_GLASS_FG : NV_C_GLASS_FG_88) : NV_C_GLASS_FG_32;
    xs[i] = x0;
    if (x1 > x0) gfx_cor((GfxRect){ x0, FC_RG_Y + 94.0f, x1 - x0, 8.0f }, 0.5f, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
  }
  if (!nc) gfx_cor((GfxRect){ 120.0f, FC_RG_Y + 94.0f, FC_FIM - 120.0f, 8.0f }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG_32), GFX_TOK_A(NV_C_GLASS_FG_32) * a);
  // Tracos: 6x18 em y 70; o marco 6x30 em y 58.
  for (int k = 0; k < fcNo; k++) {
    const FmCredito *c = &d->c[fcOrd[k]];
    const FmEstado *s = &d->st[fcOrd[k]];
    float v = fcDataNum(c), x, h = 18.0f;
    if (v <= 0) continue;
    x = fcReguaX(v, y0, y1);
    for (int i = 0; i < nc; i++) if (marco[i] == fcOrd[k]) h = 30.0f;
    if (c->proximo || s->estado == FM_EM_BREVE) {
      gfx_cor((GfxRect){ x - 3.0f, FC_RG_Y + 82.0f, 6.0f, 6.0f }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG_32), GFX_TOK_A(NV_C_GLASS_FG_32) * a);
    } else {
      GfxRect r = { x - 3.0f, FC_RG_Y + 88.0f - h, 6.0f, h };
      if (s->estado == FM_ANDA) gfx_cor(r, 3.0f / h, ar, ag, ab, a);
      else {
        unsigned cor = s->estado == FM_VISTO ? NV_C_GLASS_FG : NV_C_GLASS_FG_32;
        gfx_cor(r, 3.0f / h, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
      }
    }
  }
  { float v = fcDataNum(cur), alvo = v > 0 ? fcReguaX(v, y0, y1) : FC_FIM;
    if (!fcBotPronto || anim_politica_reduzida) { fcBotX = alvo; fcBotV = 0; fcBotPronto = 1; }
    fcBotX = anim_mola2(&fcBotV, fcBotX, alvo, fcDt, NV_MOTION_GLIDE_W);
    gfx_cor((GfxRect){ fcBotX - 12.0f, FC_RG_Y + 86.0f, 24.0f, 24.0f }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), a); }
  // Rotulos sob os trechos: «ano · marco» a partir do trecho; estreito demais,
  // alinha pelo fim (16 antes do trecho seguinte); encostando no anterior, so
  // o ano; nem o ano cabe, some. O ultimo ano da carreira fecha em x 1800.
  { float fimAno = FC_FIM, prev = -1e9f, ly = FC_RG_Y + 112.0f;
    char ult[16];
    int temUlt = nc > 0 && a1 != caps[nc - 1].de;
    snprintf(ult, sizeof ult, "%d", a1);
    if (temUlt) fimAno = FC_FIM - fcLarg(TXT_CB_22B, ult);
    for (int i = 0; i < nc; i++) {
      char ano[16];
      const char *nome = fcMarcoCurto(caps[i].tipo);
      float lim = (i + 1 < nc ? xs[i + 1] : fimAno + (temUlt ? 0.0f : 16.0f)) - 16.0f, w, x;
      snprintf(ano, sizeof ano, "%d", caps[i].de);
      if (nome[0]) snprintf(b, sizeof b, "%s · %s", ano, i18n(nome)); else snprintf(b, sizeof b, "%s", ano);
      w = fcLarg(TXT_CB_22B, b); x = xs[i];
      if (x + w > lim) x = lim - w;
      if ((x < prev + 16.0f || x < 120.0f) && nome[0]) {
        snprintf(b, sizeof b, "%s", ano);
        w = fcLarg(TXT_CB_22B, b); x = xs[i];
        if (x + w > lim) x = lim - w;
      }
      if (x < prev + 16.0f || x < 120.0f) continue;
      fcTexto(TXT_CB_22B, b, i == ci && foco ? NV_C_GLASS_FG : NV_C_GLASS_FG_62, x, ly, a);
      prev = x + w;
    }
    if (temUlt && fimAno >= prev + 16.0f) fcTexto(TXT_CB_22B, ult, NV_C_GLASS_FG_62, fimAno, ly, a);
  }
}

// ---- Filmografia (CF-07..09, CS-02..04) -------------------------------------
static float fcCascata(int k) {
  if (anim_politica_reduzida) return fcRampa(fcAbaT, 0.0f, NV_MOTION_FADE_REDUCED_MS / 1000.0f);
  return anim_atraso(fcAbaT - 0.18f, k, NV_MOTION_STAGGER_MS, 400.0f);
}
static void fcGrade(const FdFicha *d, float a) {
  static const char *const ORD[] = { "Mais recentes", "Mais antigos", "Mais votados" };
  static const char *const TIPO[] = { "Todos", "Filmes", "Séries" };
  static const char *const PAP[] = { "Todas", "Atuação", "Direção", "Roteiro", "Voz" };
  static const char *const ST[] = { "Todos", "Vistos", "Não vistos" };
  static const char *const ROT[] = { "Ordem", "Tipo", "Papel", "Status", "Participações" };
  static const char *const ICO[] = { "aj_arrow-up-down", "aj_clapperboard", "aj_drama", "aj_eye", "aj_users" };
  char par[48], b[200];
  int nr = 0, core = 0, breve = 0;
  float x = 120.0f, ar, ag, ab;
  const char *val[5];
  FmResumo r;
  ajustes_acento(&ar, &ag, &ab);
  for (int i = 0; i < d->n; i++) {
    if (d->c[i].ruido) { nr++; continue; }
    core++; breve += d->c[i].proximo != 0;
  }
  snprintf(par, sizeof par, i18n(ruido ? "Visíveis · %d" : "Ocultas · %d"), nr);
  val[0] = i18n(ORD[filtro.ordem]); val[1] = i18n(TIPO[filtro.tipo]); val[2] = i18n(PAP[filtro.papel]);
  val[3] = i18n(ST[filtro.status]); val[4] = par;
  for (int i = 0; i < 5; i++) {
    const char *rot = i18n(ROT[i]);
    float lw = fcLarg(TXT_CB_24M, rot), vw = fcLarg(TXT_CB_24B, val[i]);
    float w = 24.0f + 32.0f + 12.0f + lw + 12.0f + vw + 24.0f, k = 1.0f;
    int foco = fcZona == 1 && fcCol == i && !camada;
    if (i == fcFiltroUlt) k = anim_politica_reduzida ? fcRampa(fcFiltroT, 0, NV_MOTION_FADE_REDUCED_MS / 1000.0f)
                                                      : fcRampa(fcFiltroT, 0.0f, NV_MOTION_EXIT_MS / 1000.0f);
    { float es = foco ? 1.0f - (1.0f - NV_MOTION_SHEET_SCALE) * fcFiltroAfunda : 1.0f;   // OK: afunda (M-15)
      fcCapsula((GfxRect){ x + w * (1.0f - es) * 0.5f, 132.0f + 32.0f * (1.0f - es), w * es, 64.0f * es },
                foco ? NV_C_GLASS_SEG_ON : NV_C_GLASS_CHIP, a); }
    fcIcone(ICO[i], x + 24.0f, 148.0f, 32.0f, NV_C_GLASS_FG_88, a);
    fcTexto(TXT_CB_24M, rot, NV_C_GLASS_FG_62, x + 68.0f, 147.0f, a);
    fcTexto(TXT_CB_24B, val[i], NV_C_GLASS_FG, x + 80.0f + lw, 147.0f, a * k);
    x += w + 12.0f;
  }
  fm_resumo(d->c, d->st, d->n, &r);
  { static const char *const PR[3] = { "Atuação", "Direção", "Roteiro" };
    x = 120.0f;
    snprintf(b, sizeof b, i18n("Você já viu %d de %d"), r.visto, r.total);
    x += fcTexto(TXT_CB_24M, b, NV_C_GLASS_FG_62, x, 216.0f, a);
    for (int i = 0; i < 3; i++) {
      if (!r.papelTotal[i]) continue;
      x += fcSep(TXT_CB_24M, x, 216.0f, a);
      snprintf(b, sizeof b, "%s %d/%d", i18n(PR[i]), r.papelVisto[i], r.papelTotal[i]);
      x += fcTexto(TXT_CB_24M, b, NV_C_GLASS_FG_62, x, 216.0f, a);
    }
    snprintf(b, sizeof b, i18n("%d títulos"), core);
    if (breve) { char t[48]; snprintf(t, sizeof t, i18n("%d em breve"), breve);
      snprintf(b + strlen(b), sizeof b - strlen(b), "   ·   %s", t); }
    fcTexto(TXT_CB_24M, b, NV_C_GLASS_FG_88, FC_FIM - fcLarg(TXT_CB_24M, b), 216.0f, a); }
  if (!ni) {
    fcTexto(TXT_CB_24M, i18n("Nenhum título com esses filtros. Mude um filtro acima."), NV_C_GLASS_FG_62, 120.0f, 300.0f, a);
    return;
  }
  gfx_recorte(0, 262.0f, NV_TELA_W, NV_TELA_H - 262.0f);
  for (int i = 0; i < ni; i++) {
    int idx = indices[i], lin = i / FC_GR_COLS, cl = i % FC_GR_COLS;
    const FmCredito *c = &d->c[idx];
    const FmEstado *s = &d->st[idx];
    float y = FC_GR_Y + (float)lin * FC_GR_PASSO_Y - fcRolar, e, f = fcFocoGr[i], sc, h;
    GfxRect rr, g;
    char p[120], per[FM_PAP];
    if (y > NV_TELA_H) break;
    if (y + FC_GR_PASSO_Y < 262.0f) continue;
    e = fcCascata(lin * FC_GR_COLS + cl - (int)(fcRolar / FC_GR_PASSO_Y) * FC_GR_COLS);
    if (e <= 0.002f) continue;
    rr = (GfxRect){ 120.0f + FC_GR_PASSO_X * (float)cl, y + (1.0f - e) * NV_MOTION_ENTER_DY, FC_GR_W, FC_GR_H };
    sc = 1.0f + (NV_FOCUS_SCALE - 1.0f) * f;
    g = (GfxRect){ rr.x - rr.w * (sc - 1) * 0.5f, rr.y - rr.h * (sc - 1) * 0.5f, rr.w * sc, rr.h * sc };
    if (f > 0.01f) gfx_vidro_elevacao(g, f, a * e);
    fcCartaz(c, g, "w342", a * e);
    if (c->proximo || s->estado == FM_EM_BREVE) {
      const char *eb = i18n("Em breve");
      GfxRect pl = { g.x + 12.0f, g.y + 12.0f, fcLarg(TXT_CB_22B, eb) + 32.0f, 46.0f };
      fcCapsula(pl, NV_C_GLASS_MODAL, a * e);
      fcTexto(TXT_CB_22B, eb, NV_C_GLASS_FG, pl.x + 16.0f, pl.y + 9.0f, a * e);
    }
    if (s->estado == FM_VISTO) badges_check_cartao(g, 0, a * e);
    else if (s->estado == FM_ANDA) {
      float v = c->tv && c->eps ? (float)s->epsVistos / (float)c->eps : (float)s->pct / 100.0f;
      GfxRect tr = { g.x + 12.0f, g.y + g.h - 16.0f, g.w - 24.0f, 5.0f };
      gfx_cor(tr, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG_32), GFX_TOK_A(NV_C_GLASS_FG_32) * a * e);
      tr.w *= anim_clamp(v, 0, 1); if (tr.w > 0.5f) gfx_cor(tr, 0.5f, ar, ag, ab, a * e);
    }
    fm_rotulo(c, p, sizeof p, i18n);
    fcTextoCorta(TXT_CB_22M, p, NV_C_GLASS_FG_88, rr.x, rr.y + FC_GR_H + 16.0f, FC_GR_W, a * e);
    h = txt_bloco_corta_bruto(TXT_CB_24X, c->titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), rr.x, rr.y + FC_GR_H + 46.0f,
                              FC_GR_W, 31.0f, a * e, 2);
    fm_personagem(c, per, sizeof per);
    if (c->ano > 0 && per[0]) snprintf(b, sizeof b, "%d   ·   %s", c->ano, per);
    else if (c->ano > 0) snprintf(b, sizeof b, "%d", c->ano);
    else snprintf(b, sizeof b, "%s", per);
    txt_bloco_corta_bruto(TXT_CB_22M, b, GFX_TOK_BYTES(NV_C_GLASS_FG_62), rr.x, rr.y + FC_GR_H + 50.0f + h,
                          FC_GR_W, 28.0f, a * e * GFX_TOK_A(NV_C_GLASS_FG_62), 2);
  }
  gfx_sem_recorte();
}

// ---- Sobre (CF-10, CS-05) ---------------------------------------------------
// No estilo do Sobre do detalhe (cbSobreLinha): icone e rotulo em FG_62
// 28/500, valor em FG 28/600 numa coluna alinhada (decisao do dono 17/12:
// antes era tudo «Rotulo: valor» na mesma cor e peso).
static const char *const FC_FATO_ROT[] = { "Nascimento", "Naturalidade", "Outros nomes", "Mais votados" };
static float fcFatoValX(void) {
  float w = 0.0f;
  for (int i = 0; i < 4; i++) { float l = fcLarg(TXT_CB_24M, i18n(FC_FATO_ROT[i])); if (l > w) w = l; }
  return 626.0f + w + 28.0f;
}
static float fcLinhaIcone(const char *ico, int rot, const char *s, float y, float a) {
  float h, vx = fcFatoValX();
  if (!s || !s[0]) return y;
  fcIcone(ico, 578.0f, y + 2.0f, 30.0f, NV_C_GLASS_FG_62, a);
  fcTexto(TXT_CB_24M, i18n(FC_FATO_ROT[rot]), NV_C_GLASS_FG_62, 626.0f, y, a);
  h = txt_bloco_corta_bruto(TXT_CB_24B, s, GFX_TOK_BYTES(NV_C_GLASS_FG), vx, y, 1280.0f - vx, 36.0f, a, 2);
  return y + (h > 36.0f ? h : 36.0f) + 14.0f;
}
static float fcKicker(const char *s1, const char *s2, float x, float y, float a) {
  x += fcTexto(TXT_CB_22M, s1, NV_C_GLASS_FG_62, x, y, a);
  if (s2) { x += fcSep(TXT_CB_22M, x, y, a); fcTexto(TXT_CB_22M, s2, NV_C_GLASS_FG_62, x, y, a); }
  return y + 46.0f;
}
static void fcSobre(const FdFicha *d, float a) {
  float e0 = fcCascata(0), e1 = fcCascata(1), e2 = fcCascata(2), y, dy = NV_MOTION_ENTER_DY;
  char s[320], t[160];
  // Retrato 400x600.
  { const char *f = pessoa_foto();
    GfxRect r = { 120.0f, 140.0f + (1.0f - e0) * dy, 400.0f, 600.0f };
    GLuint tx = f[0] ? tex_obter_larg(fcUrlTam(f, "h632"), 400) : 0;
    if (tx) {
      gfx_tex_aspect_atual = tex_aspecto(fcUrlTam(f, "h632"));
      gfx_rect(r, tx, GFX_CARD, 0, 0, 0, ajustes_raio_poster_px() / r.h, 0, 0, 0, a * e0);
      gfx_tex_aspect_atual = 0.0f;
    } else gfx_cor(r, ajustes_raio_poster_px() / r.h, GFX_TOK_RGB(NV_C_GLASS_SOLID), a * e0);
  }
  // Biografia, o botao e as linhas.
  { float aa = a * e1;
    char *bio = pessoa_bio();
    const char *txt = bio && bio[0] ? bio : i18n("O TMDB ainda não tem biografia.");
    y = fcKicker(i18n("Biografia"), "TMDB", FC_TXT_X, 140.0f + (1.0f - e1) * dy, aa);
    y += txt_bloco_corta_bruto(TXT_CB_28R, txt, GFX_TOK_BYTES(NV_C_GLASS_FG), FC_TXT_X, y, 660.0f, 45.0f, aa, 9);
    free(bio);
    if (pessoa_bio_ingles())
      y += 8.0f + txt_bloco(TXT_CB_22M, "Sem biografia em português no TMDB; esta é a versão em inglês.",
                            GFX_TOK_BYTES(NV_C_GLASS_FG_62), FC_TXT_X, y + 8.0f, 660.0f, 30.0f,
                            aa * GFX_TOK_A(NV_C_GLASS_FG_62), 2);
    y += 24.0f;
    fcAcaoBotao(FC_TXT_X, y, "aj_book-open", i18n("Ler biografia completa"), NULL, fcZona == 1 && !camada, aa);
    y += 64.0f + 28.0f;
    s[0] = 0;
    if (pessoa_nascimento()[0]) {
      int ya = 0, m = 0, dd = 0, ey, em, ed;
      char nasc[80];
      time_t now = time(NULL);
      struct tm hoje;
      localtime_r(&now, &hoje);
      ey = hoje.tm_year + 1900; em = hoje.tm_mon + 1; ed = hoje.tm_mday;
      if (pessoa_morte()[0]) sscanf(pessoa_morte(), "%d-%d-%d", &ey, &em, &ed);
      desc_data_extenso(pessoa_nascimento(), nasc, sizeof nasc);
      if (sscanf(pessoa_nascimento(), "%d-%d-%d", &ya, &m, &dd) == 3)
        snprintf(s, sizeof s, i18n("%s · %d anos"), nasc, ey - ya - (em < m || (em == m && ed < dd)));
      else snprintf(s, sizeof s, "%s", nasc);
      if (pessoa_morte()[0]) { desc_data_extenso(pessoa_morte(), t, sizeof t); snprintf(s + strlen(s), sizeof s - strlen(s), " – %s", t); }
    }
    y = fcLinhaIcone("aj_cake", 0, s, y, aa);
    y = fcLinhaIcone("aj_map-pin", 1, pessoa_lugar(), y, aa);
    if (pessoa_outros()[0]) y = fcLinhaIcone("aj_id-card", 2, pessoa_outros(), y, aa);
    // «Mais votados: a · b» (a mesma fonte da linha da ficha 2.1).
    { int top[2] = { -1, -1 };
      for (int i = 0; i < d->n; i++) {
        if (d->c[i].ruido) continue;
        if (top[0] < 0 || d->c[i].votos > d->c[top[0]].votos) { top[1] = top[0]; top[0] = i; }
        else if (top[1] < 0 || d->c[i].votos > d->c[top[1]].votos) top[1] = i;
      }
      if (top[0] >= 0) {
        snprintf(s, sizeof s, "%s%s%s", d->c[top[0]].titulo, top[1] >= 0 ? " · " : "",
                 top[1] >= 0 ? d->c[top[1]].titulo : "");
        y = fcLinhaIcone("aj_chart-column", 3, s, y, aa);
      } }
  }
  // Coluna da direita: parcerias, premios, familia. Bloco sem dado some.
  { FcPar par[7];
    int np = fcParcerias(d, par, 7), blocos = 0;
    float aa = a * e2;
    y = 140.0f + (1.0f - e2) * dy;
    if (np) {
      y = fcKicker(i18n("Parcerias frequentes"), NULL, FC_FILA_X, y, aa);
      for (int i = 0; i < np; i++) {
        snprintf(t, sizeof t, i18n("%d títulos"), par[i].n);
        fcTexto(TXT_CB_24M, t, NV_C_GLASS_FG_62, FC_FIM - fcLarg(TXT_CB_24M, t), y, aa);
        fcTextoCorta(TXT_CB_24B, par[i].nome, NV_C_GLASS_FG, FC_FILA_X, y, 380.0f, aa);
        y += 48.0f;
      }
      blocos++;
    }
    if (d->np) {
      if (blocos) { y += 14.0f; gfx_cor((GfxRect){ FC_FILA_X, y, FC_FIM - FC_FILA_X, 2.0f }, 0, GFX_TOK_RGB(NV_C_GLASS_DIVIDER), GFX_TOK_A(NV_C_GLASS_DIVIDER) * aa); y += 34.0f; }
      y = fcKicker(i18n("Prêmios"), "Wikidata", FC_FILA_X, y, aa);
      for (int i = 0; i < d->np && y < 840.0f; i++) {
        float x = FC_FILA_X;
        y += txt_bloco_corta_bruto(TXT_CB_24B, d->premios[i].nome, GFX_TOK_BYTES(NV_C_GLASS_FG), FC_FILA_X, y, FC_FIM - FC_FILA_X, 35.0f, aa, 2) + 2.0f;
        if (d->premios[i].ano) { snprintf(t, sizeof t, "%d", d->premios[i].ano); x += fcTexto(TXT_CB_24M, t, NV_C_GLASS_FG_62, x, y, aa); }
        if (d->premios[i].rel[0]) { if (x > FC_FILA_X) x += fcSep(TXT_CB_24M, x, y, aa);
          fcTextoCorta(TXT_CB_24M, d->premios[i].rel, NV_C_GLASS_FG_62, x, y, FC_FIM - x, aa); }
        y += 50.0f;
      }
      blocos++;
    }
    if (d->nf && y < 900.0f) {
      if (blocos) { y += 14.0f; gfx_cor((GfxRect){ FC_FILA_X, y, FC_FIM - FC_FILA_X, 2.0f }, 0, GFX_TOK_RGB(NV_C_GLASS_DIVIDER), GFX_TOK_A(NV_C_GLASS_DIVIDER) * aa); y += 34.0f; }
      y = fcKicker(i18n("Família"), "Wikidata", FC_FILA_X, y, aa);
      for (int i = 0; i < d->nf && y < 1000.0f; i++) {
        fcTexto(TXT_CB_24M, d->familia[i].rel, NV_C_GLASS_FG_62, FC_FIM - fcLarg(TXT_CB_24M, d->familia[i].rel), y, aa);
        fcTextoCorta(TXT_CB_24B, d->familia[i].nome, NV_C_GLASS_FG, FC_FILA_X, y, 330.0f, aa);
        y += 48.0f;
      }
    }
  }
}

// ---- Conquistas (CF-11, CS-06) ----------------------------------------------
static void fcConquistaDesc(const FdFicha *d, const FmConquista *q, char *dst, size_t n) {
  dst[0] = 0;
  if (strstr(q->chave, "/cinco")) {
    if (q->nivel) snprintf(dst, n, "%s", i18n("Cinco títulos do núcleo vistos."));
    else if (q->total - q->visto == 1) snprintf(dst, n, "%s", i18n("Falta 1 título do núcleo."));
    else snprintf(dst, n, i18n("Faltam %d títulos do núcleo."), q->total - q->visto);
  } else if (strstr(q->chave, "/ponta")) {
    int a = -1, z = -1;
    for (int i = 0; i < d->n; i++) {
      const FmCredito *c = &d->c[i];
      if (c->ruido || c->proximo || c->ano <= 0) continue;
      if (a < 0 || c->ano < d->c[a].ano) a = i;
      if (z < 0 || c->ano >= d->c[z].ano) z = i;
    }
    if (a < 0 || z < 0) return;
    { int va = fm_conta(&d->st[a]), vz = fm_conta(&d->st[z]);
      char sa[200], sz[200];
      snprintf(sa, sizeof sa, "%s (%d)", d->c[a].titulo, d->c[a].ano);
      snprintf(sz, sizeof sz, "%s (%d)", d->c[z].titulo, d->c[z].ano);
      if (va && vz) snprintf(dst, n, i18n("Viu a estreia e o último: %s e %s."), sa, sz);
      else if (vz) snprintf(dst, n, i18n("Visto: %s. Falta a estreia: %s."), sz, sa);
      else if (va) snprintf(dst, n, i18n("Visto: %s. Falta o último: %s."), sa, sz);
      else snprintf(dst, n, i18n("Faltam a estreia, %s, e o último, %s."), sa, sz); }
  }
}
static void fcConquistas(const FdFicha *d, float a) {
  FmConquista cq[FM_CQ_MAX];
  int n = fm_conquistas(d->pessoa, pessoa_nome(), d->c, d->st, d->n, cq), tr = -1, papel = FM_ATUA;
  float e0 = fcCascata(0), e1 = fcCascata(1), e2 = fcCascata(2), e3 = fcCascata(3), dy = NV_MOTION_ENTER_DY, y;
  char b[240], t[160];
  for (int i = 0; i < n; i++) if (cq[i].trilha && (tr < 0 || cq[i].total > cq[tr].total)) tr = i;
  if (tr >= 0 && strstr(cq[tr].nome, i18n("Direção")) && !strstr(cq[tr].nome, i18n("Atuação"))) papel = FM_DIR;
  if (tr >= 0) {
    const FmConquista *q = &cq[tr];
    float aa = a * e0, frac = q->total ? (float)q->visto / (float)q->total : 0.0f, x;
    int nv = q->nivel;
    y = 140.0f + (1.0f - e0) * dy;
    fcKicker(i18n("Trilha"), i18n(q->nome), 120.0f, y, aa);
    snprintf(b, sizeof b, i18n("%d de %d vistos"), q->visto, q->total);
    fcTexto(TXT_CB_64B, b, NV_C_GLASS_FG, 116.0f, y + 32.0f, aa);
    x = 120.0f; y += 128.0f;
    if (nv > 0) { snprintf(b, sizeof b, i18n("Nível %d"), nv); x += fcTexto(TXT_CB_24B, b, NV_C_GLASS_FG, x, y, aa); x += fcSep(TXT_CB_24B, x, y, aa); }
    x += fcTexto(TXT_CB_24B, i18n(fm_nivel_nome(nv)), NV_C_GLASS_FG, x, y, aa);
    if (nv < 4) {
      int falta = fm_precisa(nv + 1, q->total) - q->visto;
      if (falta == 1) snprintf(b, sizeof b, i18n("falta 1 título para %s"), i18n(fm_nivel_nome(nv + 1)));
      else snprintf(b, sizeof b, i18n("faltam %d títulos para %s"), falta, i18n(fm_nivel_nome(nv + 1)));
      x += fcSep(TXT_CB_24B, x, y, aa);
      fcTexto(TXT_CB_24B, b, NV_C_GLASS_FG, x, y, aa);
      snprintf(t, sizeof t, i18n("Depois de completa, o nível 5 é %s"), i18n(fm_nivel_nome(5)));
      fcTexto(TXT_CB_24M, t, NV_C_GLASS_FG_62, FC_FIM - fcLarg(TXT_CB_24M, t), y, aa);
    }
    // Regua dos niveis: enche ate os vistos (M-15).
    { float alvo = anim_politica_reduzida || fcAbaT > 0.24f ? frac : 0.0f, xs[5], ws[5], lx[5];
      float w = FC_FIM - 120.0f, aa1 = a * e1;
      fcTrilha = anim_politica_reduzida ? alvo : anim_mola2(&fcTrilhaV, fcTrilha, alvo, fcDt, NV_MOTION_GLIDE_W);
      gfx_cor((GfxRect){ 120.0f, 359.0f, w, 6.0f }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG_32), GFX_TOK_A(NV_C_GLASS_FG_32) * aa1);
      if (fcTrilha > 0.001f) gfx_cor((GfxRect){ 120.0f, 359.0f, w * fcTrilha, 6.0f }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), aa1);
      for (int lv = 1; lv <= 4; lv++) {
        float p = q->total ? (float)fm_precisa(lv, q->total) / (float)q->total : 0.0f;
        unsigned cor = nv >= lv ? NV_C_GLASS_FG : NV_C_GLASS_FG_62;
        xs[lv] = 120.0f + w * p;
        gfx_cor((GfxRect){ xs[lv] - 2.0f, 349.0f, 4.0f, 26.0f }, 0.5f, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * aa1);
        ws[lv] = fcLarg(TXT_CB_24B, i18n(fm_nivel_nome(lv)));
      }
      gfx_cor((GfxRect){ 120.0f + w * fcTrilha - 12.0f, 350.0f, 24.0f, 24.0f }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), aa1);
      // Rotulos: a partir do traco; quem encostaria no seguinte alinha pelo fim.
      lx[4] = FC_FIM - ws[4];
      for (int lv = 3; lv >= 1; lv--) {
        lx[lv] = xs[lv] - 2.0f;
        if (lx[lv] + ws[lv] + 40.0f > lx[lv + 1]) lx[lv] = xs[lv] + 3.0f - ws[lv];
      }
      for (int lv = 1; lv <= 4; lv++) {
        int prec = fm_precisa(lv, q->total);
        unsigned cor = nv >= lv ? NV_C_GLASS_FG : NV_C_GLASS_FG_88;
        if (lv > 1 && lx[lv] < lx[lv - 1] + ws[lv - 1] + 24.0f) continue;   // regua curta: os dois no mesmo lugar
        fcTexto(TXT_CB_24B, i18n(fm_nivel_nome(lv)), cor, lx[lv], 398.0f, aa1);
        snprintf(b, sizeof b, i18n(prec == 1 ? "%d título" : "%d títulos"), prec);
        if (nv >= lv) snprintf(b + strlen(b), sizeof b - strlen(b), "   ·   %s", i18n("alcançado"));
        else if (lv == nv + 1) { snprintf(t, sizeof t, i18n("faltam %d"), prec - q->visto); snprintf(b + strlen(b), sizeof b - strlen(b), "   ·   %s", t); }
        if (lv == 4 || lx[lv] + ws[lv] <= xs[lv] + 4.0f) fcTexto(TXT_CB_22M, b, NV_C_GLASS_FG_62, lx[lv] + ws[lv] - fcLarg(TXT_CB_22M, b), 432.0f, aa1);
        else fcTexto(TXT_CB_22M, b, NV_C_GLASS_FG_62, lx[lv], 432.0f, aa1);
      }
    }
    // Proximo a ver.
    { int motivo, nivel, nx = fm_proximo(d->c, d->st, d->n, papel, cq, n, &motivo, &nivel);
      float aa2 = a * e2, yy = 560.0f + (1.0f - e2) * dy;
      fcKicker(i18n("Próximo a ver"), NULL, 120.0f, yy, aa2);
      if (nx >= 0) {
        const FmCredito *c = &d->c[nx];
        const FmEstado *s = &d->st[nx];
        char a1[80], a2[80], p[120], per[FM_PAP];
        GfxRect r = { 120.0f, yy + 44.0f, 180.0f, 270.0f };
        float ar, ag, ab;
        ajustes_acento(&ar, &ag, &ab);
        fcCartaz(c, r, "w342", aa2);
        if (s->estado == FM_ANDA) {
          float v = c->tv && c->eps ? (float)s->epsVistos / (float)c->eps : (float)s->pct / 100.0f;
          GfxRect tb = { r.x + 14.0f, r.y + r.h - 18.0f, r.w - 28.0f, 5.0f };
          gfx_cor(tb, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG_32), GFX_TOK_A(NV_C_GLASS_FG_32) * aa2);
          tb.w *= anim_clamp(v, 0, 1); if (tb.w > 0.5f) gfx_cor(tb, 0.5f, ar, ag, ab, aa2);
        }
        txt_cabe_bruta(TXT_CB_32B, c->titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 328.0f, yy + 50.0f, 460.0f, 0.75f, aa2);
        fm_rotulo(c, p, sizeof p, i18n);
        fm_personagem(c, per, sizeof per);
        { float x = 328.0f;
          x += fcTexto(TXT_CB_24B, p, NV_C_GLASS_FG_88, x, yy + 106.0f, aa2);
          if (per[0] && (c->papeis & FM_ATUA)) { snprintf(b, sizeof b, i18n("como %s"), per); x += fcSep(TXT_CB_24B, x, yy + 106.0f, aa2);
            fcTextoCorta(TXT_CB_24B, b, NV_C_GLASS_FG_88, x, yy + 106.0f, 788.0f - x, aa2); } }
        if (fcAndamento(c, s, a1, sizeof a1, a2, sizeof a2)) fcTextoCorta(TXT_CB_24M, a1, NV_C_GLASS_FG_62, 328.0f, yy + 146.0f, 460.0f, aa2);
        if (s->estado != FM_VISTO && (c->papeis & papel)) {
          snprintf(b, sizeof b, i18n("Ao terminar: %d de %d na trilha"), q->visto + 1, q->total);
          fcTextoCorta(TXT_CB_24M, b, NV_C_GLASS_FG_62, 328.0f, yy + 185.0f, 460.0f, aa2);
        }
        fcAcaoBotao(328.0f, yy + 243.0f, "aj_play", i18n(fcRotuloAcao(s)), NULL, fcZona == 1 && !camada, aa2);
      } else
        txt_bloco(TXT_CB_24M, "Você já viu todos os títulos desta trilha.", GFX_TOK_BYTES(NV_C_GLASS_FG_88),
                  120.0f, yy + 50.0f, 640.0f, 35.0f, aa2 * GFX_TOK_A(NV_C_GLASS_FG_88), 3);
    }
  }
  // Outras conquistas.
  { float aa = a * e2, yy = 560.0f + (1.0f - e2) * dy;
    int outras = 0;
    for (int i = 0; i < n; i++) outras += !cq[i].trilha;
    if (outras) {
      yy = fcKicker(i18n("Outras conquistas"), NULL, 840.0f, yy, aa);
      for (int i = 0; i < n; i++) {
        const FmConquista *q = &cq[i];
        float h;
        if (q->trilha) continue;
        fcIcone(q->nivel ? "aj_circle-check" : "aj_circle", 840.0f, yy + 2.0f, 34.0f, NV_C_GLASS_FG, aa);
        fcTextoCorta(TXT_CB_24B, q->nome, NV_C_GLASS_FG, 892.0f, yy, 340.0f, aa);
        snprintf(b, sizeof b, "%s", "");
        { float x = 892.0f;
          snprintf(t, sizeof t, i18n("%d de %d"), q->visto, q->total);
          x += fcTexto(TXT_CB_24M, t, NV_C_GLASS_FG_88, x, yy + 35.0f, aa);
          if (q->nivel) { x += fcSep(TXT_CB_24M, x, yy + 35.0f, aa); fcTexto(TXT_CB_24M, i18n("concluída"), NV_C_GLASS_FG_88, x, yy + 35.0f, aa); } }
        fcConquistaDesc(d, q, b, sizeof b);
        h = b[0] ? txt_bloco_bruto(TXT_CB_22M, b, GFX_TOK_BYTES(NV_C_GLASS_FG_62), 892.0f, yy + 74.0f, 340.0f, 29.0f,
                                   aa * GFX_TOK_A(NV_C_GLASS_FG_62), 4) : 0.0f;
        yy += 74.0f + h + 34.0f;
      }
    }
  }
  // Como conta.
  { static const char *const P[4] = {
      "Vale o histórico do Nuvio, do Trakt e do Simkl.",
      "Já vi manual só conta se você passou nas perguntas.",
      "Série conta quando você viu todos os episódios em que a pessoa aparece.",
      "Em ordem pede datas reais. Participações e lançamentos futuros ficam fora." };
    float aa = a * e3, yy = 560.0f + (1.0f - e3) * dy;
    yy = fcKicker(i18n("Como conta"), NULL, FC_FILA_X, yy, aa);
    for (int i = 0; i < 4; i++)
      yy += txt_bloco(TXT_CB_24M, P[i], GFX_TOK_BYTES(NV_C_GLASS_FG_88), FC_FILA_X, yy, FC_FIM - FC_FILA_X, 35.0f,
                      aa * GFX_TOK_A(NV_C_GLASS_FG_88), 3) + 18.0f;
  }
}

// ---- teclas -------------------------------------------------------------------
static int fcEvento(const SDL_Event *e) {
  const FdFicha *d = fd_ficha();
  SDL_Keycode k;
  int ok, pos;
  if (e->type != SDL_KEYDOWN) return 0;
  if (conquistas_aviso_evento(e)) return 0;
  k = e->key.keysym.sym;
  if (nv_tecla_voltar(e)) { if (!e->key.repeat) saindo = 1; return 0; }
  ok = k == SDLK_RETURN || k == SDLK_KP_ENTER;
  if (ok && e->key.repeat) return 0;
  if (!d->pronto) return 0;
  preparar();
  // Cabecalho: Seguir e Cacar (atualizacao R). ← → entre os dois, ↓ volta as abas.
  if (fcZona == 4) {
    if (k == SDLK_LEFT) { if (fcHdr > 0) fcHdr--; else fcBater(-1); }
    else if (k == SDLK_RIGHT) { if (fcHdr < 1) fcHdr++; else fcBater(1); }
    else if (k == SDLK_DOWN) fcZona = 0;
    else if (ok) { if (fcHdr == 0) fd_seguir(); else fcCacar(d); }
    return 0;
  }
  if (fcZona == 0) {
    if (k == SDLK_UP) { fcZona = 4; fcHdr = 0; return 0; }
    if (k == SDLK_LEFT || k == SDLK_RIGHT) {
      int nova = aba + (k == SDLK_RIGHT ? 1 : -1);
      if (nova < 0 || nova > 3) fcBater(k == SDLK_RIGHT ? 1 : -1);
      else { fcAbaAnt = aba; fcTrocarAba(nova); }
    } else if (k == SDLK_DOWN || ok) { fcZona = 1; fcCol = aba == 1 ? fcColChip : 0; fcAcao = 0; }
    return 0;
  }
  // Sobre e Conquistas: um foco so; ← → trocam de aba.
  if (aba >= 2) {
    if (k == SDLK_UP) fcZona = 0;
    else if (k == SDLK_LEFT || k == SDLK_RIGHT) {
      int nova = aba + (k == SDLK_RIGHT ? 1 : -1);
      if (nova > 3) fcBater(1); else { fcAbaAnt = aba; fcTrocarAba(nova); }
    } else if (ok && aba == 2) { camada = 5; bioPagina = 0; }
    else if (ok && aba == 3) {
      FmConquista cq[FM_CQ_MAX];
      int motivo, nivel, n = fm_conquistas(d->pessoa, pessoa_nome(), d->c, d->st, d->n, cq), tr = -1, papel = FM_ATUA, nx;
      for (int i = 0; i < n; i++) if (cq[i].trilha && (tr < 0 || cq[i].total > cq[tr].total)) tr = i;
      if (tr >= 0 && strstr(cq[tr].nome, "Direção") && !strstr(cq[tr].nome, "Atuação")) papel = FM_DIR;
      nx = fm_proximo(d->c, d->st, d->n, papel, cq, n, &motivo, &nivel);
      if (nx >= 0) pedido = nx;
    }
    return 0;
  }
  if (aba == 1) {
    if (fcZona == 1) {
      if (k == SDLK_UP) fcZona = 0;
      else if (k == SDLK_LEFT) { if (fcCol > 0) fcCol--; else fcBater(-1); fcColChip = fcCol; }
      else if (k == SDLK_RIGHT) { if (fcCol < 4) fcCol++; else fcBater(1); fcColChip = fcCol; }
      else if (k == SDLK_DOWN) { if (ni) { fcColChip = fcCol; fcZona = 2; fcCol = 0; } }
      else if (ok) {
        if (fcCol < 4) fm_girar(&filtro, fcCol); else ruido = !ruido;
        fcFiltroUlt = fcCol; fcFiltroT = 0.0f; fcAbaT = 0.0f; fcRolar = 0; fcFiltroAfunda = 1.0f;
      }
    } else {
      int c = fcCol % FC_GR_COLS;
      if (k == SDLK_UP) { if (fcCol >= FC_GR_COLS) fcCol -= FC_GR_COLS; else { fcZona = 1; fcCol = fcColChip; } }
      else if (k == SDLK_DOWN) { if (fcCol + FC_GR_COLS < ni) fcCol += FC_GR_COLS; else if ((fcCol / FC_GR_COLS + 1) * FC_GR_COLS < ni) fcCol = ni - 1; else fcBater(0); }
      else if (k == SDLK_LEFT) { if (c > 0) fcCol--; else fcBater(-1); }
      else if (k == SDLK_RIGHT) { if (c < FC_GR_COLS - 1 && fcCol + 1 < ni) fcCol++; else fcBater(1); }
      else if (ok && fcCol < ni) folha(indices[fcCol]);
    }
    return 0;
  }
  // Historia.
  pos = fcPos(fcAtual);
  if (fcZona == 1) {
    if (k == SDLK_UP) fcZona = 0;
    else if (k == SDLK_DOWN) fcZona = 2;
    else if (k == SDLK_LEFT) {
      if (fcAcao > 0) fcAcao--;
      else if (pos > 0) fcTrocarTitulo(fcOrd[pos - 1], -1);
      else fcBater(-1);
    } else if (k == SDLK_RIGHT) {
      if (fcAcao < 1) fcAcao++;
      else if (pos >= 0 && pos + 1 < fcNo) fcTrocarTitulo(fcOrd[pos + 1], 1);
      else fcBater(1);
    } else if (ok) {
      if (fcAcao == 0 && fcAtual >= 0) pedido = fcAtual;
      else if (fcAcao == 1) {
        filtro.papel = fcPapel; fcAbaAnt = aba; fcTrocarAba(1);
        fcZona = 1; fcCol = fcColChip = 2;
      }
    }
  } else if (fcZona == 5) {
    // Regua: ← → trocam de capitulo (a fila acompanha); ↑ volta ao Papel.
    if (k == SDLK_UP) fcZona = 2;
    else if (k == SDLK_LEFT || k == SDLK_RIGHT) { int dir = k == SDLK_RIGHT ? 1 : -1; if (!fcCapPasso(d, dir)) fcBater(dir); }
  } else {
    if (k == SDLK_UP) fcZona = 1;
    else if (k == SDLK_DOWN) fcZona = 5;
    else if (k == SDLK_LEFT || k == SDLK_RIGHT) {
      int novo = fcPapel + (k == SDLK_RIGHT ? 1 : -1);
      if (novo < 0 || novo > 4) { fcBater(k == SDLK_RIGHT ? 1 : -1); return 0; }
      fcPapel = novo;
      fcMontar(d);
      // O titulo em foco fica se ainda passa no filtro; senao, o mais perto na data.
      if (fcPos(fcAtual) < 0 && fcNo) {
        float v = fcDataNum(&d->c[fcAtual]), melhor = 1e9f;
        int achou = fcOrd[0];
        for (int i = 0; i < fcNo; i++) {
          float dv = fabsf(fcDataNum(&d->c[fcOrd[i]]) - v);
          if (dv < melhor) { melhor = dv; achou = fcOrd[i]; }
        }
        fcTrocarTitulo(achou, k == SDLK_RIGHT ? 1 : -1);
      } else if (!fcNo) fcBater(k == SDLK_RIGHT ? 1 : -1);
    }
  }
  return 0;
}

// ---- desenho -------------------------------------------------------------------
static void fcAba(const FdFicha *d, int qual, float a) {
  if (a <= 0.002f) return;
  if (qual == 0) fcHistoria(d, a);
  else if (qual == 1) fcGrade(d, a);
  else if (qual == 2) fcSobre(d, a);
  else fcConquistas(d, a);
}
static void fcDesenhar(float a) {
  const FdFicha *d = fd_ficha();
  float dx = fcBorda.x;
  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, GFX_TOK_RGB(NV_C_GLASS_BG), a);
  if (d->pronto && aba == 0 && fcAtual >= 0) fcFundo(d, a);
  fcBarra(a);
  if (!d->pronto) {
    t21_estado((GfxRect){ 120.0f, 300.0f, 1680.0f, 430.0f }, d->erro ? T21_ERROR : T21_LOADING, "aj_user",
               i18n(d->erro ? "Serviço indisponível" : "Carregando…"), NULL, NULL, tempo, a);
    return;
  }
  if (dx != 0.0f) gfx_transformar(0, 0, 1, dx, 0);
  // A aba que sai some em $motion-exit-ms; a nova entra em cascata (M-15).
  if (fcAbaAnt >= 0 && fcAbaAnt != aba && fcAbaT * 1000.0f < (anim_politica_reduzida ? NV_MOTION_FADE_REDUCED_MS : NV_MOTION_EXIT_MS)) {
    int z = fcZona; fcZona = -1;
    fcAba(d, fcAbaAnt, a * (1.0f - fcAbaT * 1000.0f / (anim_politica_reduzida ? NV_MOTION_FADE_REDUCED_MS : NV_MOTION_EXIT_MS)));
    fcZona = z;
  }
  fcAba(d, aba, a);
  if (dx != 0.0f) gfx_sem_transformar();
}
