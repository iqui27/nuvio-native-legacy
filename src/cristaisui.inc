// Fluxo 07 · CRISTAIS, TODAS AS JORNADAS, NENHUMA JORNADA e ENCONTRAR UMA PESSOA
// (piloto g7w1uz; pranchas M5gIz, wEF53, XHyjG e DH6ij). Incluido por
// src/conquistas.c, que guarda os dados, a jornada aberta e a celebracao.
#include "diario.h"

__attribute__((weak)) int diario_titulo(int perfil, const char *id, DiarioTitulo *t) { (void)perfil; (void)id; (void)t; return 0; }
__attribute__((weak)) int diario_titulo_i(int perfil, int i, DiarioTitulo *t) { (void)perfil; (void)i; (void)t; return 0; }
__attribute__((weak)) int diario_n_titulos(int perfil) { (void)perfil; return 0; }

#define CR_N        18
#define CR_LINHA_Y 884.0f
#define CAT_COL      4
#define CAT_LIN      2
#define CATALOGO_N     48
#define PES_VIS      7
#define PES_MAX     12

static NvMola uiChega, uiLimite, uiGira;     // entrada em cascata, borda e troca do cristal
static int uiVista = -1;
static float uiDt;

static float ui_chega(int ordem, float *dy) {
  float k = .09f * (float)ordem, u = f07_c01((uiChega.x - k) / (1 - k));
  *dy = NV_MV_ENTRA_Y * (1 - u);
  return u;
}
static void ui_limite(int dx) {
  if (!uiLimite.w) uiLimite = nv_mola(0, NV_MV_LIMITE);
  nv_mola_impulso(&uiLimite, -(float)dx * NV_MV_LIMITE_V);
}

// Botao: cresce no lugar, com o acento de Ajustes.
static float ui_botao_w(const char *nome, const char *num) {
  return 84 + largura(PAPEL(LABEL), nome) + (num && num[0] ? 8 + largura(PAPEL(BODY_L), num) : 0);
}
static void ui_botao(GfxRect r, int id, const char *nome, const char *icone, const char *num, float a) {
  float f = qf(id);
  pn_pose(r, 0, f);
  Tinta t = capsula(r, id, 0, a), sinal = pn_sinal(PRI, f);
  gfx_icone((GfxRect){r.x + 26, r.y + (r.h - 22) / 2, 22, 22}, icone, GFX_TOK_RGB(sinal), a);
  texto(PAPEL(LABEL), nome, r.x + 58, r.y + (r.h - 28) / 2, r.w - 62, t, a);
  if (num && num[0]) texto(PAPEL(BODY_L), num, r.x + 66 + largura(PAPEL(LABEL), nome), r.y + (r.h - 28) / 2, 80, pn_tinta2(SEC, f), a);
  gfx_sem_transformar();
}

static void ui_titulo(const char *pagina, const char *frase, const char *apoio, float a) {
  float dy, u = ui_chega(0, &dy);
  texto(PAPEL(DISPLAY), pagina, 96, 62 + dy, 900, SEC, a * u);
  u = ui_chega(1, &dy);
  texto(PAPEL(HERO), frase, 96, 126 + dy, 1480, PRI, a * u);
  texto(PAPEL(SECTION), apoio, 96, 198 + dy, 1480, SEC, a * u);
}

// ------------------------------------------------------------------- cristais
// As 18 regras de FAM[] sao os 18 cristais. O nivel vem da melhor entrada que
// serve a cada regra; `obtido` segue a mesma conta de marcar_regras.
static struct { int e, nivel, obtido; } crSlot[CR_N];
static int crSel;

static int cr_serve(const CqEntrada *e, int k) {
  const char *c = e->chave;
  switch (e->familia * 3 + k) {
    case CQ_FAM_TRILHA * 3: return 1;
    case CQ_FAM_TRILHA * 3 + 1: return strncmp(c, "trakt:", 6) != 0;
    case CQ_FAM_TRILHA * 3 + 2: return !strncmp(c, "trakt:", 6) && e->total >= 10;
    case CQ_FAM_DIRETOR * 3: return !strncmp(c, "dir:", 4);
    case CQ_FAM_EXPLORADOR * 3: return !strcmp(c, "trilha:decadas") || !strcmp(c, "exp:decadas");
    case CQ_FAM_EXPLORADOR * 3 + 1: return !strcmp(c, "trilha:mundo");
    case CQ_FAM_EXPLORADOR * 3 + 2: return !strcmp(c, "trilha:silent");
    case CQ_FAM_PREMIO * 3: return !strcmp(c, "trilha:oscar-melhor-filme");
    case CQ_FAM_PREMIO * 3 + 1: return !strcmp(c, "top:tmdb");
    case CQ_FAM_PREMIO * 3 + 2: return !strcmp(c, "trilha:oscar-filme-internacional");
    case CQ_FAM_COMUNIDADE * 3: return !strcmp(c, "trilha:friends");
    case CQ_FAM_COMUNIDADE * 3 + 1: return !strcmp(c, "trilha:public");
  }
  return 0;
}

static int cristais_montar(void) {
  int ganhos = 0;
  for (int s = 0; s < CR_N; s++) {
    int fam = s / 3, k = s % 3, melhor = -1;
    float nota = -1;
    crSlot[s].e = -1; crSlot[s].nivel = crSlot[s].obtido = 0;
    if (FAM[fam].l[k].breve) continue;
    for (int i = 0; i < st.n; i++) {
      const CqEntrada *e = &st.e[i];
      int obtida[3] = {0};
      if (e->familia != fam || !cr_serve(e, k)) continue;
      if (ganha(e)) marcar_regras(e, obtida);
      float q = (obtida[k] ? 100 : 0) + e->nivel * 10 + (e->total ? (float)e->vistos / (float)e->total : 0);
      if (q > nota) { nota = q; melhor = i; }
      crSlot[s].obtido |= obtida[k];
    }
    crSlot[s].e = melhor;
    if (melhor >= 0) crSlot[s].nivel = st.e[melhor].nivel;
    // "Primeiro passo" nao tem degraus: viu o primeiro filme, esta inteiro.
    if (fam == CQ_FAM_TRILHA && !k && crSlot[s].obtido) crSlot[s].nivel = 4;
    ganhos += crSlot[s].obtido;
  }
  return ganhos;
}

int conquistas_cristais(int fam[3], int nivel[3]) {
  int n = 0;
  if (!aberto) carregar_emblemas();
  int ganhos = cristais_montar();
  for (int alvo = 5; alvo > 0 && n < 3; alvo--)
    for (int s = 0; s < CR_N && n < 3; s++)
      if (crSlot[s].obtido && crSlot[s].nivel == alvo) { fam[n] = s / 3; nivel[n++] = alvo; }
  for (int k = n; k < 3; k++) nivel[k] = 0;
  return ganhos;
}

