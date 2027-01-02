// GUIA DE USO E "O QUE O NUVIO FAZ?" NA TV (pranchas S-06 a S-11 e S-29 de 22/12).
//
// O catalogo, o estado e as acoes continuam em ajustes_ux_guia.inc e em
// ajustes_ux_tour.inc; aqui so mora o que a TV deitada mostra: as tres ilhas do
// guia, a folha "Buscar no guia" e a grade de cartoes. O texto e medido e
// quebrado uma vez, quando o foco muda; as imagens sao assadas uma vez, fora da
// tela. O fundo e as ilhas paradas usam a base assada das paginas (pgBase*).
#define GT_LINHA    66.0f    // passo da lista do meio
#define GT_VIS_H    460.0f   // a imagem do inspetor
#define GT_VIS_W    656.0f

// --- ESTADO --------------------------------------------------------------------------------
typedef struct {
  int feita, idx, n, it[GUIA_NENT + GUIA_NCAPS];
  float y[GUIA_NENT + GUIA_NCAPS], total;
} GtLista;
typedef struct {
  unsigned chave;
  int ent;
  char kick[200], tit[2][300], desc[5][300], onde[4][300], fr[2][80], fv[2][16];
  int nt, nd, no, nf, nb, b[3], icones;
  AjDica d[4]; int ndc;
  float vh, yKick, yTit, yDesc, yFio, yOnde, yBot;
} GtInsp;
static GtLista gtL, gtLAnt;          // o que esta na tela e o que apaga
static GtInsp gtI, gtIAnt;
static struct { int aberta, foco, n, na, digita; char txt[96]; int res[GUIA_NENT]; } gtB;
static int gtUlt = GI_CAP0;          // o capitulo que a lista mostra com o foco em "Buscar no guia"
static float gtTx = 1, gtLk = 1, gtLAntA, gtLAntRol, gtIAntA, gtRol, gtRolV, gtRolAlvo;
static float gtFocoT = 1, gtDim = 1;   // o foco parou ha quanto tempo; o texto que espera a tecla soltar
static int gtPend, gtSegura, gtFocoViu;
// A imagem: dois jogos, e o novo entra por cima do velho quando fica pronto.
typedef struct {
  GfxMini cena;
  PvCena pv;
  PvEst e;
  int tipo, qual, faltas;            // 1 = cena do guia (cena), 2 = previa de opcao (pv), 3 = icone
  unsigned chave;
  float idade, esc;
  const char *icone;
} GtVis;
static GtVis gtVs[2];
static int gtVc;
static float gtVk = 1;
static GfxMini gtPlaca;
static int gtTipoQuer, gtVisEnt, gtVisCena;
static unsigned gtVisQuer;
static PvEst gtVisE;
static const char *gtIcone;
static char gtDono[4];               // indice, cor do indice, lista, botoes

static int gtIdx(void) { return gv.idx == GI_BUSCA ? gtUlt : gv.idx; }
static GfxRect gtIdxR(void)   { return pgR(96, 120, 440, 880); }
static GfxRect gtListaR(void) { return pgR(560, 120, 560, 880); }
static GfxRect gtInspR(void) {
  GfxRect r = pgR(1144, 120, 728, 880);
  float fim = triXFim();
  if (r.x + r.w > fim) r.w = fim - r.x;
  return r;
}
static GfxRect gtIdxLinha(int j) { return pgR(112, j < GI_CAP0 ? 144 + 58 * j : 277 + 58 * (j - GI_CAP0), 408, 56); }

// --- MONTAR (so quando o foco muda) -----------------------------------------------------------
static void gtMontarLista(void) {
  int i;
  float y = 0;
  if (gtL.feita && (gtL.idx == gtIdx() || (gtPend && gv.col == GC_INDICE))) return;
  if (gtL.feita) { gtLAnt = gtL; gtLAntRol = gtRol; gtLAntA = gtDim * (gtLk >= 1 ? 1 : pgEntraT(gtLk)); gtLk = 0; gtRol = gtRolV = gtRolAlvo = 0; }
  gtL.feita = 1; gtL.idx = gtIdx();
  gtL.n = guiaLista(gtL.idx, gtL.it);
  for (i = 0; i < gtL.n; i++) { if (gtL.it[i] < 0 && i) y += 12; gtL.y[i] = y; y += gtL.it[i] < 0 ? 40.0f : GT_LINHA; }
  gtL.total = y;
}
// "Onde fica": cada alternativa numa linha, com o rotulo de hoje e no idioma de quem ve.
static void gtOnde(const char *onde, float w) {
  char buf[400], t[600], *alt, *ctx = NULL;
  int k = 0;
  snprintf(buf, sizeof buf, "%s", onde);
  for (alt = strtok_r(buf, "|", &ctx); alt && gtI.no < 4; alt = strtok_r(NULL, "|", &ctx), k++) {
    char *p = alt;
    t[0] = 0;
    if (k) snprintf(t, sizeof t, "%s ", i18n("ou"));
    while (*p) {
      char seg[120], *q = strstr(p, " › ");
      size_t l = q ? (size_t)(q - p) : strlen(p), u = strlen(t);
      while (*p == ' ') { p++; if (l) l--; }
      while (l && p[l - 1] == ' ') l--;
      snprintf(seg, sizeof seg, "%.*s", (int)l, p);
      snprintf(t + u, sizeof t - u, "%s%s", i18n(rotuloAtualDoAntigo(seg)), q ? " › " : "");
      if (!q) break;
      p = q + strlen(" › ");
    }
    gtI.no += pgQuebrar(TXT_VOD_22M, t, w, gtI.onde + gtI.no, 4 - gtI.no > 2 ? 2 : 4 - gtI.no);
  }
}
static const char *gtBotRot(int e, int b) { return b == GB_EXEMPLO ? "Ver exemplo" : b == GB_AJUSTES ? "Abrir em Ajustes" : guiaRotTela(GUIA_ENT[e].tela); }
static const char *gtBotIc(int e, int b) { return b == GB_EXEMPLO ? "aj_play" : b == GB_AJUSTES ? "aj_settings-2" : guiaIcTela(GUIA_ENT[e].tela); }
static void gtDica(const char *k, const char *l) { if (gtI.ndc < 4) gtI.d[gtI.ndc++] = (AjDica){ k, l }; }
static void gtMontarInsp(void) {
  GfxRect ir = gtInspR();
  float w = ir.w - triU(72), y;
  int e = gv.col == GC_INDICE || gv.col == GC_CHIP ? -1 : gv.ent, i;
  char b[200];
  unsigned ch;
  snprintf(b, sizeof b, "%d.%d.%d.%d.%d.%.0f.%.2f", e >= 0 ? -1 : gv.idx, e, gv.col == GC_BOTOES, gv.botao, (int)ajustes_idioma(), w, ajustes_tamanho_ajustes());
  ch = pvMistura(2166136261u, b);
  if (gtI.chave == ch || (gtPend && gtI.chave)) return;
  if (gtI.chave) {   // nos botoes so a dica do rodape muda
    gtIAnt = gtI; gtIAntA = gtDim * (gtTx >= 1 ? 1 : pgEntraT(gtTx)); gtTx = 0;
  }
  memset(&gtI, 0, sizeof gtI);
  gtI.chave = ch; gtI.ent = e;
  if (e >= 0) {
    const GuiaEnt *g = &GUIA_ENT[e];
    if (g->novo) snprintf(gtI.kick, sizeof gtI.kick, "%s · %s", i18n(GUIA_CAPS[g->cap].titulo), i18n("Novo na 2.0"));
    else snprintf(gtI.kick, sizeof gtI.kick, "%s", i18n(GUIA_CAPS[g->cap].titulo));
    gtI.nt = pgQuebrar(TXT_VOD_28B, i18n(g->titulo), w, gtI.tit, 2);
    gtI.nd = pgQuebrar(TXT_VOD_21R, i18n(guiaTxt(g)), w, gtI.desc, 5);
    gtOnde(g->onde, w);
    gtI.nb = guiaBotoes(e, gtI.b);
    { float larg = 0;
      for (i = 0; i < gtI.nb; i++) larg += pgPnLarg("", gtBotRot(e, gtI.b[i])) + 8;
      gtI.icones = larg - 8 <= w; }
    if (gv.col == GC_BOTOES) { gtDica("OK", gtBotRot(e, gtI.b[gv.botao < gtI.nb ? gv.botao : 0])); gtDica("←", "Recursos"); }
    else { gtDica("↑ ↓", "Recursos"); if (gtI.nb) gtDica("→", "Botões"); gtDica("←", "Capítulos"); }
  } else {
    int c = gv.idx - GI_CAP0;
    const char *t = gv.idx == GI_BUSCA ? "Procure um recurso pelo nome ou pelo que ele faz. Os ajustes que casam com a busca vêm junto." : NULL;
    if (c >= 0) {
      snprintf(gtI.kick, sizeof gtI.kick, i18n("Capítulo %d de %d"), c + 1, GUIA_NCAPS);
      t = GUIA_CAP_TXT[c];
      gtI.nf = 2;
      snprintf(gtI.fr[0], sizeof gtI.fr[0], "%s", i18n("Recursos")); snprintf(gtI.fv[0], sizeof gtI.fv[0], "%d", guiaNoCap(c));
      snprintf(gtI.fr[1], sizeof gtI.fr[1], "%s", i18n("Novo na 2.0")); snprintf(gtI.fv[1], sizeof gtI.fv[1], "%d", guiaNovosNoCap(c));
      gtDica("→", "Recursos");
    } else {
      snprintf(gtI.kick, sizeof gtI.kick, "%s", i18n("Guia de uso"));
      if (gv.idx == GI_BUSCA) gtDica("OK", "Buscar"); else gtDica("→", "Recursos");
    }
    if (gv.idx == GI_NOVO) snprintf(b, sizeof b, i18n("%d recursos novos ou que mudaram nesta versão"), guiaNovos());
    gtI.nt = pgQuebrar(TXT_VOD_28B, i18n(c >= 0 ? GUIA_CAPS[c].titulo : gv.idx == GI_BUSCA ? "Buscar no guia" : "Novo na 2.0"), w, gtI.tit, 2);
    gtI.nd = pgQuebrar(TXT_VOD_21R, t ? i18n(t) : b, w, gtI.desc, 5);
    gtDica("↑ ↓", "Capítulos");
    gtDica("Voltar", gv.daNov ? "Novidades da 1.8.0" : "Ajustes");
  }
  // A imagem cede altura quando o texto e os botoes pedem mais.
  for (gtI.vh = GT_VIS_H, i = 0; i < 2; i++) {
    y = 28 + gtI.vh + 30;
    gtI.yKick = y; y += 46;
    gtI.yTit = y; y += 34.0f * (float)(gtI.nt - 1) + 51.5f;
    gtI.yDesc = y; y += 29.4f * (float)(gtI.nd - 1);
    gtI.yFio = y + 34;
    gtI.yOnde = y + (e >= 0 ? 52 : 45);
    if (e >= 0) y += 82 + 30.0f * (float)(gtI.no - 1); else if (gtI.nf) y += 81;
    gtI.yBot = y + 26;
    if (gtI.nb) y += 82; else y += 16;
    if (y <= 793 || i) break;
    gtI.vh = fmaxf(220, GT_VIS_H - (y - 793));
  }
}

