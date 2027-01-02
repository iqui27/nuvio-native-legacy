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
       CR_PLAYER, CR_FICHA, CR_REL, CR_TRSOM, CR_VERFILMO, CR_FAIXAS, CR_EPTOCAR, CR_VISAO };
static int   cbCorFx;                          // Musica: faixa em foco na lista
static int   cbZona = CR_UNICA;
static int   cbCorSel = -1, cbCorBot;          // Progresso: cena escolhida (-1 = onde parou) e botao
static float cbCorPos, cbCorPosV;              // Progresso: a fita
static int   cbCorReFoco, cbCorReAcao;         // resenha em foco e acao (Ler, Util, Escrever, Todas)
static float cbCorRePos, cbCorRePosV;
static int   cbCorColIni;                      // o foco da colecao ja foi para a parte atual
static float cbCorTrPos, cbCorTrPosV, cbCorEpPos, cbCorEpPosV, cbCorTpPos, cbCorTpPosV;
static int   cbCorTpFoco, cbCorFicha;

// Margens de 96 no mesmo pixel real. CR_XE/CR_XD prendem uma medida da prancha a
// margem esquerda ou direita, CR_TP ao topo (o titulo em 128); o pe usa CB_Y.
// CR_FOLGA: a altura que sobra entre os blocos do topo e do pe (0 a 100%).
#define CR_X    ANC(96.0f)
#define CR_DIR  (NV_TELA_W - ANC(96.0f))
#define CR_LARG (CR_DIR - CR_X)
#define CR_XE(v) ((v) + (CR_X - 96.0f))
#define CR_XD(v) ((v) + (CR_DIR - 1824.0f))
#define CR_TP(v) ((v) + (ANC(128.0f) - 128.0f))
#define CR_FOLGA (CB_Y(0.0f) - CR_TP(0.0f))
// Fileira que anda depois do item `n`: quantos passos a mais cabem na tela virtual.
static float cbCorCabe(float n, float larg, float passo) {
  return n + floorf((CR_LARG - larg) / passo) - floorf((1728.0f - larg) / passo);
}

static int cbCorrida(void) { return ajustes_pagina_corrida(); }