static GfxRect r_cristal(int s) {
  float f = qf(C_CARD0 + s), l = 72 + 40 * f;
  return (GfxRect){96 + 292 * (s / 3) + 90 * (s % 3) + 36 - l / 2 + uiLimite.x, CR_LINHA_Y - l / 2 - 18 * f, l, l};
}

static const char *const CR_DESL[] = { "Ligar os cristais", "Ver minhas jornadas" };
static int cr_abre(void) {          // o que OK faz neste cristal: 1 jornada, 2 trilha
  int e = crSlot[crSel].e;
  if (e < 0) return 0;
  if (caca_por_chave(st.e[e].chave) >= 0) return 1;
  return cqd_trilha_buscar(st.e[e].chave) ? 2 : 0;
}

static void cristal_grande(float x, float y, float lado, int fam, float nivel, float a) {
  if (!cristal_vidro(x, y, lado, fam, nivel, a)) { cristal_desenhar(x, y, lado, fam, (int)(nivel + .5f), CR_METAL_NIVEL, a); return; }
  cristal_simbolo(x, y, lado, CR_FAM_ICO[fam], nivel, a);
}

// A conta que a pagina da jornada mostra; sem jornada aberta, a guardada.
static int cq_vistos(const CqEntrada *e) {
  CacaInfo ci = {0};
  int k = caca_por_chave(e->chave);
  if (k >= 0) caca_info(k, &ci);
  return ci.total && ci.total == e->total ? ci.vistos : e->vistos;
}

// Ate dez cartazes em volta do proximo filme, vistos acesos.
static void cr_cartazes(const CqEntrada *e, float y, float a) {
  int ci = caca_por_chave(e->chave), n, ini;
  const CqTrilha *tr = cqd_trilha_buscar(e->chave);
  n = ci >= 0 ? caca_n_filmes(ci) : tr ? tr->n : 0;
  if (!n) return;
  int prox = ci >= 0 ? caca_proximo_filme(ci, NULL) : e->vistos;
  ini = prox > 5 ? prox - 5 : 0;
  if (prox < 0) ini = 0;
  if (ini > n - 10) ini = n > 10 ? n - 10 : 0;
  for (int i = 0; i < 10 && ini + i < n; i++) {
    CatItem arte;
    CacaFilme f = {0};
    DiarioTitulo dt;
    if (ci >= 0) { if (!caca_filme(ci, ini + i, &f)) continue; }
    else { snprintf(f.imdb, sizeof f.imdb, "%s", tr->p[ini + i].imdb); f.visto = diario_titulo(0, f.imdb, &dt) && dt.vezes > 0; }
    arte_filme(&f, &arte);
    GfxRect r = {900 + 92 * i, y, 82, 123};
    cor(r, 6, ajustes_vidro() ? NV_C_BG : NV_C_BG_NEUTRAL, a);
    foto(r, arte.poster, 6, a * (f.visto ? 1 : .34f));
  }
}

static void pagina_cristais(float a) {
  char s[256];
  float dy, u = ui_chega(0, &dy), cr, cg, cb;
  if (!ajustes_conquistas() && crSel > 1) { crSel = 0; foco = C_CARD0; }
  int fam = crSel / 3, k = crSel % 3, ligado = ajustes_conquistas(), ganhos = cristais_montar();
  const CqEntrada *e = crSlot[crSel].e >= 0 ? &st.e[crSlot[crSel].e] : NULL;
  const FamLinha *regra = &FAM[fam].l[k];
  texto(PAPEL(DISPLAY), i18n("Cristais"), 96, 62 + dy, 700, PRI, a * u);
  float w = largura(PAPEL(DISPLAY), i18n("Cristais"));
  snprintf(s, sizeof s, i18n("%d de %d"), ganhos, CR_N);
  if (ligado) texto(PAPEL(BODY_L), s, 96 + w + 22, 76 + dy, 400, SEC, a * u);

  jor_cor(fam, &cr, &cg, &cb);
  if (ajustes_vidro()) gfx_luz_canto((GfxRect){0, 0, Q_W, Q_H}, 0, 470, 440, 820, cr, cg, cb, (.03f + .03f * crSlot[crSel].nivel) * a);
  // O cristal escolhido gira um pouco ao trocar e enche ate o nivel dele.
  float g = f07_c01(uiGira.x), lado = 400 * (.94f + .06f * g);
  u = ui_chega(1, &dy);
  cristal_grande(470 - lado / 2, 440 - lado / 2 + dy, lado, fam, ligado ? crSlot[crSel].nivel * g : 0, a * u * (.4f + .6f * g));

  u = ui_chega(2, &dy) * g;
  if (!ligado) {
    static const char *const ICO[] = { "aj_sparkles", "aj_layout-grid" };
    texto(PAPEL(HERO), i18n("Cristais desligados"), 900, 250 + dy, 920, PRI, a * u);
    txt_bloco_bruto(PAPEL(BODY_L), i18n("Suas jornadas continuam contando os filmes, na ordem. Nada aparece quando você termina uma."),
                    GFX_TOK_BYTES(NV_C_GLASS_FG), 900, 336 + dy, 860, 32, .8f * a * u, 3);
    float bx = 900;
    for (int i = 0; i < 2; i++) {
      GfxRect b = {bx, 470 + dy, ui_botao_w(i18n(CR_DESL[i]), ""), 56};
      ui_botao(b, C_CARD0 + i, i18n(CR_DESL[i]), ICO[i], "", a * u);
      bx += b.w + 14;
    }
  } else {
    texto(PAPEL(HERO), i18n(regra->nome), 900, 178 + dy, 920, PRI, a * u);
    texto(PAPEL(SECTION), i18n(regra->desc), 900, 256 + dy, 920, NV_C_GLASS_FG_88, a * u);
    int unico = fam == CQ_FAM_TRILHA && !k, passos = fam == CQ_FAM_PREMIO && k != 1 ? 5 : fam == CQ_FAM_TRILHA && k == 1 ? 5 : 4;
    float y = 330 + dy;
    if (e && !unico) {
      for (int i = 0; i < passos; i++) {
        GfxRect t = {900 + 176 * i, y, 164, 6};
        float parte = e->nivel > i ? 1 : e->nivel == i && e->total ? fminf(.9f, (float)cq_vistos(e) / (float)alvo_nivel(e, i + 1)) : 0;
        cor(t, 3, NV_C_GLASS_SEG_ON, a * u);
        if (parte > .02f) gfx_cor((GfxRect){t.x, t.y, fmaxf(6, t.w * parte * g), t.h}, .5f, cr, cg, cb, a * u);
        texto(PAPEL(CAPTION), i18n(PASSOS_REGUA[i]), t.x, y + 18, 168, e->nivel > i ? PRI : SEC, a * u);
      }
      y += 92;
    }
    if (regra->breve) texto(PAPEL(SECTION), i18n("Em breve"), 900, y, 900, SEC, a * u);
    else if (e) {
      cr_cartazes(e, y, a * u);
      y += 150;
      char dt[64] = "";
      if (crSlot[crSel].obtido && e->ganho && (unico || e->nivel >= 4)) jor_data(e->ganho, dt, sizeof dt);
      if (dt[0]) snprintf(s, sizeof s, "%s · %s", i18n(e->nome), dt);
      else if (e->total) {
        char q[64];
        snprintf(q, sizeof q, i18n("%d de %d vistos"), cq_vistos(e), e->total);
        snprintf(s, sizeof s, "%s · %s", i18n(e->nome), q);
      } else snprintf(s, sizeof s, "%s", i18n(e->nome));
      texto(PAPEL(BODY_L), s, 900, y, 920, PRI, a * u);
      if (cr_abre()) texto(PAPEL(BODY_L), i18n("Abrir jornada"), 900, y + 38, 920, SEC, a * u);
    } else texto(PAPEL(SECTION), i18n("Ainda não"), 900, y, 900, SEC, a * u);
  }

  // A prateleira: as seis familias, tres cristais cada.
  cor((GfxRect){96 + 20, 950, 1688, 2}, 1, NV_C_GLASS_DIVIDER, a);
  for (int i = 0; i < CR_N; i++) {
    u = ui_chega(i / 3, &dy);
    GfxRect r = r_cristal(i);
    r.y += dy;
    if (ligado && crSlot[i].nivel) emblema(r.x, r.y, r.w, &(CqEntrada){.familia = i / 3, .nivel = crSlot[i].nivel}, a * u);
    else emblema(r.x, r.y, r.w, &(CqEntrada){.familia = i / 3}, a * u);
    if (i % 3) continue;
    static const char *const CURTO[CQ_FAM_N] = {"Trilhas", "Diretores", "Explorador", "Prêmios", "Comunidade", "Temporadas"};
    centro(PAPEL(BODY), i18n(CURTO[i / 3]), (GfxRect){96 + 292 * (i / 3) + 126 - 140, 962, 280, 36}, i / 3 == fam ? PRI : SEC, a * u);
  }
}