// --- A IMAGEM ------------------------------------------------------------------------------------
// O guia em esquema: as tres ilhas e o que cada uma tem.
static void gtEsquema(float W, float H) {
  static const struct { float x, w, px, py; const char *n, *l; } P[3] = {
    { 52, 141, 64, 217, "1", "Capítulos" }, { 200, 179, 212, 195, "2", "Recursos" }, { 387, 233, 399, 262, "3", "Exemplo e atalho" } };
  float dy = (H - GT_VIS_H) * 0.5f;
  int i;
  (void)W;
  for (i = 0; i < 3; i++) {
    float w;
    gfx_cor((GfxRect){ P[i].x, 95 + dy, P[i].w, 282 }, 16.0f / 282, 1, 1, 1, 0.09f);
    w = 36 + (float)txt_largura_familia(TXT_VOD_18M, i18n(P[i].l), txt_fonte_interface()) + 14;
    gfx_cor((GfxRect){ P[i].px, P[i].py + dy, w, 36 }, 0.5f, 1, 1, 1, 0.12f);
    pgTx(TXT_VOD_18M, P[i].n, P[i].px + 14, P[i].py + 18 + dy, PG_FG, 0, 0.66f);
    pgTx(TXT_VOD_18M, i18n(P[i].l), P[i].px + 32, P[i].py + 18 + dy, PG_FG, 0, 1);
  }
}
static int gtOpDoCap(int c) { int i; for (i = 0; i < GUIA_NENT; i++) if (GUIA_ENT[i].cap == c && GUIA_ENT[i].alvo >= 0 && pgPranchaDe(GUIA_ENT[i].alvo, uxValorAtual(GUIA_ENT[i].alvo))) return GUIA_ENT[i].alvo; return -1; }
static void gtVisualQuerer(void) {
  int e = gv.col == GC_INDICE || gv.col == GC_CHIP ? -1 : gv.ent, tipo = GV_NADA, op = -1;
  char b[160];
  float ar, ag, ab;
  if (e >= 0) { tipo = GUIA_ENT[e].visual; op = GUIA_ENT[e].alvo; gtIcone = GUIA_ENT[e].icone; }
  else if (gv.idx >= GI_CAP0) { tipo = guiaVisualCap(gv.idx - GI_CAP0); if (!tipo) op = gtOpDoCap(gv.idx - GI_CAP0); gtIcone = GUIA_CAPS[gv.idx - GI_CAP0].icone; }
  else tipo = gv.idx == GI_NOVO ? GV_VIDRO : GV_GUIA;
  if (tipo == GV_LAYOUTS) { tipo = GV_NADA; op = AJ_HOME_LAYOUT; }
  if (tipo == GV_FILEIRAS) { tipo = GV_NADA; op = -100; }
  gtTipoQuer = 3; gtVisCena = tipo;
  if (tipo) gtTipoQuer = 1;
  else if (op != -1) {
    if (op == -100) { memset(&gtVisE, 0, sizeof gtVisE); gtVisE.tipo = PV_A_FILEIRAS; gtVisE.liga = -1; gtVisE.H = PV_H21; }
    else pgPrevia(&gtVisE, op, uxValorAtual(op), PV_H21);
    if (gtVisE.tipo != PV_NADA) gtTipoQuer = 2;
  }
  ajustes_acento(&ar, &ag, &ab);
  snprintf(b, sizeof b, "%d.%d.%d.%d.%.0f.%d.%.0f.%.0f.%.0f.%u", gtTipoQuer, tipo, gtTipoQuer == 3 ? e : 0, (int)ajustes_idioma(), gtI.vh, ajVid(), ar * 255, ag * 255, ab * 255, gfx_ctx_geracao());
  gtVisQuer = pvMistura(2166136261u, b);
  if (gtTipoQuer == 2) gtVisQuer ^= pvChaveDe(&gtVisE) * 31u;
  gtVisEnt = e;
}
// Antes do primeiro retangulo do quadro: troca de alvo no meio do quadro custa caro.
static void gtPreparar(void) {
  float px = gfx_px_por_unidade() * triU(1), g0 = gfx_opacidade_grupo;
  static unsigned placa;
  unsigned cp = gfx_ctx_geracao() + (unsigned)(int)(px * 100) * 7919u + 1u;
  GtVis *v = &gtVs[1 - gtVc], *at = &gtVs[gtVc];
  gfx_opacidade_grupo = 1;
  if (placa != cp || !gtPlaca.fbo) {
    if (gfx_mini_alvo(&gtPlaca, (int)ceilf(GT_VIS_W * px * 0.5f), (int)ceilf(GT_VIS_H * px * 0.5f))) {
      gfx_mini_comecar(&gtPlaca, 0, 0, px * 0.5f);
      pvGradCena((GfxRect){ 0, 0, GT_VIS_W, GT_VIS_H }, 0, PV_HEX(50, 39, 71, 1), PV_HEX(20, 17, 29, 1));
      gfx_mini_terminar();
      placa = cp;
    }
  }
  if (gtVk < 1 || (at->chave == gtVisQuer && !(at->faltas && at->idade > 0.05f)) ||
      (at->chave && gtFocoT < 0.12f && !ajustes_animacoes_reduzidas())) { gfx_opacidade_grupo = g0; return; }   // o foco assenta antes
  v->tipo = gtTipoQuer; v->qual = gtVisCena; v->icone = gtIcone; v->faltas = 0;
  if (v->tipo == 1) {
    int f0 = ajCenaFaltas, tp = txt_pendentes;
    ajCenaFaltas = 0;
    if (gtVisCena == GV_GUIA) {
      if (gfx_mini_alvo(&v->cena, (int)ceilf(GT_VIS_W * px), (int)ceilf(gtI.vh * px))) {
        gfx_mini_comecar(&v->cena, 0, 0, px);
        pvGradCena((GfxRect){ 0, 0, GT_VIS_W, gtI.vh }, 0, PV_HEX(50, 39, 71, 1), PV_HEX(20, 17, 29, 1));
        gtEsquema(GT_VIS_W, gtI.vh);
        gfx_mini_terminar();
      }
    } else {
      GfxRect r = { 0, 0, 0, 0 };
      float w = GT_VIS_W - 56, h = gtI.vh - 56, x0 = 0, y0 = 0, larg = 1920;
      if (gtVisCena == GV_FONTES) { x0 = 1020; y0 = 40; larg = 860; }
      else if (gtVisCena == GV_ILHA) { y0 = 10; larg = 1140; }
      else if (gtVisCena == GV_N170_SPOT || gtVisCena == GV_N170_ILHA) { larg = N170_PREVIA_W; w = h * N170_PREVIA_W / N170_PREVIA_H; }
      else if (h > w * 9 / 16) h = w * 9 / 16; else w = h * 16 / 9;
      r.w = ceilf(w * px); r.h = ceilf(h * px);
      guiaSoAssar = 1;
      guiaMiniCena(&v->cena, gtVisCena, gtVisEnt, r, x0, y0, r.w / larg, 0, 0);
      guiaSoAssar = 0;
    }
    v->faltas = ajCenaFaltas + (txt_pendentes - tp);
    ajCenaFaltas = f0;
  } else if (v->tipo == 2) {
    v->esc = fminf((GT_VIS_W - 56) / PV_W, (gtI.vh - 56) / gtVisE.H) * triU(1);
    pvSemSelo = 1;
    v->pv.idade = 1;
    pvPrepararEsc(&v->pv, &gtVisE, gtVisQuer, v->esc);
    pvSemSelo = 0;
    v->faltas = v->pv.faltas;
  }
  if (at->chave == gtVisQuer && v->faltas) { at->idade = 0; gfx_opacidade_grupo = g0; return; }   // a arte que chega tarde troca de uma vez, por cima
  v->e = gtVisE; v->chave = gtVisQuer; v->idade = 0;
  gtVk = at->chave ? 0 : 1; gtVc = 1 - gtVc;
  gfx_opacidade_grupo = g0;
}
static void gtVisualUm(const GtVis *v, GfxRect r, float a) {
  if (!v->chave || a <= 0.004f) return;
  if (v->tipo == 1 && v->cena.fbo) {
    float px = gfx_px_por_unidade(), w = (float)v->cena.w / px, h = (float)v->cena.h / px;
    if (w > r.w - 4) gfx_mini_desenhar(&v->cena, r, triU(24), a);
    else gfx_mini_desenhar(&v->cena, (GfxRect){ r.x + (r.w - w) * 0.5f, r.y + (r.h - h) * 0.5f, w, h }, triU(16), a);
  } else if (v->tipo == 2) {
    float e0 = pvEsc;
    pvEsc = v->esc;
    pvMostrar(&v->pv, r.x + (r.w - PV_W * v->esc) * 0.5f, r.y + (r.h - v->e.H * v->esc) * 0.5f, v->e.H, 16 * triU(1) / fmaxf(0.1f, v->esc), a);
    pvEsc = e0;
  } else if (v->tipo == 3) {
    float cx = r.x + r.w * 0.5f, cy = r.y + r.h * 0.5f, d = triU(128);
    gfx_cor((GfxRect){ cx - d * 0.5f, cy - d * 0.5f, d, d }, 0.5f, 1, 1, 1, 0.09f * a);
    pgIcCor(v->icone, cx, cy, triU(56), PG_FG, 0.88f * a);
  }
}
static void gtVisual(GfxRect r) {
  const GtVis *v = &gtVs[gtVc];
  if (!(v->tipo == 1 && v->qual == GV_GUIA && gtVk >= 1)) gfx_mini_desenhar(&gtPlaca, r, triU(24), 1);
  // As duas cenas podem ter tamanhos diferentes: a velha so sai depois de a nova cobrir.
  if (gtVk < 1) gtVisualUm(&gtVs[1 - gtVc], r, 1 - pgSuave((gtVk - 0.3f) / 0.7f));
  gtVisualUm(v, r, gtVk >= 1 ? 1 : pgSuave(gtVk / 0.7f));
}