// ---- pecas ------------------------------------------------------------------
static void cbCorFundo(float a) {
  GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  if (a <= 0.002f) return;
  fundo_desenhar_modo(FUNDO_BORRADA, tela, 0.0f, arteDe(idx), a);
  gfx_cor(tela, 0.0f, GFX_TOK_RGB(NV_C_CORRIDA_C_050506), 0.62f * a);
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
  BtAntes ant = bt_ergue(r, raio, f, r.h > r.w ? MOVF_CARTAZ : MOVF_BOTAO, a);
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
static int crSerie, crPartes;    // filme sem capitulos: partes iguais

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
  crN = 0; crAtual = 0; crPartes = 0; crSerie = ehSerie();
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
    if (ncap < 2) {
      // Sem capitulos no aparelho: sete partes iguais, com os fundos do titulo.
      int min = filmeMinTotal(), nf = cbartes_n();
      if (min <= 0) return 0;
      crDur = min * 60.0; crPartes = 1;
      crPos = filmePosSeg(crDur, ci->restanteMin, ci->progresso);
      for (i = 0; i < 7; i++) {
        CrCena *c = &crCena[crN++];
        const char *u = nf > 0 ? cbartes_url(i % nf) : NULL;
        memset(c, 0, sizeof *c);
        c->ini = crDur * i / 7.0; c->fim = crDur * (i + 1) / 7.0;
        if (crPos >= c->ini) crAtual = i;
        snprintf(c->img, sizeof c->img, "%s", u ? u : arteDe(idx) ? arteDe(idx) : "");
      }
      for (i = 0; i < crN; i++)
        snprintf(crCena[i].nome, sizeof crCena[i].nome, i18n("Aos %d minutos"), (int)((i == crAtual ? crPos : crCena[i].ini) / 60.0 + 0.5));
      return crN;
    }
    crDur = dur;
    crPos = filmePosSeg(crDur, ci->restanteMin, ci->progresso);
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
    int temp, naTemp = 0, antes = 0, pular;
    cbProgDados(&p);
    if (p.atual < 0) return 0;
    temp = p.temp[p.atual];
    // A season longer than the list: the part around the current episode, or Play
    // here would go to the first one.
    for (i = 0; i < p.n; i++) if (p.temp[i] == temp) { naTemp++; antes += i < p.atual; }
    pular = antes - CR_CENAS_MAX / 2;
    if (pular > naTemp - CR_CENAS_MAX) pular = naTemp - CR_CENAS_MAX;
    for (i = 0; i < p.n && crN < CR_CENAS_MAX; i++) {
      const CatEp *e;
      CrCena *c;
      if (p.temp[i] != temp || pular-- > 0 || !(e = cat_episodio(idx, p.abs[i]))) continue;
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

// ---- resenhas em cartoes (Avaliacoes e Musica) -------------------------------
static int cbCorNRe(void) { int n = extras_n_comentarios(); return n > 24 ? 24 : n; }

// ---- Avaliacoes ----------------------------------------------------------------
static float cbCorReaX = 1824.0f;   // onde a fileira das reacoes comeca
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
  cbCorReaX = x;
  for (i = 0; i < DETHERO_NOTA_N; i++) {
    int marcado = i == DETHERO_NOTA_SINO ? agenda_lembrete(ci->imdb) : nota > 0 && dethero_nota_item(nota) == i;
    { static const char *const CHEIO[DETHERO_NOTA_N] = { "aj_heart-f", "aj_thumbs-up-f", "aj_thumbs-down-f", "aj_bell-f" };
      float f = foco_vivo(&dono, i, cbZona == CR_REACOES && cbReaFoco == i);
      cbCorBotao(x, CR_TP(126.0f), marcado ? CHEIO[i] : CB_REA_ICO[i], i18n(CB_REA_ROT[i]), f, a);
      if (marcado && f < 0.99f) {   // com o foco o botao ja e o acetinado do destaque
        const Acetinado *m = cbAcet();
        const float p[2] = { 0, 1 };
        float am = a * (1.0f - anim_clamp(f, 0.0f, 1.0f));
        unsigned c[2] = { cbRgb(m->cima, am), cbRgb(m->baixo, am) }, tinta = cbRgb(m->tinta, 1.0f);
        gfx_degrade((GfxRect){ x, CR_TP(126.0f), w[i], BT_FINO }, BT_FINO * 0.5f, 0, 2, p, c);
        movfoco_icone((GfxRect){ x + 16.0f, CR_TP(126.0f) + (BT_FINO - 19.0f) * 0.5f, 19.0f, 19.0f }, CHEIO[i], GFX_TOK_RGB(tinta), am, 0.0f, 0);
        cbTexto(TXT_CB_20B, i18n(CB_REA_ROT[i]), tinta, x + 43.0f, CR_TP(126.0f) + (BT_FINO - 24.0f) * 0.5f, am);
      } }
    x += w[i] + 12.0f;
  }
}

#include "corrida_aval.inc"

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

static void cbCorTrailerGrande(int ntr, float a) {
  static char dono, donoS;
  const char *nm;
  float desl;
  char l[160];
  int i, ano;
  if (cbTrFoco >= ntr) cbTrFoco = ntr - 1;
  cbCorMola(&cbCorTrPos, &cbCorTrPosV, (float)cbTrFoco);
  cbCorTitulo(i18n("Trailers"), CR_TP(128.0f), a);
  { GfxRect r = { CR_X, CR_TP(188.0f), 960.0f, 540.0f };
    gfx_sombra_caixa(r, 24.0f, 0, 16, 36, movfoco_cor(0, 0, 0, 0.45f * a));
    cbRetrato(extras_trailer_miniatura(cbTrFoco), r, 24.0f, a); }
  nm = extras_trailer_nome(cbTrFoco); ano = extras_trailer_ano(cbTrFoco);
  { float h = txt_bloco_corta_bruto(TXT_CB_40B, nm && nm[0] ? nm : "Trailer", GFX_TOK_BYTES(NV_C_GLASS_FG), CR_XE(1112.0f), CR_TP(556.0f), CR_DIR - CR_XE(1112.0f), 48.0f, a, 2);
    if (ano > 0) snprintf(l, sizeof l, "Trailer \xc2\xb7 %d", ano); else snprintf(l, sizeof l, "Trailer");
    cbTexto(TXT_CB_22M, l, NV_C_GLASS_FG_62, CR_XE(1112.0f), CR_TP(556.0f) + h + 10.0f, a);
    cbCorBotao(CR_XE(1112.0f), CR_TP(556.0f) + h + 68.0f, "aj_play", i18n("Assistir com som"), foco_vivo(&donoS, 0, cbZona == CR_TRSOM), a); }
  if (ntr < 2) return;
  desl = fmaxf(0.0f, cbCorTrPos - 3.0f) * 445.0f;
  for (i = 0; i < ntr; i++) {
    GfxRect r = { CR_X + (float)i * 445.0f - desl, CB_Y(772.0f), 394.0f, 222.0f };
    float f = foco_vivo(&dono, i, cbZona == CR_TRAILERS && i == cbTrFoco), av = a;
    const char *n = extras_trailer_nome(i);
    if (r.x > NV_TELA_W || r.x + r.w < 0.0f) continue;
    if (r.x < CR_X) av *= anim_clamp(1.0f - (CR_X - r.x) / 160.0f, 0.0f, 1.0f);
    cbCorFoto(extras_trailer_miniatura(i), r, 16.0f, f, av);
    cbCorCorta(i == cbTrFoco ? TXT_CB_20B : TXT_CB_20M, n && n[0] ? n : "Trailer",
               i == cbTrFoco ? NV_C_GLASS_FG : NV_C_GLASS_FG_62, r.x, r.y + r.h + 18.0f, 394.0f, av);
  }
}

#include "corrida_telas.inc"

static void cbCorColecao(float a) {
  static char dono, donoT;
  int temCol = cbCorTemColecao(), ntr = extras_n_trailers(), i;
  float yTr = temCol ? CB_Y(588.0f) : CR_TP(128.0f);
  if (temCol && !ehSerie() && ntr < 1) cbCorSaga(a);
  else if (temCol && !ehSerie()) {
    int n = extras_n_colecao(), atual = parteAtualColecao();
    float desl, xFim;
    char t[160];
    if (!cbCorColIni) { cbCorColIni = 1; if (atual >= 0 && !cbColFoco) cbColFoco = atual; cbColPos = (float)cbColFoco; }
    if (cbColFoco > n) cbColFoco = n;
    cbCorMola(&cbColPos, &cbColPosV, (float)cbColFoco);
    desl = fmaxf(0.0f, cbColPos - cbCorCabe(5.0f, 200.0f, 232.0f)) * 232.0f;
    snprintf(t, sizeof t, "%s", extras_colecao_nome()[0] ? extras_colecao_nome() : i18n("Coleção"));
    cbCorTitulo(t, CR_TP(128.0f), a);
    for (i = 0; i < n; i++) {
      GfxRect r = { CR_X + (float)i * 232.0f - desl, CR_TP(188.0f), 200.0f, 300.0f };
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
      cbLiMeio(TXT_CB_19M, l, r.x + r.w * 0.5f, CR_TP(512.0f), 220.0f, i == atual ? 1.0f : 0.7f, av);
      if (i == atual) { float cr, cg, cb; cbCorTom(0, &cr, &cg, &cb); gfx_cor((GfxRect){ r.x + 76.0f, CR_TP(544.0f), 48.0f, 4.0f }, 0.5f, cr, cg, cb, av); }
    }
    xFim = CR_X + (float)n * 232.0f - desl - 16.0f;
    if (xFim < CR_DIR - 160.0f)
      cbCorBotao(xFim, CR_TP(316.0f), NULL, i18n("Ver coleção"), foco_vivo(&dono, n, cbZona == CR_POSTERS && cbColFoco == n), a);
  } else if (temCol) {
    float desl;
    cbCorTemporadas();
    if (cbCorTpFoco >= crNT) cbCorTpFoco = crNT - 1;
    cbCorMola(&cbCorTpPos, &cbCorTpPosV, (float)cbCorTpFoco);
    desl = fmaxf(0.0f, cbCorTpPos - 3.0f) * 426.0f;
    cbCorTitulo(i18n("Temporadas"), CR_TP(128.0f), a);
    for (i = 0; i < crNT; i++) {
      GfxRect r = { CR_X + (float)i * 426.0f - desl, CR_TP(196.0f), 394.0f, 222.0f };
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
  if (ntr > 0 && !temCol) cbCorTrailerGrande(ntr, a);
  else if (ntr > 0) {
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

// O painel do album (o mesmo modal da Vitrine) por cima da pagina.
static void cbCorVerFaixas(int qr) {
  static MusAlbum al;
  const CatItem *ci = cat_item(idx);
  float e = gfx_escala();
  if (!ci || !cbMuAlbum(&al)) return;
  musicaui_origem((GfxRect){ CR_X * e, CR_TP(188.0f) * e, 304.0f * e, 304.0f * e });
  musicaui_abrir(&al, ci->imdb, ci->titulo, atoi(ci->meta), cbMuTemp());
  musicaui_estilo_cb(1);
  if (qr) musicaui_mostrar_qr();
}
// O vinil que sai de tras da capa: um sulco por faixa e a capa no selo.
static void cbCorDisco(const MusAlbum *al, GfxRect d, float a) {
  static int dur[MUS_FAIXAS_MAX];
  float s = d.w * 0.35f, cx = d.x + d.w * 0.5f, cy = d.y + d.h * 0.5f;
  GLuint tex;
  int i, n = al->n < MUS_FAIXAS_MAX ? al->n : MUS_FAIXAS_MAX;
  for (i = 0; i < n; i++) dur[i] = al->faixa[i].dur;
  tex = vinil_tex(dur, n);
  gfx_sombra_caixa(d, d.w * 0.5f, 0, 16, 36, movfoco_cor(0, 0, 0, 0.40f * a));
  if (tex) { gfx_tex_aspect_atual = 0.0f; gfx_rect(d, tex, GFX_ARTE, 0, 0, 0, 0.0f, 1, 1, 1, a); }
  else gfx_cor(d, 0.5f, GFX_TOK_RGB(NV_C_CORRIDA_C_0C0D10), a);
  cbRetrato(al->capa, (GfxRect){ cx - s * 0.5f, cy - s * 0.5f, s, s }, s * 0.5f, a);
  gfx_cor((GfxRect){ cx - 6.0f, cy - 6.0f, 12.0f, 12.0f }, 0.5f, GFX_TOK_RGB(NV_C_CORRIDA_C_0C0D10), a);
}
// Nota de 0 a 10 em cinco estrelas, com meia.
static void cbCorEstrelas(int nota, float x, float y, float a) {
  float cr, cg, cb;
  int i;
  cbCorTom(0, &cr, &cg, &cb);
  for (i = 0; i < 5; i++) {
    GfxRect r = { x + (float)i * 21.0f, y, 18.0f, 18.0f };
    int cheia = nota >= (i + 1) * 2, meia = !cheia && nota == i * 2 + 1;
    gfx_icone(r, "pl_star-f", cheia ? cr : 1.0f, cheia ? cg : 1.0f, cheia ? cb : 1.0f, (cheia ? 1.0f : 0.24f) * a);
    if (meia) {
      GfxRecorteAnt ant = gfx_recorte_dentro(r.x, r.y, r.w * 0.5f, r.h);
      gfx_icone(r, "pl_star-f", cr, cg, cb, a);
      gfx_recorte_voltar(ant);
    }
  }
}

#include "corrida_falta.inc"

static int cbCorMusCarregando(void) {
  static MusAlbum al;
  const CatItem *ci = cat_item(idx);
  return ci && ci->imdb[0] && mus_estado(ci->imdb, cbMuTemp(), &al) == MUS_CARREGANDO;
}
static void cbCorMusica(float a) {
  static MusAlbum al;
  static char dono, donoR, donoA;
  int tem = cbMuAlbum(&al), nre = cbCorNRe(), i;
  float yRe = tem ? CB_Y(564.0f) : CR_TP(128.0f);
  if (tem && !cbMuTentou && cbRelogio * 1000.0f >= (float)NV_MOTION_DWELL_MS && !musicaui_visivel()) { cbMuTentou = 1; cbMuTocar(cbMuFaixa); }
  if (tem && nre < 1) { cbCorSoMusica(&al, a); return; }
  if (!tem && nre > 0 && !cbCorMusCarregando()) { cbCorSoResenhas(nre, a); return; }
  if (tem) {
    int atual, toca, ini;
    const int nf = 4 + (int)(CR_FOLGA / 64.0f);   // faixas a vista
    float x = CR_XE(496.0f), frac = 0.0f;
    char l[220], p[48];
    if (!cbMuTentou && cbRelogio * 1000.0f >= (float)NV_MOTION_DWELL_MS && !musicaui_visivel()) { cbMuTentou = 1; cbMuTocar(cbMuFaixa); }
    atual = musicaui_previa_atual();
    if (atual >= 0) cbMuFaixa = atual;
    if (cbMuFaixa >= al.n) cbMuFaixa = 0;
    toca = atual >= 0 && !musicaui_previa_pausada();
    if (atual >= 0) frac = anim_clamp((float)(musicaui_previa_pos() / 30.0), 0.0f, 1.0f);
    cbCorTitulo(i18n("Música"), CR_TP(128.0f), a);
    cbCorDisco(&al, (GfxRect){ CR_XE(196.0f), CR_TP(196.0f), 288.0f, 288.0f }, a);
    { GfxRect capa = { CR_X, CR_TP(188.0f), 304.0f, 304.0f };
      gfx_sombra_caixa(capa, 24.0f, 0, 16, 36, movfoco_cor(0, 0, 0, 0.45f * a));
      cbRetrato(al.capa, capa, 24.0f, a); }
    snprintf(p, sizeof p, i18n("Faixa %d de %d"), cbMuFaixa + 1, al.n);
    snprintf(l, sizeof l, "%s \xc2\xb7 %s", p, al.faixa[cbMuFaixa].artista[0] ? al.faixa[cbMuFaixa].artista : al.artista);
    cbCorCorta(TXT_CB_22M, l, NV_C_GLASS_FG_88, x, CR_TP(204.0f), 776.0f, a);
    cbCorCorta(TXT_CB_40B, al.faixa[cbMuFaixa].titulo, NV_C_GLASS_FG, x, CR_TP(244.0f), 776.0f, a);
    cbCorCorta(TXT_CB_24R, al.titulo, NV_C_GLASS_FG_66, x, CR_TP(308.0f), 776.0f, a);
    cbCorOnda(x, CR_TP(364.0f), frac, toca, a);
    cbTexto(TXT_CB_19M, i18n("Prévia  ·  0:30"), NV_C_GLASS_FG_62, CR_XE(916.0f), CR_TP(382.0f), a);
    { const char *ico[4] = { "aj_skip-back", toca ? "aj_pause" : "aj_play", "aj_skip-forward", "aj_list-music" };
      const char *rot[4] = { i18n("Anterior"), toca ? i18n("Pausar") : i18n("Reproduzir"), i18n("Próxima"), i18n("Ver faixas") };
      float bx = x;
      for (i = 0; i < 4; i++) bx += cbCorBotao(bx, CR_TP(448.0f), ico[i], rot[i], foco_vivo(&dono, i, cbZona == CR_PLAYER && cbMuFoco == i), a) + 12.0f;
      { const char *m = extras_caminho_marca_nome("apple-music-ouca");
        GLuint tm = m[0] ? tex_obter(m) : 0;
        float asp = tm ? tex_aspecto(m) : 4.64f, bw = 28.0f * (asp > 0 ? asp : 4.64f), fo = foco_vivo(&dono, 4, cbZona == CR_PLAYER && cbMuFoco == 4);
        GfxRect b = { bx, CR_TP(448.0f), bw + 32.0f, BT_FINO };
        BtAntes ant = bt_fundo(b, b.h * 0.5f, 0, 0.0f, BT_PAGINA, a);
        if (fo > 0.0f) gfx_anel(b, 0.5f, NV_FOCUS_RING_W, GFX_TOK_RGB(NV_C_GLASS_FG), a * fo);
        if (tm) { gfx_tex_aspect_atual = 0.0f; gfx_rect((GfxRect){ bx + 16.0f, CR_TP(456.0f), bw, 28.0f }, tm, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, a); }
        bt_fim(ant); } }
    // As faixas (quatro a 100%) em volta da que toca.
    if (cbZona == CR_FAIXAS) { if (cbCorFx >= al.n) cbCorFx = al.n - 1; ini = cbCorFx > nf - 1 ? cbCorFx - (nf - 1) : 0; }
    else ini = cbMuFaixa > al.n - nf ? al.n - nf : cbMuFaixa;
    if (ini < 0) ini = 0;
    for (i = 0; i < nf && ini + i < al.n; i++) {
      GfxRect r = { CR_XD(1304.0f), CR_TP(188.0f) + (float)i * 64.0f, 520.0f, 64.0f };
      static char donoFx;
      int k = ini + i;
      float fo = foco_vivo(&donoFx, k, cbZona == CR_FAIXAS && k == cbCorFx);
      unsigned tinta = fo > 0.5f ? NV_C_GLASS_BG : NV_C_GLASS_FG;
      if (k == cbMuFaixa) gfx_cor(r, 20.0f / r.h, 1, 1, 1, 0.12f * a * (1.0f - fo));
      if (fo > 0.004f) gfx_cor(r, 20.0f / r.h, GFX_TOK_RGB(NV_C_GLASS_FG), a * fo);   // foco de lista: branco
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
    if (al.n > nf) { snprintf(p, sizeof p, i18n("Mais %d faixas"), al.n - nf); cbTexto(TXT_CB_19M, p, NV_C_GLASS_FG_62, CR_XD(1324.0f), CR_TP(460.0f) + (float)(nf - 4) * 64.0f, a); }
  }
  if (nre < 1) return;
  if (cbCorReFoco >= nre) cbCorReFoco = nre - 1;
  cbCorMola(&cbCorRePos, &cbCorRePosV, (float)cbCorReFoco);
  cbCorTitulo(i18n("Resenhas"), yRe, a);
  { float desl = fmaxf(0.0f, cbCorRePos - cbCorCabe(2.0f, 560.0f, 584.0f)) * 584.0f;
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
      snprintf(s, sizeof s, "%s", quem && quem[0] ? quem : "Trakt");
      { float w = cbCorCorta(TXT_CB_19M, s, NV_C_GLASS_FG_66, r.x + 32.0f, r.y + 28.0f, 360.0f, av);
        if (nota > 0) cbCorEstrelas(nota, r.x + 32.0f + w + 16.0f, r.y + 30.0f, av); }
      cbReTrecho(i, r.x + 32.0f, r.y + 66.0f, TXT_CB_24B, 496.0f, 34.0f, 0.0f, 3, av);
      cbReQuando(i, q, sizeof q);
      cbCorCorta(TXT_CB_19M, q, NV_C_GLASS_FG_62, r.x + 32.0f, r.y + 184.0f, 496.0f, av);
      movfoco_fio_imagem(r, 24.0f, 9.0f, f * av);
      bt_fim(ant);
    } }
  { float bx = CR_X, y = yRe + 316.0f;
    char util[64];
    cbReUtil(cbCorReFoco, util, sizeof util);
    { const char *ico[3] = { "aj_book-open", "aj_thumbs-up", "aj_pencil" };
      const char *rot[3] = { i18n("Ler resenha"), util, i18n("Escrever resenha") };
      static const int ID[3] = { CB_RE_LER, CB_RE_UTIL, CB_RE_ESCREVER };
      for (i = 0; i < 3; i++) bx += cbCorBotao(bx, y, ico[i], rot[i], foco_vivo(&donoA, i, cbZona == CR_ACOES && cbCorReAcao == ID[i]), a) + 12.0f; } }
}

static int cbCorMusicaTecla(SDL_Keycode k, int ok) {
  int d = k == SDLK_RIGHT ? 1 : -1, n = cbCorNRe();
  if (cbZona == CR_PLAYER) {
    // Depois do ultimo botao vem a lista de faixas.
    if (k == SDLK_RIGHT && cbMuFoco >= 4) {
      static MusAlbum al;
      if (cbMuAlbum(&al)) { cbZona = CR_FAIXAS; cbCorFx = cbMuFaixa; return 1; }
    }
    if (ok == 2 && cbMuFoco >= 3) { cbCorVerFaixas(cbMuFoco == 4); return 1; }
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
    static const int ID[3] = { CB_RE_LER, CB_RE_UTIL, CB_RE_ESCREVER };
    int i;
    for (i = 0; i < 3 && ID[i] != cbCorReAcao; i++) {}
    if (i >= 3) i = 0;
    if (i + d < 0 || i + d > 2) return 0;
    cbCorReAcao = ID[i + d]; return 1;
  }
  if (n < 1) { if (ok == 2) cbRwAbrir(CB_RW_ESCREVER); return ok ? 1 : 0; }
  if (ok == 2) {
    cbReFoco = cbCorReFoco;
    switch (cbCorReAcao) {
      case CB_RE_UTIL:     cbRwCurtir(cbReFoco); break;
      case CB_RE_ESCREVER: cbRwAbrir(CB_RW_ESCREVER); break;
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
  cbCorTitulo(i18n(serie ? "Ficha da série" : "Ficha do filme"), CR_TP(128.0f), a);
  gfx_cor((GfxRect){ CR_X, CR_TP(196.0f), 600.0f, 1.0f }, 0, 1, 1, 1, 0.14f * a);
  { char v[64] = "", c[160] = "";
    float cr, cg, cb;
    cbCorTom(0, &cr, &cg, &cb);
    if (serie) {
      int eps = 0, vis = 0;
      cbCorTemporadas();
      for (i = 0; i < crNT; i++) { eps += crTemp[i].eps; vis += crTemp[i].vistos; }
      cbTexto(TXT_CB_19M, i18n("Episódios"), NV_C_GLASS_FG_62, CR_X, CR_TP(214.0f), a);
      snprintf(v, sizeof v, i18n("%d episódios"), eps);
      if (eps) {
        GfxRect tr = { CR_X, CR_TP(340.0f), 600.0f, 6.0f };
        gfx_cor(tr, 0.5f, 1, 1, 1, 0.16f * a);
        tr.w *= (float)vis / (float)eps;
        if (tr.w > 1.0f) gfx_cor(tr, 0.5f, cr, cg, cb, a);
        snprintf(c, sizeof c, i18n("Você viu %d de %d"), vis, eps);
      }
    } else if (bil > 0.0) {
      cbTexto(TXT_CB_19M, i18n("Bilheteria"), NV_C_GLASS_FG_62, CR_X, CR_TP(214.0f), a);
      cbDinheiro(bil, v, sizeof v);
      if (orc > 0.0) {
        float m = (float)(bil > orc ? bil : orc);
        char o[48];
        gfx_cor((GfxRect){ CR_X, CR_TP(340.0f), 600.0f, 6.0f }, 0.5f, 1, 1, 1, 0.10f * a);
        gfx_cor((GfxRect){ CR_X, CR_TP(340.0f), 600.0f * (float)bil / m, 6.0f }, 0.5f, cr, cg, cb, a);
        gfx_cor((GfxRect){ CR_X, CR_TP(356.0f), 600.0f * (float)orc / m, 6.0f }, 0.5f, 1, 1, 1, 0.45f * a);
        cbDinheiro(orc, o, sizeof o);
        { char x[16]; badge_nota_texto(x, sizeof x, (int)(bil / orc * 10.0 + 0.5));
          snprintf(c, sizeof c, i18n("Orçamento de %s \xc2\xb7 rendeu %s vezes isso"), o, x); }
      }
    } else {
      cbTexto(TXT_CB_19M, i18n("Gênero"), NV_C_GLASS_FG_62, CR_X, CR_TP(214.0f), a);
      snprintf(v, sizeof v, "%s", generoDe(idx) ? generoDe(idx) : "");
    }
    cbCorCorta(TXT_CB_64B, v, NV_C_GLASS_FG, CR_X, CR_TP(244.0f), 620.0f, a);
    if (c[0]) cbCorCorta(TXT_CB_19M, c, NV_C_GLASS_FG_66, CR_X, CR_TP(376.0f), 620.0f, a); }
  n = cbDeLinhas(l);
  // Duas colunas ate a margem direita; mais linhas quando a altura deixa.
  const int nl = 3 + (int)(CR_FOLGA / 92.0f);
  const float lc = 500.0f + (CR_LARG - 1728.0f) * 0.5f;
  for (i = 0; i < n && k < 2 * nl; i++) {
    float x = k < nl ? CR_XE(776.0f) : CR_DIR - lc, y = CR_TP(196.0f) + (float)(k % nl) * 92.0f;
    char rot[96];
    if (!strcmp(l[i].rot, "Orçamento") || !strcmp(l[i].rot, "Bilheteria") || !strcmp(l[i].rot, "Episódios")) continue;
    gfx_cor((GfxRect){ x, y, lc, 1.0f }, 0, 1, 1, 1, 0.14f * a);
    snprintf(rot, sizeof rot, "%s", i18n(l[i].rot));
    if (cbDeOrigem && l[i].fonte[0]) snprintf(rot + strlen(rot), sizeof rot - strlen(rot), " \xc2\xb7 %s", l[i].fonte);
    cbCorCorta(TXT_CB_19M, rot, NV_C_GLASS_FG_62, x, y + 18.0f, lc, a);
    cbCorCorta(TXT_CB_26B, l[i].val, NV_C_GLASS_FG, x, y + 46.0f, lc, a);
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
      bx += cbCorBotao(bx, CR_TP(428.0f), NULL, rot, foco_vivo(&dono, i, cbZona == CR_FICHA && cbCorFicha == i), a) + 12.0f;
    }
    cbCorBotao(bx, CR_TP(428.0f), NULL, i18n("Origem dos dados"), foco_vivo(&dono, ne, cbZona == CR_FICHA && cbCorFicha == ne), a); }
  if (nr > 0) {
    float desl;
    if (cbRelFoco >= nr) cbRelFoco = nr - 1;
    cbCorMola(&cbRelPos, &cbRelPosV, (float)cbRelFoco);
    desl = fmaxf(0.0f, cbRelPos - cbCorCabe(5.0f, 248.0f, 292.0f)) * 292.0f;
    cbCorTitulo(i18n("Mais como este"), CB_Y(542.0f), a);
    for (i = 0; i < nr; i++) {
      GfxRect r = { CR_X + (float)i * 292.0f - desl, CB_Y(608.0f), 248.0f, 372.0f };
      float f = foco_vivo(&donoR, i, cbZona == CR_REL && i == cbRelFoco), av = a;
      if (r.x > NV_TELA_W || r.x + r.w < 0.0f) continue;
      if (r.x < CR_X) av *= anim_clamp(1.0f - (CR_X - r.x) / 120.0f, 0.0f, 1.0f);
      cbCorFoto(cbPosterG(extras_relacionado_poster(i)), r, 16.0f, f, av);
      if (extras_relacionado_nota(i) > 0) {
        char t[8];
        float cr, cg, cb, s = 1.0f + 0.06f * f;
        GfxRect p;
        badge_nota_texto(t, sizeof t, extras_relacionado_nota(i));
        p = (GfxRect){ r.x + 9.0f - (s - 1.0f) * r.w * 0.5f, r.y + r.h - 41.0f + (s - 1.0f) * r.h * 0.5f - 2.0f * f,
                       cbTextoLarg(TXT_CB_19M, t) + 46.0f, 32.0f };
        cbCorTom(0, &cr, &cg, &cb);
        if (f > 0.5f) { gfx_cor(p, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), 0.95f * av); cr *= 0.72f; cg *= 0.72f; cb *= 0.72f; }
        else gfx_cor(p, 0.5f, GFX_TOK_RGB(NV_C_CORRIDA_C_050508), 0.68f * av);
        gfx_icone((GfxRect){ p.x + 12.0f, p.y + 8.0f, 16.0f, 16.0f }, "pl_star-f", cr, cg, cb, av);
        cbTexto(TXT_CB_19M, t, f > 0.5f ? NV_C_GLASS_BG : NV_C_GLASS_FG, p.x + 34.0f, p.y + 5.0f, av);
      }
      cbLiMeio(TXT_CB_19M, extras_relacionado_titulo(i), r.x + r.w * 0.5f, CB_Y(1004.0f), 268.0f, f > 0.5f ? 1.0f : 0.66f, av);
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
  cbTexto(TXT_CB_24B, i18n("Citações"), cbRgb((float[]){ cr, cg, cb }, 1.0f), CR_X, CB_Y(830.0f) - h - 48.0f, a);
  txt_bloco_corta_bruto(est, buf, GFX_TOK_BYTES(NV_C_GLASS_FG), CR_X, CB_Y(830.0f) - h, 1000.0f, lh, al, 5);
  if (quem && quem[0]) {
    if (ator >= 0) snprintf(l, sizeof l, "%s  \xc2\xb7  %s", quem, ci->elenco[ator].nome);
    else snprintf(l, sizeof l, "%s", quem);
    cbCorCorta(TXT_CB_22M, l, NV_C_GLASS_FG_66, CR_X, CB_Y(856.0f), 1000.0f, al);
  }
  x += cbCorBotao(x, CB_Y(936.0f), "aj_play", i18n("Ver a cena"), foco_vivo(&dono, 0, cbCiAcao == 0), a) + 12.0f;
  x += cbCorBotao(x, CB_Y(936.0f), "aj_bookmark", i18n("Salvar fala"), foco_vivo(&dono, 1, cbCiAcao == 1), a) + 12.0f;
  if (cbCiFoco + 1 < n) cbCorBotao(x, CB_Y(936.0f), "aj_chevron-right", i18n("Próxima"), foco_vivo(&dono, 2, cbCiAcao == 2), a);
}

// ---- Episodios (serie) -----------------------------------------------------------
static void cbCorEpisodios(float a) {
  static char dono;
  int n, i;
  float desl;
  cbEpSincronizar();
  cbEpTempo += cbDt; cbEpTrocaT += cbDt;
  if ((cbEpTempT += cbDt) >= CB_EP_TEMP_PARA_S) cbEpTempAplicar();
  cbCorTitulo(i18n("Episódios"), CR_TP(128.0f), a);
  cbEpTempY = CR_TP(198.0f); cbEpTempX = CR_X;
  cbEpTemporadas(a);
  cbTodos(CR_TP(194.0f), cbEpNaTemp == 2, a);
  cbEpTempY = CB_EP_TEMP_Y; cbEpTempX = 120.0f;
  n = epVisiveis();
  if (n < 1) {
    cbTexto(TXT_CB_24M, i18n(desc_episodios_carregando(idx) ? "Carregando episódios…" : "Esta temporada ainda não tem episódios"), NV_C_GLASS_FG_88, CR_X, CR_TP(320.0f), a);
    return;
  }
  cbCorMola(&cbCorEpPos, &cbCorEpPosV, (float)cbEpCol);
  desl = fmaxf(0.0f, cbCorEpPos - cbCorCabe(1.0f, 560.0f, 592.0f)) * 592.0f;
  for (i = 0; i < n; i++) {
    const CatEp *e = cbEp(i);
    GfxRect r = { CR_X + (float)i * 592.0f - desl, CR_TP(288.0f), 560.0f, 315.0f };
    float f, av = a, y;
    int oculto, pct;
    char l[200], d[32];
    if (!e || r.x > NV_TELA_W || r.x + r.w < 0.0f) continue;
    if (r.x < CR_X) av *= anim_clamp(1.0f - (CR_X - r.x) / 240.0f, 0.0f, 1.0f);
    f = foco_vivo(&dono, i, !cbEpNaTemp && cbZona != CR_EPTOCAR && i == cbEpCol);
    oculto = epOculto(e); pct = cbEpPct(e);
    { BtAntes ant = bt_ergue(r, 24.0f, f, MOVF_BOTAO, av);
      cbRetrato(e->thumb[0] ? e->thumb : arteDe(idx), r, 24.0f, av);
      if (oculto) gfx_cor(r, 24.0f / r.h, GFX_TOK_RGB(NV_C_CORRIDA_C_0A0A0D), 0.9f * av);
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
                            av * (i == cbEpCol ? 0.95f : 0.55f), 4 + (int)(CR_FOLGA / 34.0f));
  }
  { static char donoP;
    const CatEp *e = cbEp(cbEpCol);
    char rot[96], cod[32] = "";
    // O botao diz de qual episodio e: com o foco nele o cartao nao esta aceso.
    if (e) snprintf(cod, sizeof cod, i18n("T%d:E%d"), e->temporada, e->episodio);
    snprintf(rot, sizeof rot, "%s%s%s", e && cbEpPct(e) > 0 ? i18n("Continuar") : i18n("Assistir"), cod[0] ? " \xc2\xb7 " : "", cod);
    cbCorBotao(CR_X, CB_Y(958.0f), "aj_play", rot, foco_vivo(&donoP, 0, cbZona == CR_EPTOCAR), a); }
}

// ---- telas e zonas --------------------------------------------------------------
static int cbCorComposta(int s) {
  if (!cbCorrida()) return 0;
  switch (s) {
    case CB_EPI: return !cbFo;   // com a lista aberta vale a da Vitrine; ao fechar, a corrida volta na hora
    case CB_PROG: return cbCorProgMontar() >= 2;
    case CB_AVAL: case CB_SOBRE: case CB_COL: case CB_MUSICA: case CB_DET: return 1;
    default: return 0;
  }
}
// As partes da tela, de cima para baixo.
static int cbCorZonas(int s, int *z) {
  int n = 0;
  switch (s) {
    case CB_PROG: z[n++] = CR_BOTOES; z[n++] = CR_CENAS; break;
    case CB_AVAL: z[n++] = CR_REACOES; if (cbCorNRe() > 0) z[n++] = CR_CARDS; break;
    case CB_EPI: z[n++] = CR_UNICA; z[n++] = CR_EPTOCAR; break;
    case CB_SOBRE: { const CatItem *ci = cat_item(idx);
      z[n++] = CR_UNICA; if (ci && ci->nElenco > 0) z[n++] = CR_VERFILMO; } break;
    case CB_COL: { int col = cbCorTemColecao();
      if (col) z[n++] = CR_POSTERS;
      // Sem colecao o botao fica ao lado do trailer grande, acima das miniaturas.
      if (extras_n_trailers() > 0) {
        if (!col) { z[n++] = CR_TRSOM; if (extras_n_trailers() > 1) z[n++] = CR_TRAILERS; }
        else { z[n++] = CR_TRAILERS; z[n++] = CR_TRSOM; }
      } } break;
    case CB_MUSICA: { static MusAlbum al; int tem = cbMuAlbum(&al); if (tem) z[n++] = CR_PLAYER;
      if (cbCorNRe() > 0) { z[n++] = CR_CARDS; z[n++] = CR_ACOES; }
      else if (tem) z[n++] = CR_ACOES; } break;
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
  if (s == CB_AVAL && cbZona == CR_VISAO) return;      // o botao, ao lado das reacoes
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
static int cbCorMusCarregando(void);
static int cbCorVertical(int s, SDL_Keycode k) {
  int z[4], n, i;
  if (!cbCorrida() || (k != SDLK_UP && k != SDLK_DOWN) || !cbCorComposta(s)) return 0;
  cbCorConferirZona(s);
  // Episodios: a linha das temporadas tem as proprias teclas (cbEvento).
  if (s == CB_EPI && (cbEpNaTemp || (k == SDLK_UP && cbZona == CR_UNICA) || epVisiveis() < 1)) return 0;
  if (s == CB_AVAL) cbCorAvPulou = 1;
  if (s == CB_MUSICA && cbZona == CR_CARDS) {
    static MusAlbum al;
    if (!cbMuAlbum(&al) && !cbCorMusCarregando()) {
      if (k == SDLK_DOWN && cbCorReFoco + 1 < cbCorNRe()) { cbCorReFoco++; return 1; }
      if (k == SDLK_UP && cbCorReFoco > 0) { cbCorReFoco--; return 1; }
    }
  }
  if (cbZona == CR_VISAO) {
    if (k == SDLK_DOWN && cbCorNRe() > 0) { cbZona = CR_CARDS; return 1; }
    return 0;
  }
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
static int cbCorConteudo(int s, float a, float t) {
  if (cbCorrida() && s == CB_CIT) { cbCorCitacoes(a); return 1; }
  if (!cbCorComposta(s)) return 0;
  // Lendo ou escrevendo uma resenha, a tela sai de tras (como na Vitrine).
  if (s == CB_AVAL || s == CB_MUSICA) a *= 1.0f - anim_clamp(cbRwE, 0, 1);
  if (!cbSaindoConteudo) cbCorConferirZona(s);
  switch (s) {
    case CB_EPI:    cbCorEpisodios(a * (1.0f - anim_clamp(cbFoE, 0.0f, 1.0f))); break;   // surge enquanto a lista recolhe
    case CB_PROG:   cbCorProg(a); break;
    case CB_AVAL:   cbCorAval(a, t); break;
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
  cbCorAvPulou = 0; cbCorAvUlt = 0.0f;
}