// ------------------------------------------------------------ nenhuma jornada
static const GfxRect cmCartao = {96, 300, 556, 538};
static GfxRect r_comecar(int i) { return (GfxRect){cmCartao.x + 586 * (float)i + uiLimite.x, cmCartao.y, cmCartao.w, cmCartao.h}; }

static void ui_placa(GfxRect r, int id, float a) {
  float f = qf(id);
  if (id < B_SUG0 || id >= B_SUG0 + 3) { pn_placa(r, PN_CARTAO_R, 0, f, a); return; }
  // Cartao com botao dentro: ele so clareia, e o branco fica no botao que o OK aperta.
  pn_placa(r, PN_CARTAO_R, 0, 0, a * (1 - f));
  pn_placa(r, PN_CARTAO_R, 1, 0, a * f);
}

// Os tres primeiros filmes das sagas do catalogo (caca.c), para o cartao ter
// cartaz antes de a pessoa abrir a jornada e o TMDB mandar a lista.
static const struct { long id; const char *imdb[3]; } SAGA_3[] = {
  {119, {"tt0120737", "tt0167261", "tt0167260"}}, {1241, {"tt0241527", "tt0295297", "tt0304141"}},
  {10, {"tt0076759", "tt0080684", "tt0086190"}}, {10194, {"tt0114709", "tt0120363", "tt0435761"}},
  {264, {"tt0088763", "tt0096874", "tt0099088"}}, {2344, {"tt0133093", "tt0234215", "tt0242653"}},
  {230, {"tt0068646", "tt0071562", "tt0099674"}}, {263, {"tt0372784", "tt0468569", "tt1345836"}}
};

// Tres cartazes de uma jornada que ainda nao comecou, do que a TV ja conhece.
static int ui_tres(const char *chave, int previa, int j, char *url, size_t tam) {
  const CqTrilha *tr = cqd_trilha_buscar(chave);
  CacaFilme f = {0};
  CatItem arte;
  url[0] = 0;
  if (tr && j < tr->n) snprintf(f.imdb, sizeof f.imdb, "%s", tr->p[tr->n > 20 ? tr->n - 1 - j : j].imdb);
  else if (!strncmp(chave, "saga:", 5))
    for (size_t i = 0; i < sizeof SAGA_3 / sizeof *SAGA_3; i++)
      if (SAGA_3[i].id == atol(chave + 5)) snprintf(f.imdb, sizeof f.imdb, "%s", SAGA_3[i].imdb[j]);
  if (f.imdb[0]) { arte_filme(&f, &arte); snprintf(url, tam, "%s", arte.poster); }
  else if (previa >= 0 && previa < 3 && j < previas[previa].n) snprintf(url, tam, "%s", previas[previa].poster[j]);
  return url[0] != 0;
}

static void ui_leque(GfxRect r, float w, const char *chave, int previa, int fam, float a) {
  static char url[NV_ARTE_URL_MAX];
  float passo = (r.w - w) / 2;
  int tem = 0;
  for (int j = 0; j < 3; j++) {
    GfxRect p = {r.x + passo * (float)j, r.y, w, w * 1.5f};
    if (!ui_tres(chave, previa, j, url, sizeof url)) break;
    tem = 1;
    jor_sombra(p, pn_cartaz_raio(w), .5f, a);
    foto(p, url, pn_cartaz_raio(w), a);
  }
  if (!tem) emblema(r.x + r.w / 2 - w * .55f, r.y + w * .2f, w * 1.1f, &(CqEntrada){.familia = fam, .nivel = 3}, a);
}

static void pagina_comecar(float a) {
  char s[160];
  int comecou = 0;
  for (int i = 0; i < nSug; i++) comecou |= sugs[i].vistos > 0;
  ui_titulo(i18n("Jornadas"), i18n(comecou ? "Você já começou algumas destas" : "Começar jornada"),
            i18n("Escolha uma e o Nuvio guarda a ordem, a conta e o próximo filme."), a);
  for (int i = 0; i < nSug; i++) {
    const CqSugestao *g = &sugs[i];
    GfxRect r = r_comecar(i);
    float dy, u = ui_chega(2 + i, &dy), f = qf(B_SUG0 + i);
    r.y += dy;
    gfx_transformar(r.x + r.w / 2, r.y + r.h / 2, 1 + .025f * f, 0, 0);
    ui_placa(r, B_SUG0 + i, a * u);
    ui_leque((GfxRect){r.x + 32, r.y + 32, r.w - 64, 0}, 156, g->chave, i, g->familia, a * u);
    emblema(r.x + 40, r.y + 310, 96, &(CqEntrada){.familia = g->familia, .nivel = cqregra_nivel(g->vistos, g->total, 0)}, a * u);
    texto(PAPEL(TITLE), i18n(g->nome), r.x + 160, r.y + 324, r.w - 190, PRI, a * u);
    if (g->total) snprintf(s, sizeof s, i18n("%d de %d vistos"), g->vistos, g->total);
    else snprintf(s, sizeof s, "%s", tipo_jornada_txt(g->tipo));
    texto(PAPEL(BODY_L), s, r.x + 160, r.y + 364, r.w - 190, SEC, a * u);
    if (f > .01f) {
      GfxRect b = {r.x + 32, r.y + r.h - 88, r.w - 64, 56};
      Tinta sinal = pn_sinal(PRI, 1);
      const char *n = i18n("Começar jornada");
      pn_foco(b, b.h, a * u * pn_luz(f));
      float w = largura(PAPEL(LABEL), n) + 32;
      gfx_icone((GfxRect){b.x + (b.w - w) / 2, b.y + 17, 22, 22}, "aj_play", GFX_TOK_RGB(sinal), a * u * f);
      texto(PAPEL(LABEL), n, b.x + (b.w - w) / 2 + 32, b.y + 14, b.w, tinta_foco(), a * u * f);
    }
    gfx_sem_transformar();
  }
}