// --- O PONTEIRO ---------------------------------------------------------------------------------
static int gtPontOk(void) { return guiaAberto && !guiaExemplo && !gtB.aberta && !teclado_aberto(); }
static void gtPontIndice(int j, int b) { (void)b; if (!gtPontOk()) return; gv.idx = j; gv.col = GC_INDICE; }
static void gtPontEnt(int e, int b) { (void)b; if (!gtPontOk()) return; if (gv.idx == GI_BUSCA) gv.idx = gtUlt; gv.ent = e; gv.col = GC_LISTA; }
static void gtPontBotao(int i, int b) { (void)b; if (!gtPontOk() || gv.ent < 0) return; gv.col = GC_BOTOES; gv.botao = i; }
static void gtPontChip(int i, int b) { (void)i; (void)b; if (gtPontOk()) gv.col = GC_CHIP; }

// --- DESENHAR --------------------------------------------------------------------------------------
static void gtTitulo(const char *t, const char *sub, float a) {
  float x = pgDx() + triU(96), w = pgTx(TXT_VOD_40B, t, x, triU(63), PG_FG, triU(1100), a);
  if (sub) pgTx(TXT_VOD_22M, sub, x + w + triU(18), triU(63), PG_FG, triU(1560) - w, 0.66f * a);
}
static void gtDesenharIndice(int vivo, float a) {
  int j, naBusca = gtB.aberta;
  char n[16];
  GfxRect s = pgR(128, 265, 376, 1);
  gfx_cor(s, 0, 1, 1, 1, 0.12f * a);
  for (j = 0; j < GI_CAP0 + GUIA_NCAPS; j++) {
    GfxRect r = gtIdxLinha(j);
    int foco = vivo && !naBusca && gv.col == GC_INDICE && j == gv.idx, cor = naBusca ? j == GI_BUSCA : j == gtIdx();
    float yc = r.y + r.h * 0.5f, f = foco_vivo(gtDono, j, foco), fc = foco_vivo(gtDono + 1, j, cor), al = anim_mistura(j == GI_BUSCA ? 0.66f : 0.88f, 1, fmaxf(f, fc));
    const char *t = j == GI_BUSCA ? "Buscar no guia" : j == GI_NOVO ? "Novo na 2.0" : GUIA_CAPS[j - GI_CAP0].titulo;
    const char *ic = j == GI_BUSCA ? "aj_search" : j == GI_NOVO ? "aj_sparkles" : GUIA_CAPS[j - GI_CAP0].icone;
    float fim = r.x + r.w - triU(20), larg = fim - r.x - triU(54);
    if (f > 0.004f) pgFocoNeutro(r, triU(16), f * a);
    if (cor && !naBusca && f < 0.99f) gfx_cor((GfxRect){ r.x + triU(3), yc - 2.5f, 5, 5 }, 0.5f, 1, 1, 1, (1 - f) * fc * a);
    pgIcCor(ic, r.x + triU(31), yc, 24, PG_FG, al * a);
    if (j != GI_BUSCA) {
      snprintf(n, sizeof n, "%d", j == GI_NOVO ? guiaNovos() : guiaNoCap(j - GI_CAP0));
      larg -= pgTxD(j == GI_NOVO ? TXT_VOD_16B : TXT_VOD_16M, n, fim, yc, PG_FG, 0, (j == GI_NOVO ? 0.88f : 0.66f) * a) + triU(12);
    }
    pgTx(fc > 0.5f ? TXT_VOD_22B : TXT_VOD_22M, i18n(t), r.x + triU(54), yc, PG_FG, larg, al * a);
    if (vivo && a > 0.9f) ponteiro_alvo(r.x, r.y, r.w, r.h, gtPontIndice, NULL, j, 0);
  }
}
static void gtListaCorpo(const GtLista *L, float rol, int vivo, float a, float dy) {
  GfxRect fr = gtListaR();
  float topo = fr.y + triU(90), base = fr.y + fr.h - triU(16), y0 = fr.y + triU(99) - triU(rol) + dy, x = fr.x + triU(16), w = fr.w - triU(32);
  char s[160];
  int i;
  snprintf(s, sizeof s, i18n("%d recursos"), L->idx == GI_NOVO ? guiaNovos() : guiaNoCap(L->idx - GI_CAP0));
  pgTx(TXT_VOD_28B, i18n(L->idx == GI_NOVO ? "Novo na 2.0" : GUIA_CAPS[L->idx - GI_CAP0].titulo), fr.x + triU(36), fr.y + triU(45) + dy, PG_FG, fr.w - triU(72), a);
  pgTx(TXT_VOD_16M, s, fr.x + triU(36), fr.y + triU(76) + dy, PG_FG, fr.w - triU(72), 0.66f * a);
  gfx_recorte(fr.x, topo, fr.w, base - topo);
  for (i = 0; i < L->n; i++) {
    float y = y0 + triU(L->y[i]);
    if (L->it[i] < 0) {
      int c = -1 - L->it[i];
      if (y + triU(40) < topo || y > base) continue;
      snprintf(s, sizeof s, "%d", guiaNovosNoCap(c));
      pgTx(TXT_VOD_16M, i18n(GUIA_CAPS[c].titulo), x + triU(20), y + triU(22), PG_FG, w - triU(100), 0.66f * a);
      pgTxD(TXT_VOD_16M, s, x + w - triU(20), y + triU(22), PG_FG, 0, 0.66f * a);
      continue;
    }
    { GfxRect r = { x, y, w, triU(64) };
      int foco = vivo && !gtB.aberta && gv.col == GC_LISTA && L->it[i] == gv.ent, sel = gv.col == GC_BOTOES && L->it[i] == gv.ent;
      float f = vivo ? foco_vivo(gtDono + 2, L->it[i], foco) : 0;
      if (y + r.h < topo || y > base) continue;
      if (f > 0.004f) pgFocoNeutro(r, triU(16), f * a);
      pgTx(sel ? TXT_VOD_22B : TXT_VOD_22M, i18n(GUIA_ENT[L->it[i]].titulo), x + triU(20), y + r.h * 0.5f, PG_FG, w - triU(40), (foco || sel || gv.col != GC_BOTOES ? 1.0f : 0.88f) * a);
      if (vivo && a > 0.9f) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, topo, base, gtPontEnt, NULL, L->it[i], 0); }
  }
  gfx_sem_recorte();
}
static void gtDesenharLista(int vivo, float a) {
  float t = gtLk >= 1 ? 1 : pgEntraT(gtLk);
  if (gtLk < 1) gtListaCorpo(&gtLAnt, gtLAntRol, 0, a * gtLAntA * pgSaiT(gtLk), 0);
  gtListaCorpo(&gtL, gtRol, vivo, a * t * (gtPend && gtL.idx == gtIdx() ? 1 : gtDim), ajustes_animacoes_reduzidas() ? 0 : 12 * (1 - t));
}
static float gtDicaDesenhar(const AjDica *d, float x, float yc, float a) {
  const char *k = i18n(d->k), *l = i18n(d->l);
  float kw = (float)txt_largura_familia(TXT_VOD_16M, k, txt_fonte_interface()), w = fmaxf(34, kw + 18);
  GfxRect r = { x, yc - 15, w, 30 };
  ajNeutro(r, 15, 0.09f, AJ_CHIP_SOL, a);
  pgTx(TXT_VOD_16M, k, x + (w - kw) * 0.5f, yc, PG_FG, 0, a);
  return w + 10 + pgTx(TXT_VOD_16M, l, x + w + 10, yc, PG_FG, 0, 0.66f * a) + 18;
}
// O que os dois textos tem de igual no mesmo lugar nao pisca: so o novo desenha, inteiro.
static void gtInspTexto(const GtInsp *q, const GtInsp *o, int vivo, float a, float k, float dy, int sai) {
  GfxRect m = gtInspR();
  int i, dicas = o && o->ndc == q->ndc, onde = o && o->no && q->no && o->yOnde == q->yOnde, cap = o && o->yKick == q->yKick && !strcmp(o->kick, q->kick);
  float x = m.x + triU(36), w = m.w - triU(72), y0 = m.y + dy, at = a * k, fixo = sai ? 0 : a;
  for (i = 0; dicas && i < q->ndc; i++) dicas = !strcmp(o->d[i].k, q->d[i].k) && !strcmp(o->d[i].l, q->d[i].l);
  pgTx(TXT_VOD_16M, q->kick, x, (cap ? m.y : y0) + triU(q->yKick), PG_FG, w, 0.66f * (cap ? fixo : at));
  for (i = 0; i < q->nt; i++) pgTx(TXT_VOD_28B, q->tit[i], x, y0 + triU(q->yTit + 34 * i), PG_FG, 0, at);
  for (i = 0; i < q->nd; i++) pgTx(TXT_VOD_21R, q->desc[i], x, y0 + triU(q->yDesc + 29.4f * i), PG_FG, 0, 0.88f * at);
  if (q->no) {
    float yo = onde ? m.y : y0, ao = onde ? fixo : at;
    gfx_cor((GfxRect){ x, yo + triU(q->yFio), w, 1 }, 0, 1, 1, 1, 0.12f * ao);
    pgTx(TXT_VOD_16M, i18n("Onde fica"), x, yo + triU(q->yOnde), PG_FG, w, 0.66f * ao);
    for (i = 0; i < q->no; i++) pgTx(TXT_VOD_22M, q->onde[i], x, y0 + triU(q->yOnde + 30 + 30 * i), PG_FG, 0, at);
  }
  for (i = 0; i < q->nf; i++) {
    pgTx(TXT_VOD_16M, q->fr[i], x, y0 + triU(q->yOnde + 36 * i), PG_FG, triU(190), 0.66f * at);
    pgTx(TXT_VOD_22M, q->fv[i], x + triU(200), y0 + triU(q->yOnde + 36 * i), PG_FG, 0, at);
  }
  if (q->nb && q->ent >= 0) {
    float g0 = gfx_opacidade_grupo, bx = x - triU(q->icones ? 20 : 26) * (1 - foco_vivo(gtDono + 3, 100, vivo && gv.col == GC_BOTOES));
    gfx_opacidade_grupo = g0 * at;
    for (i = 0; i < q->nb; i++) {
      float yb = y0 + triU(q->yBot), bw = pgPnPilula(bx, yb, q->icones ? gtBotIc(q->ent, q->b[i]) : NULL, gtBotRot(q->ent, q->b[i]), vivo && gv.col == GC_BOTOES && gv.botao == i, 0, sai ? 24 + i : 16 + i, 0);
      if (vivo && a > 0.9f && !gtPend) ponteiro_alvo(bx, yb, bw, triU(56), gtPontBotao, NULL, i, 0);
      bx += bw + 8;
    }
    gfx_opacidade_grupo = g0;
  }
  { float dx = x, ad = dicas ? fixo : at; for (i = 0; i < q->ndc && ad > 0.004f; i++) dx += gtDicaDesenhar(&q->d[i], dx, m.y + triU(838), ad); }
}
static void gtDesenharInspetor(int vivo, float a) {
  GfxRect m = gtInspR();
  int red = ajustes_animacoes_reduzidas(), tr = gtTx < 1 && gtIAnt.chave;
  float x = m.x + triU(36), w = m.w - triU(72), t = tr ? pgEntraT(gtTx) : 1, g0 = gfx_opacidade_grupo;
  gfx_opacidade_grupo = g0 * a;
  gtVisual((GfxRect){ x, m.y + triU(28), w, triU(tr && !red ? anim_mistura(gtIAnt.vh, gtI.vh, pgSuave(gtTx)) : gtI.vh) });
  gfx_opacidade_grupo = g0;
  if (tr && gtIAnt.ent == gtI.ent && gtI.ent >= 0) t = 1;   // so o rodape mudou
  else if (tr) gtInspTexto(&gtIAnt, &gtI, 0, a * gtIAntA, pgSaiT(gtTx), 0, 1);
  gtInspTexto(&gtI, tr ? &gtIAnt : NULL, vivo, a * gtDim, t, red ? 0 : 8 * (1 - t), 0);
  gfx_cor((GfxRect){ x, m.y + triU(805), w, 1 }, 0, 1, 1, 1, 0.12f * a);
}
static void gtFundo(int quem, float a) {
  if (a < 0.99f) fundo_desenhar_modo(FUNDO_FROST, (GfxRect){ 0, 0, NV_VTELA_W, NV_VTELA_H }, 0.0f, ajFundoArte(), a);
  pgBaseQuem = quem;
  if (a >= 0.99f && pgBaseUsar()) return;
  if (a >= 0.99f) ajFundo();
  if (quem == 1) { pgIlhaMat(gtIdxR(), 36, a); pgIlhaMat(gtListaR(), 36, a); pgIlhaMat(gtInspR(), 36, a); }
  if (a >= 0.99f) pgBaseGuardar();
}
static void guiaTvDesenhar(float a) {
  int vivo = guiaAberto && !guiaExemplo;
  char sub[120];
  float g0 = gfx_opacidade_grupo;
  if (guiaAberto) { gtMontarLista(); gtMontarInsp(); gtVisualQuerer(); gtPreparar(); }
  gtFundo(1, a);
  a = pgSobreA(a);
  if (guiaExemplo) gfx_opacidade_grupo = g0 * 0.16f;
  if (gtL.idx == GI_NOVO) snprintf(sub, sizeof sub, "%s", i18n("Novo na 2.0"));
  else snprintf(sub, sizeof sub, i18n("Capítulo %d de %d"), gtL.idx - GI_CAP0 + 1, GUIA_NCAPS);
  gtTitulo(i18n("Guia de uso"), sub, a);
  if (gv.daNov) {
    float bx = triXFim() - triU(230) - pgPnLarg("", "Voltar às novidades");
    int f = vivo && gv.col == GC_CHIP;
    float bw = pgPnPilula(bx, triU(35), "aj_corner-up-left", "Voltar às novidades", f, 0, 32, 0);
    if (vivo) ponteiro_alvo(bx, triU(35), bw, triU(56), gtPontChip, NULL, 0, 0);
  }
  gtDesenharIndice(vivo, a);
  gtDesenharLista(vivo, a);
  gtDesenharInspetor(vivo, a);
  gfx_opacidade_grupo = g0;
  if (guiaExemplo) guiaDesenharExemplo();
  if (gtB.aberta) ajFolhaPedir(AF_GUIA, gtB.txt[0] != 0);
}
static void guiaTvAtualizar(float dt) {
  int red = ajustes_animacoes_reduzidas();
  guiaVis = red ? pgRampa(guiaVis, (float)guiaAberto, dt, PG_RED_MS) : pgMola(&guiaVisV, guiaVis, (float)guiaAberto, dt, PG_W_SOBRE);
  if (!guiaAberto) {
    gtB.aberta = 0;
    if (guiaVis < 0.01f) {
      if (gtPlaca.fbo || gtI.chave) {
        int i;
        for (i = 0; i < 2; i++) { gfx_mini_liberar(&gtVs[i].cena); gfx_mini_liberar(&gtVs[i].pv.mini); }
        gfx_mini_liberar(&gtPlaca); gfx_mini_liberar(&guiaMiniEx);
        memset(gtVs, 0, sizeof gtVs); gtI.chave = gtIAnt.chave = 0; gtL.feita = 0; gtTx = gtLk = gtVk = gtDim = 1; gtPend = 0; gtFocoViu = 0;
      }
      guiaVis = guiaVisV = 0;
    }
    return;
  }
  if (gv.idx >= GI_CAP0) gtUlt = gv.idx;
  gtFocoT += dt;
  { int k = gv.idx * 10000 + (gv.col == GC_INDICE ? 0 : gv.ent + 2) + 1;   // tecla presa: so o foco anda, o texto espera
    if (k != gtFocoViu) { gtSegura = !red && gtFocoViu && gtFocoT < PG_SEGURA_S; gtPend = !red && gtFocoViu; gtFocoT = gtFocoViu ? 0 : 1; gtFocoViu = k; }
    if (gtPend && (gtFocoT >= pgEspera(gtSegura) || gv.col == GC_BOTOES)) gtPend = gtSegura = 0; }
  gtDim = triClamp(gtDim + (gtPend && gtSegura ? -dt : dt) * 1000.0f / 160.0f, 0.4f, 1);
  gtMontarLista();
  { float passo = dt * 1000.0f / (red ? PG_RED_MS : (float)NV_MOTION_SETTINGS_SCENE_MS);
    int i; gtTx = fminf(1, gtTx + passo); gtLk = fminf(1, gtLk + passo); gtVk = fminf(1, gtVk + dt * 1000.0f / (red ? PG_RED_MS : 200.0f));
    for (i = 0; i < 2; i++) { gtVs[i].idade += dt; gtVs[i].pv.idade += dt; } }
  { float alvo = gtRol, jan = 880 - 99 - 16, max = fmaxf(0, gtL.total - jan);
    int i;
    for (i = 0; i < gtL.n; i++) if (gtL.it[i] == gv.ent && gv.col != GC_INDICE) {
      float y = gtL.y[i];
      if (y - GT_LINHA < gtRolAlvo) gtRolAlvo = y - GT_LINHA;
      if (y + 2 * GT_LINHA > gtRolAlvo + jan) gtRolAlvo = y + 2 * GT_LINHA - jan;
    }
    if (gv.col == GC_INDICE) gtRolAlvo = 0;
    gtRolAlvo = alvo = anim_clamp(gtRolAlvo, 0, max);
    gtRol = red ? alvo : anim_mola2(&gtRolV, gtRol, alvo, dt, 14.0f); }
  if (guiaExemplo) {
    float dur = guiaExemplo == GX_N170_SPOT ? 9.0f : guiaExemplo == GX_N170_ILHA ? 13.2f : 4.6f;
    guiaExT += dt;
    if (guiaExT > dur) guiaExT = 0;
  }
}