// ----------------------------------------------------------- todas as jornadas
enum { CF_TUDO = 0, CF_SAGA, CF_PREMIO, CF_TRILHA, CF_TEMPORADA, CF_N };
static const char *const CF_ROT[CF_N] = {"Tudo", "Sagas", "Prêmios", "Trilhas", "Temporadas"};
static int catFiltro, catTopo, catVis[CATALOGO_N], catNVis, catVolta = -1;
static NvMola catRol;

static void cat_chave(const CacaTrilha *t, char *k, size_t tam) { caca_chave(t->tipo, t->alvo, t->lista, k, tam); }
static int cat_familia(const CacaTrilha *t, const char *k) {
  const CqEntrada *e = cqregra_buscar(&st, k);
  return e ? e->familia : fam_caca(t->tipo, k);
}
static int cat_classe(const CacaTrilha *t, const char *k) {
  int f = cat_familia(t, k);
  return t->tipo == CACA_SAGA ? CF_SAGA : f == CQ_FAM_PREMIO ? CF_PREMIO : f == CQ_FAM_TEMPORADA ? CF_TEMPORADA : CF_TRILHA;
}
static int cat_vistos(const char *k, int *total) {
  const CqEntrada *e = cqregra_buscar(&st, k);
  const CqTrilha *tr = cqd_trilha_buscar(k);
  *total = e && e->total ? e->total : tr ? tr->n : !strcmp(k, "top:tmdb") ? 250 : 0;
  return e ? cq_vistos(e) : 0;
}

static int catalogo_contar(int filtro) {
  int n = 0;
  for (int i = 0; i < caca_n_trilhas(); i++) {
    CacaTrilha t;
    char k[96];
    if (!caca_trilha(i, &t)) continue;
    cat_chave(&t, k, sizeof k);
    n += !filtro || cat_classe(&t, k) == filtro;
  }
  return n;
}

// Quem ja comecou sem saber vem primeiro.
static void catalogo_montar(void) {
  float peso[CATALOGO_N];
  catNVis = 0;
  for (int i = 0; i < caca_n_trilhas() && catNVis < CATALOGO_N; i++) {
    CacaTrilha t;
    char k[96];
    int total, v, j;
    if (!caca_trilha(i, &t)) continue;
    cat_chave(&t, k, sizeof k);
    if (catFiltro && cat_classe(&t, k) != catFiltro) continue;
    v = cat_vistos(k, &total);
    float p = total ? (float)v / (float)total : 0;
    for (j = catNVis++; j > 0 && peso[j - 1] < p; j--) { peso[j] = peso[j - 1]; catVis[j] = catVis[j - 1]; }
    peso[j] = p; catVis[j] = i;
  }
  if (catTopo > (catNVis - 1) / CAT_COL) catTopo = 0;
}

static GfxRect r_cat(int i) {
  return (GfxRect){96 + 439 * (float)(i % CAT_COL) + uiLimite.x, 226 + 388 * ((float)(i / CAT_COL) - catRol.x), 411, 360};
}

static void catalogo_abrir(int volta) {
  catVolta = volta;
  catFiltro = catTopo = 0;
  catRol = nv_mola(0, NV_MV_VIZINHO);
  view = V_CAT;
  catalogo_montar();
  foco = catNVis ? K_ITEM0 : T_ABA0;
}

static float cat_aba_w(int i, const char *num) {
  return 44 + 28 * foco_vivo(&catFiltro, i, i == catFiltro) + largura(PAPEL(LABEL), i18n(CF_ROT[i])) + largura(PAPEL(BODY_L), num);
}

static void pagina_catalogo(float a) {
  char s[128], k[96];
  float dy, u = ui_chega(0, &dy), x = 96;
  texto(PAPEL(DISPLAY), i18n("Todas as jornadas"), 96, 58 + dy, 1200, PRI, a * u);
  for (int i = 0; i < CF_N; i++) {
    int n = catalogo_contar(i), id = T_ABA0 + i;
    if (!n) continue;
    snprintf(s, sizeof s, "%d", n);
    float on = foco_vivo(&catFiltro, i, i == catFiltro), w = cat_aba_w(i, s);
    GfxRect r = {x, 138 + dy, w, PN_FINO_H};
    Tinta t = capsula(r, id, i == catFiltro, a * u);
    if (on > .01f) gfx_icone((GfxRect){x + 18, r.y + 12, 20, 20}, "aj_check", GFX_TOK_RGB(t), a * u * on);
    texto(PAPEL(LABEL), i18n(CF_ROT[i]), x + 18 + 28 * on, r.y + 8, w, t, a * u);
    texto(PAPEL(BODY_L), s, x + w - 18 - largura(PAPEL(BODY_L), s), r.y + 8, 80, pn_tinta2(SEC, qf(id)), a * u);
    x += w + 8;
  }
  GfxRecorteAnt rec = gfx_recorte_dentro(0, 200, Q_W, Q_H - 200);
  for (int i = 0; i < catNVis; i++) {
    CacaTrilha t;
    GfxRect r = r_cat(i);
    int total, v, id = K_ITEM0 + i;
    if (r.y > Q_H || r.y + r.h < 200 || !caca_trilha(catVis[i], &t)) continue;
    cat_chave(&t, k, sizeof k);
    v = cat_vistos(k, &total);
    int fam = cat_familia(&t, k);
    float f = qf(id);
    u = ui_chega(1 + (i % CAT_COL + i / CAT_COL) / 2, &dy);
    r.y += dy;
    ui_placa((GfxRect){r.x - 5 * f, r.y - 5 * f, r.w + 10 * f, r.h + 10 * f}, id, a * u);
    ui_leque((GfxRect){r.x + 24, r.y + 24, r.w - 48, 0}, 115, k, -1, fam, a * u);
    emblema(r.x + 22, r.y + 232, 88, &(CqEntrada){.familia = fam, .nivel = cqregra_nivel(v, total, 0)}, a * u);
    // Nome comprido ocupa duas linhas: "Oscar de Melhor..." cortado iguala os premios.
    int duas = largura(PAPEL(LABEL), i18n(t.nome)) > r.w - 144;
    float ny = r.y + (duas ? 230 : 244);
    unsigned tn = pn_tinta(PRI, f);
    if (duas) txt_bloco_corta_bruto(PAPEL(LABEL), i18n(t.nome), GFX_TOK_BYTES(tn), r.x + 126, ny, r.w - 144, 28, a * u, 2);
    else texto(PAPEL(LABEL), i18n(t.nome), r.x + 126, ny, r.w - 144, tn, a * u);
    if (total && v) snprintf(s, sizeof s, i18n("%d de %d vistos"), v, total);
    else if (total) snprintf(s, sizeof s, i18n("%d títulos"), total);
    else snprintf(s, sizeof s, "%s", tipo_jornada_txt(t.tipo));
    texto(PAPEL(BODY), s, r.x + 126, ny + (duas ? 64 : 36), r.w - 144, pn_tinta2(SEC, f), a * u);
  }
  gfx_recorte_voltar(rec);
}

// ------------------------------------------------------- encontrar uma pessoa
// Sem digitar nada, aparecem as pessoas por tras do que ja foi visto: direcao,
// musica e fotografia das fichas aprovadas. O TMDB da o rosto, uma por vez.
typedef struct { SpotPessoa p; int tipo, pronto; char nome[96]; } PesSug;
static PesSug pesSug[PES_MAX];
static int pesN, pesPedida = -1, pesDono = -1;
static int pesFalhou;                    // a ultima consulta de rosto nao saiu: tenta de novo em pesTentar
static unsigned pesTentar;
#define PES_NOVA_MS 5000u
static unsigned pesGer;
static int pesTopo, pesVolta = -1;
static int pesPapel[PES_MAX];             // por resultado: indice em PES_TIPO
static float pesAssenta;                 // ms com o mesmo rosto em foco
static long pesPrevia;
static int pesPreviaTipo;
static const int PES_TIPO[4] = {CACA_DIRECAO, CACA_ATUACAO, CACA_MUSICA, CACA_FOTOGRAFIA};

static void pessoas_sugerir(void) {
  typedef struct { const char *nome; int tipo, n; } C;
  static C c[240];
  int n = 0, total = diario_n_titulos(0);
  unsigned g = diario_geracao(0);
  if (pesDono == perfis_ativo() && pesGer == g && pesN) return;
  pesDono = perfis_ativo(); pesGer = g;
  pesN = 0; pesPedida = -1;
  for (int i = 0; i < total; i++) {
    DiarioTitulo t;
    const NotaFicha *f;
    if (!diario_titulo_i(0, i, &t) || t.tipo != DIARIO_FILME || !(f = nota_filme_ficha(t.id))) continue;
    const char *nomes[3] = {f->direcao, f->musica, f->fotografia};
    const int tipos[3] = {CACA_DIRECAO, CACA_MUSICA, CACA_FOTOGRAFIA};
    for (int k = 0; k < 3; k++) {
      int j = 0;
      if (!nomes[k] || !nomes[k][0] || strstr(nomes[k], " & ") || strchr(nomes[k], ',')) continue;
      while (j < n && (c[j].tipo != tipos[k] || strcmp(c[j].nome, nomes[k]))) j++;
      if (j == n) { if (n == 240) continue; c[n++] = (C){nomes[k], tipos[k], 0}; }
      c[j].n++;
    }
  }
  // Os mais frequentes, alternando os papeis: diretor, musica, fotografia.
  for (int volta = 0; volta < PES_MAX && pesN < PES_MAX; volta++) {
    static const int ORD[3] = {CACA_DIRECAO, CACA_MUSICA, CACA_FOTOGRAFIA};
    int m = -1;
    for (int tent = 0; tent < 3 && m < 0; tent++)
      for (int j = 0; j < n; j++)
        if (c[j].n && c[j].tipo == ORD[(volta + tent) % 3] && (m < 0 || c[j].n > c[m].n)) m = j;
    if (m < 0) break;
    PesSug *p = &pesSug[pesN++];
    memset(p, 0, sizeof *p);
    snprintf(p->nome, sizeof p->nome, "%s", c[m].nome);
    snprintf(p->p.nome, sizeof p->p.nome, "%s", c[m].nome);
    p->tipo = c[m].tipo;
    c[m].n = 0;
  }
}

static int pes_total(void) { return consulta[0] ? nPessoas : pesN; }
static const SpotPessoa *pes(int i) { return consulta[0] ? &resultados[i] : &pesSug[i].p; }
static int pes_tipo(int i) { return consulta[0] ? PES_TIPO[pesPapel[i] & 3] : pesSug[i].tipo; }
static int pesAtual;

// Resolve o rosto das sugestoes, uma consulta por vez, e a previa da pessoa em foco.
static void pessoas_passo(float dt, unsigned agora) {
  if (!consulta[0]) {
    pessoas_sugerir();
    if (pesPedida >= 0 && pesPedida < pesN) {
      PesSug *p = &pesSug[pesPedida];
      int n = spotpessoa_n(p->nome);
      if (n == SPP_FALHOU) {
        // Sem rede ninguem fica marcado: a mesma pessoa volta daqui a pouco. O termo vazio
        // solta a falha, que spotpessoa guarda enquanto o termo nao muda.
        pesFalhou = 1; pesTentar = agora + PES_NOVA_MS;
        spotpessoa_pedir("", agora);
        pesPedida = -1;
      } else if (n != -1) {
        pesFalhou = 0;
        p->pronto = 1;
        for (int i = 0; i < n; i++) {
          SpotPessoa r;
          if (spotpessoa_item(p->nome, i, &r) && r.tmdb > 0 && !strcmp(r.nome, p->nome)) { p->p = r; break; }
        }
        pesPedida = -1;
      }
    }
    if (pesPedida < 0 && (!pesFalhou || (int)(agora - pesTentar) >= 0))
      for (int i = 0; i < pesN; i++)
        if (!pesSug[i].pronto) { pesPedida = i; spotpessoa_pedir(pesSug[i].nome, agora); break; }
  }
  if (foco >= B_PESSOA0 && foco < B_PESSOA0 + PES_MAX && pesAtual != foco - B_PESSOA0) { pesAtual = foco - B_PESSOA0; pesAssenta = 0; }
  if (pesAtual >= pes_total()) pesAtual = 0;
  if (!pes_total()) return;
  pesAssenta += dt * 1000;
  const SpotPessoa *p = pes(pesAtual);
  int tipo = pes_tipo(pesAtual);
  if (pesAssenta > 380 && p->tmdb && (pesPrevia != p->tmdb || pesPreviaTipo != tipo)) {
    pesPrevia = p->tmdb; pesPreviaTipo = tipo;
    caca_previa(tipo, p->tmdb, p->nome, p->foto);
  }
}