// --- BUSCAR NO GUIA (S-11, S-29) ----------------------------------------------------------------------
static void gtBuscar(void) {
  int i;
  gtB.n = gtB.na = 0;
  if (!gtB.txt[0]) { for (i = 0; i < GUIA_NENT; i++) if (GUIA_ENT[i].novo) gtB.res[gtB.n++] = i; return; }
  gtB.n = ajustes_guia_buscar(gtB.txt, gtB.res, GUIA_NENT);
  if (!afBR) afBR = calloc(AF_BUSCA_MAX, sizeof *afBR);
  if (afBR) gtB.na = ajustes_buscar(gtB.txt, afBR, 20);
}
static void gtBuscaAbrir(void) { gtB.txt[0] = 0; gtB.foco = 0; gtB.digita = 0; gtBuscar(); gtB.aberta = 1; afSujo = 1; }
static void gtBuscaVoltar(void) {   // de um ajuste aberto pela busca
  guiaAbrir(0);
  if (!guiaAberto) return;
  gv.idx = GI_BUSCA; gtBuscar(); gtB.aberta = 1; afSujo = 1;
}
static int gtFalar(void) { return teclado_voz_disponivel(); }
static int gtAcoes(void) { return gtFalar() + celb_digitar_disponivel(); }
static void gtDigitar(int modo) {   // 0 letras, 1 voz, 2 celular
  gtB.digita = 1;
  teclado_abrir_com("Buscar no guia", "Digite o nome de um recurso", 40, AF_ALFA_FRASE, gtB.txt);
  teclado_aceitar_utf8(1);
  teclado_permitir_vazio(1);
  if (modo == 1) teclado_voz_abrir();
  else if (modo == 2) teclado_celular_abrir();
}
static int gtBuscaTeclado(int r) {
  if (!gtB.digita || r == TECLADO_NADA) return 0;
  gtB.digita = 0;
  if (r == TECLADO_PRONTO) { snprintf(gtB.txt, sizeof gtB.txt, "%s", teclado_texto()); gtBuscar(); gtB.foco = gtB.txt[0] && gtB.n + gtB.na ? 1 : 0; }
  teclado_esquecer(); afSujo = 1;
  return 1;
}
static void gtBuscaEvento(SDL_Keycode k) {
  int n = gtB.n + gtB.na, ac = gtAcoes();
  if (uxVoltar(k)) { gtB.aberta = 0; return; }
  if (k == SDLK_UP) { if (gtB.foco > n) gtB.foco = n; else if (gtB.foco > 0) gtB.foco--; return; }
  if (k == SDLK_DOWN) { if (gtB.foco < n || (gtB.foco == n && ac)) gtB.foco++; return; }
  if (k == SDLK_LEFT && gtB.foco == n + 2) { gtB.foco--; return; }
  if (k == SDLK_RIGHT && gtB.foco == n + 1 && ac > 1) { gtB.foco++; return; }
  if (!uxOk(k)) return;
  if (gtB.foco == 0) gtDigitar(0);
  else if (gtB.foco > n) gtDigitar(gtB.foco == n + 1 && gtFalar() ? 1 : 2);
  else if (gtB.foco <= gtB.n) { int e = gtB.res[gtB.foco - 1]; gtB.aberta = 0; ajustes_guia_ir(e); }
  else { AjusteBuscaResultado *r = &afBR[gtB.foco - 1 - gtB.n]; gtB.aberta = 0; guiaFechar(); afIrPara(r->op, r->subacao, 3); }
}
static float gtAcaoBotao(TfCena *c, float x, float y, const char *rot, const char *ic, int foco, int i) {
  float w = 22 + 24 + 12 + tfLargura(foco ? TXT_VOD_22B : TXT_VOD_22M, rot) + 22;
  if (foco) tfFoco(c, TFF_LINHA, (GfxRect){ x, y, w, 56 }, 28);
  tfAlvo(c, (GfxRect){ x, y, w, 56 }, afPontFocar, NULL, i, 0);
  tfIcone(c, ic, x + 31, y + 28, 24, AF_FG);
  tfTexto(c, foco ? TXT_VOD_22B : TXT_VOD_22M, rot, x + 52, y + 28, 0, AF_FG, TF_ESQ);
  return w;
}
static void afMontarGuia(void) {
  TfCena *c = tfMontar(&ajFolha, AF_GUIA, gtB.txt[0] != 0, TF_CURTA, i18n("Buscar no guia"), 0);
  GfxRect cp = { 32, 72, c->w - 64, 64 };
  int n = gtB.n + gtB.na, i, ac = gtAcoes();
  float y = 179, jan, total, cab = gtB.na && gtB.n ? 46 : 0;
  char t[340];
  if (gtB.foco == 0) tfFoco(c, TFF_LINHA, cp, 32); else tfRet(c, cp, 32, ajustes_vidro() ? NV_C_GLASS_KEY : NV_C_SOLID_KEY);
  tfAlvo(c, cp, afPontFocar, NULL, 0, 0);
  tfIcone(c, "aj_search", 66, 104, 24, AF_FG);
  tfTexto(c, TXT_VOD_22M, gtB.txt[0] ? gtB.txt : i18n("Digite o nome de um recurso"), 93, 104, c->w - 93 - 56, gtB.txt[0] ? AF_FG : AF_66, TF_ESQ);
  if (!gtB.txt[0]) snprintf(t, sizeof t, "%s · ", i18n("Novo na 2.0"));
  else if (gtB.n) snprintf(t, sizeof t, "%s · ", i18n("Guia de uso"));
  else if (gtB.na) snprintf(t, sizeof t, "%s", i18n("Ajustes"));
  else snprintf(t, sizeof t, "%s", i18n("Nenhum recurso com esse nome."));
  if (gtB.n) { size_t u = strlen(t); snprintf(t + u, sizeof t - u, i18n(gtB.n == 1 ? "%d recurso" : "%d recursos"), gtB.n); }
  tfTexto(c, TXT_VOD_16M, t, 32, 158, c->w - 64, AF_66, TF_ESQ);
  total = n ? n * 84 - 12 + cab : 0;
  jan = fminf(fminf(total, 7 * 84 - 12), tfMaxH(&ajFolha) - y - (ac ? 107 : 24));
  if (n) {
    tfRolaIni(c, y, y + jan);
    for (i = 0; i < n; i++) {
      float yl = y + 84 * i + (i >= gtB.n ? cab : 0);
      if (i == gtB.n && cab) tfTexto(c, TXT_VOD_16M, i18n("Ajustes"), 32, yl - 24, 400, AF_66, TF_ESQ);
      if (i < gtB.n) afLinha(c, yl, 72, gtB.foco == i + 1, GUIA_ENT[gtB.res[i]].icone, i18n(GUIA_ENT[gtB.res[i]].titulo), i18n(GUIA_CAPS[GUIA_ENT[gtB.res[i]].cap].titulo), "", 0, i + 1);
      else afLinha(c, yl, 72, gtB.foco == i + 1, "aj_corner-down-right", afBR[i - gtB.n].titulo, afBR[i - gtB.n].caminho, afBR[i - gtB.n].valor, 0, i + 1);
    }
    tfRolaFim(c, total);
    y += jan;
  }
  if (ac) {
    float x = 32;
    i = n + 1; y += n ? 19 : 0;
    if (gtFalar()) x += gtAcaoBotao(c, x, y, i18n("Falar"), "aj_mic", gtB.foco == i, i) + 8, i++;
    if (celb_digitar_disponivel()) gtAcaoBotao(c, x, y, i18n("Digitar pelo celular"), "aj_smartphone", gtB.foco == i, i);
    y += 56 + 32;
  } else y += 24;
  tfPronta(&ajFolha, y);
}

// --- AS TECLAS ------------------------------------------------------------------------------------------
static void guiaTvEvento(const SDL_Event *e) {
  SDL_Keycode k;
  int ok, i, n, at = -1;
  if (teclado_aberto()) { teclado_evento(e); return; }
  if (!e || e->type != SDL_KEYDOWN) return;
  k = e->key.keysym.sym; ok = uxOk(k) || k == SDLK_SPACE;
  if (gtB.aberta) { gtBuscaEvento(guiaVoltar(k, e) ? SDLK_ESCAPE : k); return; }
  if (guiaExemplo) { if (guiaVoltar(k, e) || ok) guiaExemplo = 0; return; }
  if (guiaVoltar(k, e)) { guiaSair(); return; }
  switch (gv.col) {
    case GC_INDICE:
      if (k == SDLK_UP && gv.idx > 0) gv.idx--;
      else if (k == SDLK_UP && gv.daNov) gv.col = GC_CHIP;
      else if (k == SDLK_DOWN && gv.idx < GI_CAP0 + GUIA_NCAPS - 1) gv.idx++;
      else if (ok && gv.idx == GI_BUSCA) gtBuscaAbrir();
      else if (k == SDLK_RIGHT || ok) { if (gv.idx == GI_BUSCA) gv.idx = gtUlt; gv.col = GC_LISTA; gv.ent = guiaPrimeira(gv.idx); if (gtL.idx == gv.idx) gtRolAlvo = 0; }
      break;
    case GC_CHIP:
      if (ok) guiaSair();
      else if (k == SDLK_DOWN || k == SDLK_LEFT) { gv.col = gv.ent >= 0 && k == SDLK_DOWN ? GC_LISTA : GC_INDICE; }
      break;
    case GC_LISTA:
      gtMontarLista();
      for (i = 0; i < gtL.n; i++) if (gtL.it[i] == gv.ent) at = i;
      if (k == SDLK_UP) { for (i = at - 1; i >= 0 && gtL.it[i] < 0; i--) {} if (i >= 0) gv.ent = gtL.it[i]; else if (gv.daNov) gv.col = GC_CHIP; }
      else if (k == SDLK_DOWN) { for (i = at + 1; i < gtL.n && gtL.it[i] < 0; i++) {} if (i < gtL.n) gv.ent = gtL.it[i]; }
      else if (k == SDLK_LEFT) gv.col = GC_INDICE;
      else if ((k == SDLK_RIGHT || ok) && guiaBotoes(gv.ent, gtI.b)) { gv.col = GC_BOTOES; gv.botao = 0; }
      break;
    case GC_BOTOES: {
      int bs[3];
      n = guiaBotoes(gv.ent, bs);
      if (ok) { guiaAgir(gv.botao); return; }
      if (k == SDLK_LEFT) { if (gv.botao > 0) gv.botao--; else gv.col = GC_LISTA; }
      else if (k == SDLK_RIGHT && gv.botao < n - 1) gv.botao++;
      else if (k == SDLK_UP) gv.col = GC_LISTA;
    } break;
    default: break;
  }
}