static GfxRect r_letra(int i) {          // 26 letras, espaco e apagar numa linha so
  return (GfxRect){96 + 61.5f * (float)i + uiLimite.x * (foco < B_PESSOA0), 217, i >= 26 ? 56 : 52, 56};
}
static GfxRect r_rosto(int i) {
  float f = qf(B_PESSOA0 + i), w = 200 * (1 + (NV_MV_FOCO_ROSTO - 1) * f), h = w * 1.3f;
  return (GfxRect){96 + 250 * (float)(i - pesTopo) + 100 - w / 2 + uiLimite.x * (foco >= B_PESSOA0), 592 - h - 6 * f, w, h};
}
static const char *papel_nome(int tipo);
static GfxRect r_papel(int i) {           // encostados na margem direita, cada um do tamanho do nome
  float x = 1824, w = 0;
  for (int k = 3; k >= i; k--) { w = fmaxf(130, largura(PAPEL(BODY_L), papel_nome(PES_TIPO[k])) + 56); x -= w + (k < 3 ? 12 : 0); }
  return (GfxRect){x, 712, w, 56};
}

static const char *papel_nome(int tipo) {
  return i18n(tipo == CACA_DIRECAO ? "Diretor" : tipo == CACA_ATUACAO ? "Atuação" : tipo == CACA_MUSICA ? "Música" : "Fotografia");
}

static void pagina_pessoas(float a) {
  float dy, u = ui_chega(0, &dy), rr, gg, bb;
  char s[160];
  int total = pes_total();
  ajustes_acento_tinta(&rr, &gg, &bb);
  texto(PAPEL(DISPLAY), i18n("Encontrar uma pessoa"), 96, 58 + dy, 1200, PRI, a * u);
  if (consulta[0]) {
    texto(PAPEL(HERO), consulta, 96, 122 + dy, 1400, PRI, a * u);
    gfx_cor((GfxRect){102 + fminf(1400, largura(PAPEL(HERO), consulta)), 132 + dy, 3, 48}, .5f, rr, gg, bb, a * u);
  } else texto(PAPEL(SECTION), i18n(pesN ? "Digite um nome, ou comece por quem fez o que você já viu." : "Digite pelo menos 3 letras."), 96, 146 + dy, 1400, NV_C_GLASS_FG_88, a * u);
  u = ui_chega(1, &dy);
  for (int i = 0; i < 28; i++) {
    GfxRect r = r_letra(i);
    int id = B_TECLA0 + i;
    float f = qf(id);
    char l[2] = {i < 26 ? letras[i] : 0, 0};
    r.y += dy;
    gfx_transformar(r.x + r.w / 2, r.y + r.h / 2, 1 + .10f * f, 0, 0);
    cor(r, 14, ajustes_vidro() ? NV_C_GLASS_KEY : NV_C_SOLID_KEY, a * u * (1 - f));
    pn_foco(r, 14, a * u * pn_luz(f));
    Tinta t = tinta_entre(PRI, tinta_foco(), f);
    if (i < 26) centro(PAPEL(BODY_L_STRONG), l, r, t, a * u);
    else if (i == 26) cor((GfxRect){r.x + 14, r.y + 34, r.w - 28, 3}, 1, t, a * u);
    else gfx_icone((GfxRect){r.x + 15, r.y + 15, 26, 26}, "aj_delete", GFX_TOK_RGB(t), a * u * (consulta[0] ? 1 : .35f));
    gfx_sem_transformar();
  }
  if (!total) {
    const char *m = NULL;
    char termo[sizeof consulta];
    busca_normalizar(consulta, termo, sizeof termo);
    if (!consulta[0]) m = NULL;
    else if (busca_codepoints(termo) < SPP_MIN_CP) m = "Digite pelo menos 3 letras.";
    else if (estadoBusca == SPP_FALHOU) m = "Sem conexão. Tente novamente.";
    else if (estadoBusca >= 0 || !desc_chave_tmdb()[0]) m = "Nenhuma pessoa encontrada";
    else m = "Procurando…";
    if (m) texto(PAPEL(SECTION), i18n(m), 96, 340, 1400, SEC, a);
    return;
  }
  u = ui_chega(2, &dy);
  for (int passe = 0; passe < 2; passe++)
    for (int i = 0; i < total; i++) {
      const SpotPessoa *p = pes(i);
      GfxRect r = r_rosto(i);
      float f = qf(B_PESSOA0 + i);
      if ((f > .3f) != passe || r.x > Q_W || r.x + r.w < 0) continue;
      r.y += dy;
      if (f > .01f) jor_sombra(r, PN_CARTAZ_R, f, a * u);
      if (p->foto[0]) foto(r, p->foto, PN_CARTAZ_R, a * u * (i == pesAtual ? 1 : .82f));
      else {
        if (f > .01f) cor(r, PN_CARTAZ_R, ajustes_vidro() ? NV_C_BG : NV_C_BG_NEUTRAL, a * u * f);   // a sombra pede chao opaco
        cor(r, PN_CARTAZ_R, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a * u);
        gfx_icone((GfxRect){r.x + r.w / 2 - 30, r.y + r.h / 2 - 30, 60, 60}, "aj_user", GFX_TOK_RGB(PRI), a * u * .5f);
      }
      // Em foco o nome vira pilula branca, como nos Amigos; o rosto so cresce.
      GfxRect n = {96 + 250 * (float)(i - pesTopo) - 25 + uiLimite.x * (foco >= B_PESSOA0), 606 + dy, 250, 34};
      float nw = fminf(largura(PAPEL(BODY_L_STRONG), p->nome) + 32, 250);
      pn_foco((GfxRect){n.x + (n.w - nw) / 2, n.y - 3, nw, 40}, 20, a * u * pn_luz(f));
      centro(i == pesAtual ? PAPEL(BODY_L_STRONG) : PAPEL(BODY_L), p->nome, n, pn_tinta(i == pesAtual ? PRI : SEC, f), a * u);
      n.y += 38;
      centro(PAPEL(BODY), papel_nome(pes_tipo(i)), n, SEC, a * u);
    }
  // O que a jornada desta pessoa teria: a mesma conta da jornada de verdade.
  const SpotPessoa *p = pes(pesAtual);
  int tipo = pes_tipo(pesAtual), ativa = caca_achar(tipo, p->tmdb, ""), idx = ativa >= 0 ? ativa : CACA_PREVIA;
  CacaInfo ci = {0};
  int tem = p->tmdb && caca_info(idx, &ci) && ci.alvo == p->tmdb && ci.tipo == tipo && ci.total > 0;
  u = ui_chega(3, &dy);
  CqEntrada e = {.familia = fam_caca(tipo, "")};
  ci.tipo = tipo;
  jor_pedra(&ci, e.familia, 96, 696 + dy, 88, tem ? nivel_caca(&ci) : 0, tem ? nivel_caca(&ci) : 0, a * u);
  if (tem) snprintf(s, sizeof s, i18n("%d de %d vistos"), ci.vistos, ci.total);
  else snprintf(s, sizeof s, "%s", p->tmdb ? i18n(ci.estado == CACA_ERRO ? "Sem conexão" : "Carregando filmografia…") : pesFalhou && !consulta[0] ? i18n("Sem conexão") : p->nome);
  texto(PAPEL(TITLE), s, 208, 704 + dy, 800, PRI, a * u);
  texto(PAPEL(BODY_L), i18n(cheia ? "Limite de jornadas atingido" : ativa >= 0 ? "Abrir jornada" : "Começar jornada"), 208, 744 + dy, 800, SEC, a * u);
  for (int i = 0; i < 4; i++) {
    int id = B_PAPEL_DIR + i, sel = PES_TIPO[i] == tipo;
    GfxRect r = r_papel(i);
    if (!consulta[0]) break;             // a sugestao ja traz o papel certo
    r.y += dy;
    Tinta t = capsula(r, id, sel, a * u);
    centro(PAPEL(BODY_L), papel_nome(PES_TIPO[i]), r, sel || qf(id) > .5f ? t : pn_tinta2(SEC, qf(id)), a * u);
  }
  if (!tem) return;
  int n = caca_n_filmes(idx), cabe = 13, vao = 134, ini = 0;
  if (n > cabe) { int pr = caca_proximo_filme(idx, NULL); ini = pr > 6 ? pr - 6 : 0; if (ini > n - cabe) ini = n - cabe; }
  for (int i = 0; i < cabe && ini + i < n; i++) {
    CacaFilme f;
    CatItem arte;
    if (!caca_filme(idx, ini + i, &f)) continue;
    arte_filme(&f, &arte);
    GfxRect r = {96 + (float)(vao * i), 812 + dy, 113, 170};
    float k = f07_c01(pesAssenta / 380 - .05f * (float)i);
    cor(r, 8, ajustes_vidro() ? NV_C_BG : NV_C_BG_NEUTRAL, a * u);
    foto(r, arte.poster, 8, a * u * (f.visto ? 1 : .32f) * (.3f + .7f * k));
  }
}