// --- O QUE O NUVIO FAZ? (S-06) -----------------------------------------------------------------------------
#define TT_CAB   96.0f     // primeira coluna
#define TT_PASSO 438.0f
#define TT_LIN   432.0f
#define TT_TOPO  200.0f    // embaixo da barra do Sense
#define TT_W     414.0f
#define TT_H     412.0f
#define TT_TX    370.0f    // o texto do cartao
#define TT_ARW   394.0f    // a moldura da previa
#define TT_ARH   214.0f
enum { TT_SLOTS = 12 };
static struct { char tit[2][300], tx[3][300]; const char *rot; int nt, nx, lig; } tt[TOUR_N];
static PvCena ttC[TT_SLOTS];
static int ttDe[TT_SLOTS], ttIdi = -1;
static float ttA[TT_SLOTS];
static void ttMontar(void) {
  static int vez;
  int i, novo = ttIdi != (int)ajustes_idioma();
  if (!novo && ++vez % 30) return;
  ttIdi = (int)ajustes_idioma();
  for (i = 0; i < TOUR_N; i++) {
    int op = TOUR[i].op;
    tt[i].lig = tourLigada(i);
    tt[i].rot = op < 0 ? "Escolher" : op == AJ_PERFIL_ATIVO ? "Criar perfil" : op == AJ_XTREAM_SERVIDOR ? "Conectar" :
      op == AJ_FONTE_PRIORIDADE || tt[i].lig ? "Configurar" : op == AJ_RELOGIO ? "Ver como" : "Ligar agora";
    if (!novo) continue;
    tt[i].nt = pgQuebrar(TXT_VOD_28B, pgTexto(TOUR[i].curto ? TOUR[i].curto : TOUR[i].tit, TOUR[i].tit), triU(TT_TX), tt[i].tit, 2);
    tt[i].nx = pgQuebrar(TXT_VOD_21R, pgTexto(TOUR[i].txCurto ? TOUR[i].txCurto : TOUR[i].txt, TOUR[i].txt), triU(TT_TX), tt[i].tx, tt[i].nt > 1 ? 1 : 2);
  }
}
// Uma miniatura por quadro: a mesma cena que a pagina da opcao mostra no inspetor.
static void ttPreparar(void) {
  int l, i, ini = tourTopo * TOUR_COLS;
  for (l = 0; l < 3 * TOUR_COLS; l++) {
    PvEst e;
    unsigned ch;
    int op, s;
    i = ini + l;
    if (i >= TOUR_N) break;
    if (TOUR[i].img) continue;   // tem imagem propria
    s = i % TT_SLOTS; op = TOUR[i].op;
    if (op < 0 || op == AJ_PERFIL_ATIVO || op == AJ_PERFIL_PESQ) { memset(&e, 0, sizeof e); e.tipo = PV_A_PERFIS; e.op = op == AJ_PERFIL_ATIVO ? 0 : -3; e.liga = -1; e.H = PV_H21; }
    else pgPrevia(&e, op == AJ_XTREAM_SERVIDOR ? AJ_IPTV_ACOES : op, op == AJ_XTREAM_SERVIDOR ? 0 : uxValorAtual(op), PV_H21);
    if (op == AJ_XTREAM_SERVIDOR) { e.tipo = PV_A_GUIA; e.pg = 0; }
    if (!e.peca) e.H = PV_W * TT_ARH / TT_ARW;   // a peca tem a propria proporcao; a cena enche a moldura
    ch = pvChaveDe(&e) + (unsigned)i;
    if (ttDe[s] == i + 1 && ttC[s].pronta && ttC[s].chave == ch && !(ttC[s].faltas && ttC[s].idade > 0.05f)) continue;
    if (ttDe[s] != i + 1) { ttA[s] = ajustes_animacoes_reduzidas() ? 1 : 0; ttDe[s] = i + 1; ttC[s].pronta = 0; }
    pvSemSelo = 1;
    if (e.tipo == PV_NADA) {   // sem pagina propria: a cena do cartao
      float esc = gfx_px_por_unidade() * triU(TT_ARW) / PV_W, H = PV_W * TT_ARH / TT_ARW;
      PvCena *c = &ttC[s];
      if (gfx_mini_alvo(&c->mini, (int)ceilf(PV_W * esc), (int)ceilf(H * esc))) {
        int f0 = ajCenaFaltas, tp = txt_pendentes;
        float g0 = gfx_opacidade_grupo;
        ajCenaFaltas = 0; gfx_opacidade_grupo = 1;
        gfx_mini_comecar(&c->mini, 0, 0, esc);
        pvGradCena((GfxRect){ 0, 0, PV_W, H }, 0, PV_HEX(46, 74, 107, 1), pvEscuro(PV_HEX(46, 74, 107, 1)));
        tourPrevia(op, (GfxRect){ 60, 26, PV_W - 120, H - 52 }, 0, 1);
        gfx_mini_terminar();
        c->faltas = ajCenaFaltas + (txt_pendentes - tp); c->idade = 0; c->chave = ch; c->pronta = 1; c->H = H;
        ajCenaFaltas = f0; gfx_opacidade_grupo = g0;
      }
    } else pvPrepararEsc(&ttC[s], &e, ch, triU(e.peca ? TT_ARH / e.H : TT_ARW / PV_W));
    pvSemSelo = 0;
    return;
  }
}
static int ttSangra(int op) { return op == AJ_SEEKR_LIGADO || op == AJ_RELOGIO || op == AJ_TEMA || op == AJ_PAUSA_AMBIENTE; }
// O cartao: a previa na proporcao dela, o nome, uma frase, e no pe o estado, que vira os
// botoes com o foco. O cartao inteiro sobe; nada tem contorno.
static void ttCartao(int i, float x, float y, float topo, float base, float a) {
  int disp = tourDisponivel(i), s = i % TT_SLOTS, k, novo = tourNovo(i);
  float f = tourPerg ? 0 : tourFocoA[i], ix, al;
  if (!tourPerg && !ajustes_foco_branco()) a *= anim_mistura(R2A_CARTAO, 1, triClamp(f, 0, 1));   // Discreto: o foco cresce e os outros apagam
  ix = x + triU(22); al = disp ? a : 0.42f * a;
  GfxRect c = { x, y, triU(TT_W), triU(TT_H) }, r = { x + triU(10), y + triU(10), triU(TT_ARW), triU(TT_ARH) };
  float sai = triClamp(1 - f / 0.4f, 0, 1), entra = triClamp((f - 0.3f) / 0.7f, 0, 1), yp = y + triU(368);   // o estado e os botoes moram no mesmo lugar
  if (!ajustes_animacoes_reduzidas()) gfx_transformar(c.x + c.w * 0.5f, c.y + c.h * 0.5f, tfCresce(c, f), 0, -NV_MV_FOCO_LIFT * f);
  acNeutraFunda(c, triU(28) / c.h, a);
  if (f > 0.004f && ajustes_foco_branco()) gfx_cor(c, triU(28) / c.h, 1, 1, 1, 0.16f * f * a);
  if (!TOUR[i].img) gfx_degrade(r, triU(20), 0, 2, (const float[2]){ 0, 1 }, (const unsigned[2]){ (NV_C_AJ_PECA_FUNDO_1 & ~255u) | (unsigned)(255 * a), (NV_C_AJ_PECA_FUNDO_2 & ~255u) | (unsigned)(255 * a) });
  if (TOUR[i].img) {   // a cena gerada para a funcao, na proporcao exata da moldura
    char rel[80], cam[1100];
    snprintf(rel, sizeof rel, "ajustes/tour/%s.jpg", TOUR[i].img);
    gfx_arte_caminho(rel, cam, sizeof cam);
    ajImg(cam, r, triU(20), al * (0.90f + 0.10f * f));
  } else if (ttDe[s] == i + 1 && ttC[s].pronta) {
    int peca = ttC[s].tipo >= 1000;
    GfxRect q = r;
    if (peca && !ttSangra(TOUR[i].op)) { q.w = r.h * 1.6f; q.x = r.x + (r.w - q.w) * 0.5f; }
    else if (peca) {   // a cena vai ate a borda: enche a moldura e corta em cima e embaixo
      GfxRecorteAnt ant = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
      q.h = r.w / 1.6f; q.y = r.y + (r.h - q.h) * 0.5f;
      gfx_mini_desenhar(&ttC[s].mini, q, 0, al * ttA[s]);
      gfx_recorte_voltar(ant); q.w = 0;
    }
    if (q.w > 0) gfx_mini_desenhar(&ttC[s].mini, q, peca ? 0 : triU(20), al * ttA[s]);
  }
  for (k = 0; k < tt[i].nt; k++) pgTx(TXT_VOD_28B, tt[i].tit[k], ix, y + triU(255 + 32 * k), PG_FG, 0, al);
  for (k = 0; k < tt[i].nx; k++) pgTx(TXT_VOD_21R, tt[i].tx[k], ix, y + triU(293 + 27 * k + (tt[i].nt - 1) * 32), PG_FG, 0, 0.80f * al);
  if (!disp) {   // so le: o foco marca o cartao, mas nao ha o que ligar
    pgIcCor("aj_lock", ix + triU(10), yp, 20, PG_FG, 0.66f * a);
    pgTx(TXT_AJ_18, i18n("Não disponível nesta TV"), ix + triU(30), yp, PG_FG, triU(TT_TX) - 30, 0.80f * a);
  } else if (sai > 0.01f) {
    gfx_cor((GfxRect){ ix, yp - 5, 10, 10 }, 0.5f, GFX_TOK_RGB(tt[i].lig ? NV_C_PRESSURE_OK : NV_C_GLASS_FG), (tt[i].lig ? 1.0f : 0.38f) * al * sai);
    pgTx(TXT_AJ_18, i18n(tt[i].lig ? "Ligado" : "Desligado"), ix + 20, yp, PG_FG, triU(TT_TX), (tt[i].lig ? 1.0f : 0.66f) * al * sai);
    if (novo) { const char *t = i18n("NOVO"); pgTxD(TXT_AJ_16B, t, x + triU(TT_W - 22), yp, PG_FG, 120, 0.80f * al * sai); }
  }
  if (disp && f > 0.01f) {
    const char *t[2] = { i18n(tt[i].rot), i18n("Onde fica") };
    float xb = ix - 4, w[2], yb = yp - triU(26), folga = 0;
    for (k = 0; k < 2; k++) w[k] = 40 + (float)txt_largura_familia(TXT_G21B, t[k], txt_fonte_interface());
    if (w[0] + w[1] + 10 > triU(TT_TX) + 8) { folga = (triU(TT_TX) - 2) * 0.5f; w[0] = w[1] = folga; }
    for (k = 0; k < 2; k++) {
      float fb = foco_vivo(&tourBtn, k, tourBtn == k), tw = fminf((float)txt_largura_familia(TXT_G21B, t[k], txt_fonte_interface()), w[k] - 20);
      GfxRect b = { xb, yb, w[k], triU(52) };
      gfx_cor(b, triU(17) / b.h, 1, 1, 1, 0.11f * (1 - fb) * f * al);
      if (fb > 0.004f) foco_papel(b, triU(17), fb * f * al);
      pgTx(TXT_G21B, t[k], xb + (w[k] - tw) * 0.5f, yb + triU(26), PG_RGB(pgMist(PG_COR(PG_FG), PG_COR(GFX_TOK_BYTES(foco_tinta())), pgTinta(fb))), w[k] - 20, entra * al);
      if (tourAberto && !seOn && i == tourFoco && a > 0.9f) ponteiro_alvo_faixa(xb, yb, w[k], triU(52), topo, base, tourPontFoco, NULL, i, k);
      xb += w[k] + 10;
    }
  }
  if (!ajustes_animacoes_reduzidas()) gfx_sem_transformar();
  if (tourAberto && !seOn && (i != tourFoco || tourPerg) && a > 0.9f) ponteiro_alvo_faixa(x, y, triU(TT_W), triU(TT_H), topo, base, tourPontFoco, NULL, i, 0);
}
static void tourTvDesenhar(float a) {
  char q[96];
  int red = ajustes_animacoes_reduzidas(), i;
  float dy = red ? 0 : (1 - a) * 28, topo = triU(TT_TOPO) + dy, base = (float)NV_VTELA_H, k = red ? seA : pgSuave(seA), g;
  ttMontar();
  if (k < 1) ttPreparar();
  sePreparar();
  gtFundo(2, a);
  a = pgSobreA(a);
  snprintf(q, sizeof q, i18n("%d de %d funções ligadas"), tourLigadas(), TOUR_N);
  g = triClamp(1 - 2 * k, 0, 1);   // a grade sai antes de a resposta entrar
  if (g > 0.004f) gtTitulo(i18n("O que o Nuvio faz?"), q, a * g);
  if (k > 0.5f) gtTitulo(i18n("Nuvio Sense"), i18n("Ajustes"), a * (2 * k - 1));
  if (g > 0.004f) {
    float desce = red ? 0 : 26 * (1 - g);
    gfx_recorte(0, topo - 14, NV_VTELA_W, base - topo + 14);
    for (i = 0; i < TOUR_N; i++) {
      float y = topo + desce + triU((float)(i / TOUR_COLS) * TT_LIN) - triU(tourRol);
      float some = triClamp(1 - (topo - y) / triU(TT_LIN * 0.8f), 0, 1);   // quem sobe some antes da barra
      if (y + triU(TT_H) < topo || y > base) continue;
      ttCartao(i, pgDx() + triU(TT_CAB + (float)(i % TOUR_COLS) * TT_PASSO), y, topo, base, a * g * (y < topo ? some : 1));
    }
    gfx_sem_recorte();
  }
  seBarraDes(a);
  seDesenhar(a);
}
static void tourTvAtualizar(float dt) {
  int s;
  seAtualizar(dt);
  if (!tourAberto && tourVis <= 0) {
    if (ttIdi >= 0) { for (s = 0; s < TT_SLOTS; s++) { gfx_mini_liberar(&ttC[s].mini); memset(&ttC[s], 0, sizeof ttC[s]); ttDe[s] = 0; } ttIdi = -1; }
    return;
  }
  for (s = 0; s < TT_SLOTS; s++) {
    ttC[s].idade += dt;
    if (ttC[s].pronta && (!ttC[s].faltas || ttA[s] > 0)) ttA[s] = pgRampa(ttA[s], 1, dt, (float)NV_MOTION_SETTINGS_SCENE_MS);
  }
}