static void busca_abrir(int volta) {
  pesVolta = volta;
  pesNotas = 0;
  view = V_BUSCA;
  pesTopo = pesAtual = cheia = 0;
  pesAssenta = 0; pesPrevia = 0; pesPedida = -1; pesFalhou = 0;
  for (int i = 0; i < PES_MAX; i++) pesPapel[i] = 0;
  digitar(NULL, LIMPAR);
  pessoas_sugerir();
  foco = pesN ? B_PESSOA0 : B_TECLA0;
}

// Uma tela de jornada so tem dono quando existe jornada; sem nenhuma, comecar.
static void ir_raiz(void) {
  if (caca_n()) abrir_detalhe_jornada(jorIdx < caca_n() ? jorIdx : 0);
  else { view = V_HUB; hubSub = HUB_JORNADAS; carregar_sugestoes(); foco = inicial_jornada(); }
}

// ------------------------------------------------------------ alvos e controle
static int ui_montar(Item *it) {
  int n = 0;
  if (view == V_BUSCA) {
    for (int i = 0; i < 28; i++) poe(it, &n, B_TECLA0 + i, r_letra(i));
    for (int i = 0; i < pes_total(); i++) { GfxRect r = r_rosto(i); if (r.x < Q_W && r.x + r.w > 0) poe(it, &n, B_PESSOA0 + i, r); }
    for (int i = 0; consulta[0] && nPessoas && i < 4; i++) poe(it, &n, B_PAPEL_DIR + i, r_papel(i));
  } else if (view == V_CAT) {
    float x = 96;
    char s[16];
    for (int i = 0; i < CF_N; i++) {
      int q = catalogo_contar(i);
      if (!q) continue;
      snprintf(s, sizeof s, "%d", q);
      float w = cat_aba_w(i, s);
      poe(it, &n, T_ABA0 + i, (GfxRect){x, 138, w, PN_FINO_H});
      x += w + 8;
    }
    for (int i = 0; i < catNVis; i++) { GfxRect r = r_cat(i); if (r.y > 190 && r.y < Q_H - 100) poe(it, &n, K_ITEM0 + i, r); }
  } else if (hubSub == HUB_CONQUISTAS) {
    if (!ajustes_conquistas()) {
      float x = 900;
      for (int i = 0; i < 2; i++) { float w = ui_botao_w(i18n(CR_DESL[i]), ""); poe(it, &n, C_CARD0 + i, (GfxRect){x, 470, w, 56}); x += w + 14; }
    } else for (int i = 0; i < CR_N; i++) poe(it, &n, C_CARD0 + i, r_cristal(i));
  } else {
    char q[16];
    for (int i = 0; i < nSug; i++) poe(it, &n, B_SUG0 + i, r_comecar(i));
    snprintf(q, sizeof q, "%d", caca_n_trilhas());
    float w = ui_botao_w(i18n("Encontrar uma pessoa"), "");
    poe(it, &n, B_JOR_CACAR, (GfxRect){96, 918, w, 56});
    poe(it, &n, B_JOR_NOVA, (GfxRect){110 + w, 918, ui_botao_w(i18n("Todas as jornadas"), q), 56});
  }
  return n;
}

static void ui_mover(int dx, int dy) {
  if (view == V_BUSCA) {
    int total = pes_total();
    if (foco >= B_PESSOA0) {
      int i = foco - B_PESSOA0 + dx;
      if (dx) {
        if (i < 0 || i >= total) { ui_limite(dx); return; }
        foco = B_PESSOA0 + i;
        if (i < pesTopo) pesTopo = i;
        if (i >= pesTopo + PES_VIS) pesTopo = i - PES_VIS + 1;
      } else if (dy < 0) foco = ultimaTecla ? ultimaTecla : B_TECLA0;
      else if (consulta[0]) foco = B_PAPEL_DIR + (pesPapel[pesAtual] & 3);
    } else if (foco >= B_PAPEL_DIR && foco <= B_PAPEL_FOT) {
      int i = foco - B_PAPEL_DIR + dx;
      if (dy < 0) foco = B_PESSOA0 + pesAtual;
      else if (dx && i >= 0 && i < 4) { foco = B_PAPEL_DIR + i; pesPapel[pesAtual] = i; pesAssenta = 300; }
    } else {
      int i = foco - B_TECLA0 + dx;
      if (dx) { if (i < 0 || i >= 28) ui_limite(dx); else foco = ultimaTecla = B_TECLA0 + i; }
      else if (dy > 0 && total) { ultimaTecla = foco; foco = B_PESSOA0 + pesAtual; }
    }
    return;
  }
  if (view == V_CAT) {
    if (foco >= K_ITEM0) {
      int i = foco - K_ITEM0, alvo = i + dx + CAT_COL * dy;
      if (dx && (alvo < 0 || alvo >= catNVis)) { ui_limite(dx); return; }
      if (dy < 0 && i < CAT_COL) { foco = T_ABA0 + catFiltro; return; }
      if (dy > 0 && alvo >= catNVis) { if (i / CAT_COL == (catNVis - 1) / CAT_COL) return; alvo = catNVis - 1; }
      foco = K_ITEM0 + alvo;
      if (alvo / CAT_COL < catTopo) catTopo = alvo / CAT_COL;
      if (alvo / CAT_COL >= catTopo + CAT_LIN) catTopo = alvo / CAT_COL - CAT_LIN + 1;
      return;
    }
    if (dy > 0 && catNVis) { foco = K_ITEM0; return; }
    for (int i = foco - T_ABA0 + dx; dx && i >= 0 && i < CF_N; i += dx)
      if (catalogo_contar(i)) { foco = T_ABA0 + i; catFiltro = i; catTopo = 0; catalogo_montar(); return; }
    if (dx) ui_limite(dx);
    return;
  }
  if (hubSub == HUB_CONQUISTAS) {
    int i = crSel + dx;
    int n = ajustes_conquistas() ? CR_N : 2;      // desligados: so os dois botoes
    if (dy) return;
    if (i < 0 || i >= n) { ui_limite(dx); return; }
    crSel = i; foco = C_CARD0 + i;
    uiGira = nv_mola(0, NV_MV_CHEGAR);
    nv_mola_vai(&uiGira, 1, (NvCurva){9, 1});
    return;
  }
  if (foco >= B_SUG0 && foco < B_SUG0 + 3) {
    int i = foco - B_SUG0 + dx;
    if (dy > 0) foco = B_JOR_CACAR;
    else if (dx) { if (i >= 0 && i < nSug) foco = B_SUG0 + i; else ui_limite(dx); }
  } else if (dy < 0) { if (nSug) foco = B_SUG0; }
  else if (dx) foco = dx > 0 ? B_JOR_NOVA : B_JOR_CACAR;
}

static void ui_criada(int novo) {
  jorIdx = novo;
  hubSub = HUB_JORNADAS;
  cqd_atualizar_local();
  carregar_emblemas();
  carregar_sugestoes();
  jorRevUlt = caca_revisao();
  jorVoltaVista = -1;
  abrir_detalhe_jornada(novo);
}

static void ui_ok(void) {
  if (view == V_BUSCA) {
    if (foco >= B_TECLA0 && foco < B_TECLA0 + 28) {
      int i = foco - B_TECLA0;
      char l[2] = {i < 26 ? letras[i] : ' ', 0};
      pesPedida = -1;
      digitar(i == 27 ? NULL : l, i == 27 ? APAGAR : -1);
      pesTopo = pesAtual = 0;
      for (int k = 0; k < PES_MAX; k++) pesPapel[k] = 0;
      return;
    }
    if (pesAtual >= pes_total()) return;
    if (!pes(pesAtual)->tmdb) { pesTentar = SDL_GetTicks(); ui_limite(1); return; }   // sem rosto ainda: tenta ja
    const SpotPessoa p = *pes(pesAtual);
    int novo = caca_criar(pes_tipo(pesAtual), p.tmdb, "", p.nome, p.foto);
    if (novo < 0) { cheia = 1; return; }
    spotpessoa_pedir("", SDL_GetTicks());
    ui_criada(novo);
    return;
  }
  if (view == V_CAT) {
    CacaTrilha t;
    int i = foco - K_ITEM0;
    if (i < 0 || i >= catNVis) { if (catNVis) foco = K_ITEM0; return; }
    if (!caca_trilha(catVis[i], &t)) return;
    int novo = caca_criar(t.tipo, t.alvo, t.lista, t.nome, t.foto);
    if (novo >= 0) ui_criada(novo); else ui_limite(1);
    return;
  }
  if (hubSub == HUB_CONQUISTAS) {
    if (!ajustes_conquistas()) {
      if (crSel) { hubSub = HUB_JORNADAS; ir_raiz(); }
      else { ajustes_definir_conquistas(1); cqd_atualizar_local(); carregar_emblemas(); uiGira = nv_mola(0, NV_MV_CHEGAR); nv_mola_vai(&uiGira, 1, (NvCurva){7, 1}); }
      return;
    }
    int modo = cr_abre();
    if (modo == 1) { jorVoltaVista = V_HUB; abrir_detalhe_jornada(caca_por_chave(st.e[crSlot[crSel].e].chave)); }
    else if (modo == 2) conquistas_abrir_trilha(st.e[crSlot[crSel].e].chave);
    else ui_limite(1);
    return;
  }
  if (foco == B_JOR_CACAR) busca_abrir(V_HUB);
  else if (foco == B_JOR_NOVA) catalogo_abrir(V_HUB);
  else if (foco >= B_SUG0 && foco < B_SUG0 + nSug) {
    const CqSugestao g = sugs[foco - B_SUG0];
    int novo = caca_criar(g.tipo, g.alvo, g.lista, g.nome, "");
    if (novo >= 0) ui_criada(novo);
  }
}

static void ui_voltar(void) {
  if (view == V_BUSCA) {
    spotpessoa_pedir("", SDL_GetTicks());
    if (pesVolta < 0) aberto = 0;
    else {
      int de = pesNotas, filme = pesNotasFilme;
      ir_raiz();
      if (de && view == V_JDET) { jorAtual = filme; notas_abrir(); foco = de; }
    }
  } else if (view == V_CAT) {
    if (catVolta < 0) aberto = 0; else ir_raiz();
  } else aberto = 0;
}

static void ui_passo(float dt, int red, unsigned agora) {
  int v = view * 2 + (view == V_HUB && hubSub == HUB_CONQUISTAS);
  uiDt = dt;
  if (uiVista != v || !uiChega.w) {
    uiVista = v;
    uiChega = nv_mola(0, NV_MV_CHEGAR); nv_mola_vai(&uiChega, 1, NV_MV_CHEGAR);
    uiGira = nv_mola(0, NV_MV_CHEGAR); nv_mola_vai(&uiGira, 1, (NvCurva){7, 1});
  }
  nv_mola_anda(&uiChega, dt, red); nv_mola_anda(&uiLimite, dt, red); nv_mola_anda(&uiGira, dt, red);
  if (!catRol.w) catRol = nv_mola(0, NV_MV_VIZINHO);
  nv_mola_vai(&catRol, (float)catTopo, NV_MV_VIZINHO);
  nv_mola_anda(&catRol, dt, red);
  if (aberto && view == V_BUSCA) pessoas_passo(dt, agora);
}

static void ui_desenhar(float a) {
  if (view == V_BUSCA) { pagina_pessoas(a); return; }
  if (view == V_CAT) { pagina_catalogo(a); return; }
  if (hubSub == HUB_CONQUISTAS) { pagina_cristais(a); return; }
  pagina_comecar(a);
  Item it[MAX_ITENS];
  int n = ui_montar(it);
  char q[16];
  float dy, u = ui_chega(5, &dy);
  snprintf(q, sizeof q, "%d", caca_n_trilhas());
  for (int i = 0; i < n; i++) {
    GfxRect r = it[i].r;
    r.y += dy;
    if (it[i].id == B_JOR_CACAR) ui_botao(r, it[i].id, i18n("Encontrar uma pessoa"), "aj_search", "", a * u);
    if (it[i].id == B_JOR_NOVA) ui_botao(r, it[i].id, i18n("Todas as jornadas"), "aj_layout-grid", q, a * u);
  }
}
