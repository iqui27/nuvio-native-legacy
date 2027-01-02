// Fluxo 07 · CRISTAIS, TODAS AS JORNADAS, NENHUMA JORNADA e ENCONTRAR UMA PESSOA
// (piloto g7w1uz; pranchas M5gIz, wEF53, XHyjG e DH6ij). Incluido por
// src/conquistas.c, que guarda os dados, a jornada aberta e a celebracao.
#include "diario.h"
#include "jornadatexto.h"

__attribute__((weak)) int diario_titulo(int perfil, const char *id, DiarioTitulo *t) { (void)perfil; (void)id; (void)t; return 0; }
__attribute__((weak)) int diario_titulo_i(int perfil, int i, DiarioTitulo *t) { (void)perfil; (void)i; (void)t; return 0; }
__attribute__((weak)) int diario_n_titulos(int perfil) { (void)perfil; return 0; }

#define CR_N        18
// A prateleira encosta embaixo e vai de margem a margem; o miolo fica no meio
// do que sobra entre ela e o titulo.
#define CR_BASE_DY CQ_SOBRA(998.0f)
#define CR_MEIO_DY (CR_BASE_DY * .5f)
#define CR_LINHA_Y (884.0f + CR_BASE_DY)
#define CR_PASSO   ((CQ_ANC(1712.0f) - 252.0f) / 5)
#define CR_COL     CQ_ANC(860.0f)               // coluna do texto
#define CR_LARG    CQ_ANC(960.0f)
#define CAT_COL      4
#define CAT_LIN      2
#define CATALOGO_N     48
#define PES_VIS      (CQ_ANC(1728.0f) >= 1915.0f ? 8 : 7)
#define PES_PASSO    (PES_VIS == 8 ? 246.0f : 250.0f)
#define PES_TOPO_DY  CQ_SOBRA(58.0f)
#define PES_BASE_DY  CQ_SOBRA(982.0f)
#define PES_MEIO_DY  ((PES_TOPO_DY + PES_BASE_DY) * .5f)
#define PES_TECLA    ((CQ_ANC(1716.5f) + 5.5f) / 28)   // passo do teclado: margem a margem
#define PES_MAX     12

static NvMola uiChega, uiLimite, uiGira;     // entrada em cascata, borda e troca do cristal
static int uiVista = -1;
static float uiDt;

static float ui_chega(int ordem, float *dy) {
  float k = .09f * (float)ordem, u = f07_c01((uiChega.x - k) / (1 - k));
  *dy = NV_MV_ENTRA_Y * (1 - u);
  return u;
}
#define UI_TOPO_DY CQ_SOBRA(62.0f)
static void ui_limite(int dx) {
  if (!uiLimite.w) uiLimite = nv_mola(0, NV_MV_LIMITE);
  nv_mola_impulso(&uiLimite, -(float)dx * NV_MV_LIMITE_V);
}

// Botao: cresce no lugar, com o acento de Ajustes.
static float ui_botao_w(const char *nome, const char *num) { return pn_pilula_w(nome, "", num, 0); }
static void ui_botao(GfxRect r, int id, const char *nome, const char *icone, const char *num, float a) { pn_pilula(r, nome, icone, num, PRI, 0, 0, qf(id), a); }

static void ui_titulo(const char *pagina, const char *frase, const char *apoio, float a) {
  float dy, u = ui_chega(0, &dy);
  texto(PAPEL(DISPLAY), pagina, CQ_X, 62 + UI_TOPO_DY + dy, 900, SEC, a * u);
  u = ui_chega(1, &dy);
  texto(PAPEL(HERO), frase, CQ_X, 126 + UI_TOPO_DY + dy, 1480, PRI, a * u);
  texto(PAPEL(SECTION), apoio, CQ_X, 198 + UI_TOPO_DY + dy, 1480, SEC, a * u);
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
  return (GfxRect){CQ_X + CR_PASSO * (float)(s / 3) + 90 * (s % 3) + 36 - l / 2 + uiLimite.x, CR_LINHA_Y - l / 2 - 18 * f, l, l};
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

// Os botoes do cristal escolhido: o que fazer agora por ele.
enum { CRB_NADA = 0, CRB_PROXIMO, CRB_ABRIR, CRB_ESCOLHER, CRB_PESSOA, CRB_TODAS, CRB_COMECAR };
static int cr_botoes(int q[2], CacaFilme *prox) {
  int modo = cr_abre(), n = 0;
  if (!ajustes_conquistas() || FAM[crSel / 3].l[crSel % 3].breve) return 0;
  if (modo == 1) {
    if (caca_proximo_filme(caca_por_chave(st.e[crSlot[crSel].e].chave), prox) >= 0) q[n++] = CRB_PROXIMO;
    q[n++] = CRB_ABRIR;
  } else if (modo == 2) q[n++] = CRB_ABRIR;
  else if (crSel / 3 == CQ_FAM_DIRETOR) q[n++] = CRB_PESSOA;
  else if (crSel / 3 == CQ_FAM_TRILHA) q[n++] = CRB_ESCOLHER;
  else if (crSel / 3 == CQ_FAM_PREMIO && caca_n() < CACA_MAX) q[n++] = CRB_COMECAR;
  if (n < 2) q[n++] = CRB_TODAS;
  return n;
}
static void cr_botao(int que, const CacaFilme *prox, char *s, size_t tam, const char **ico) {
  static const char *const ROT[] = { "", "", "Abrir jornada", "Escolher uma jornada", "Encontrar uma pessoa", "Todas as jornadas", "Começar jornada" };
  static const char *const ICO[] = { "", "aj_play", "aj_layout-grid", "aj_plus", "aj_search", "aj_layout-grid", "aj_play" };
  *ico = ICO[que];
  if (que == CRB_PROXIMO) snprintf(s, tam, i18n("Próximo: %s"), prox->titulo);
  else snprintf(s, tam, "%s", i18n(ROT[que]));
}
static int cr_por_botoes(Item *it, int *n) {
  int q[2], k;
  float x = CR_COL;
  CacaFilme p = {0};
  k = cr_botoes(q, &p);
  for (int i = 0; i < k; i++) {
    char s[160];
    const char *ico;
    cr_botao(q[i], &p, s, sizeof s, &ico);
    float w = i ? pn_abre_w(s, ico, 56, qf(C_BTN0 + i)) : fminf(520, pn_botao_w(s, ico));
    poe(it, n, C_BTN0 + i, (GfxRect){x, 722 + CR_MEIO_DY, w, 56});
    x += w + 12;
  }
  return k;
}

// Os filmes que ja contaram para este cristal, na ordem da jornada; passando de
// nove, os nove ultimos (a 90% cabem dez).
#define CR_VISTOS ((int)((CR_LARG + 16) / 102))
static int cr_cartazes(const CqEntrada *e, float y, float a) {
  int ci = caca_por_chave(e->chave), n, k = 0, v[12];
  const CqTrilha *tr = cqd_trilha_buscar(e->chave);
  n = ci >= 0 ? caca_n_filmes(ci) : tr ? tr->n : 0;
  for (int i = n - 1; i >= 0 && k < CR_VISTOS; i--) {
    CacaFilme f = {0};
    DiarioTitulo dt;
    if (ci >= 0) { if (!caca_filme(ci, i, &f)) continue; }
    else f.visto = diario_titulo(0, tr->p[i].imdb, &dt) && dt.vezes > 0;
    if (f.visto) v[k++] = i;
  }
  if (!k || a <= 0) return k;
  for (int i = 0; i < k; i++) {
    CatItem arte;
    CacaFilme f = {0};
    if (ci >= 0) caca_filme(ci, v[k - 1 - i], &f); else snprintf(f.imdb, sizeof f.imdb, "%s", tr->p[v[k - 1 - i]].imdb);
    arte_filme(&f, &arte);
    GfxRect r = {CR_COL + 102 * (float)i, y, 90, 135};
    cor(r, 10, ajustes_vidro() ? NV_C_BG : NV_C_BG_NEUTRAL, a);
    foto(r, arte.poster, 10, a);
  }
  return k;
}

static float cr_bloco(const char *nome, const char *s, float x, float y, float w, float a) {
  texto(PAPEL(BODY_L_STRONG), nome, x, y, w, PRI, a);
  return txt_bloco_corta_bruto(PAPEL(BODY_L), s, GFX_TOK_BYTES(NV_C_GLASS_FG), x, y + 34, w, 32, .86f * a, 4);
}

static void pagina_cristais(float a) {
  char s[256];
  float dy, u = ui_chega(0, &dy), cr, cg, cb;
  if (!ajustes_conquistas() && crSel > 1) { crSel = 0; foco = C_CARD0; }
  int fam = crSel / 3, k = crSel % 3, ligado = ajustes_conquistas(), ganhos = cristais_montar();
  const CqEntrada *e = crSlot[crSel].e >= 0 ? &st.e[crSlot[crSel].e] : NULL;
  const FamLinha *regra = &FAM[fam].l[k];
  texto(PAPEL(DISPLAY), i18n("Cristais"), CQ_X, 62 + UI_TOPO_DY + dy, 700, PRI, a * u);
  float w = largura(PAPEL(DISPLAY), i18n("Cristais"));
  snprintf(s, sizeof s, i18n("%d de %d"), ganhos, CR_N);
  if (ligado) texto(PAPEL(BODY_L), s, CQ_X + w + 22, 76 + UI_TOPO_DY + dy, 400, SEC, a * u);

  jor_cor(fam, &cr, &cg, &cb);
  if (ajustes_vidro()) gfx_luz_canto((GfxRect){0, 0, Q_W, Q_H}, 0, CQ_ANC(430), 440 + CR_MEIO_DY, 820, cr, cg, cb, (.03f + .03f * crSlot[crSel].nivel) * a);
  // O cristal escolhido gira um pouco ao trocar e enche ate o nivel dele.
  float g = f07_c01(uiGira.x), lado = 400 * (.94f + .06f * g);
  u = ui_chega(1, &dy);
  cristal_grande(CQ_ANC(430) - lado / 2, 440 + CR_MEIO_DY - lado / 2 + dy, lado, fam, ligado ? crSlot[crSel].nivel * g : 0, a * u * (.4f + .6f * g));

  u = ui_chega(2, &dy) * g;
  if (!ligado) {
    static const char *const ICO[] = { "aj_sparkles", "aj_layout-grid" };
    texto(PAPEL(HERO), i18n("Cristais desligados"), CQ_ANC(900), 250 + CR_MEIO_DY + dy, 920, PRI, a * u);
    txt_bloco_bruto(PAPEL(BODY_L), i18n("Suas jornadas continuam contando os filmes, na ordem. Nada aparece quando você termina uma."),
                    GFX_TOK_BYTES(NV_C_GLASS_FG), CQ_ANC(900), 336 + CR_MEIO_DY + dy, 860, 32, .8f * a * u, 3);
    float bx = CQ_ANC(900);
    for (int i = 0; i < 2; i++) {
      GfxRect b = {bx, 470 + CR_MEIO_DY + dy, ui_botao_w(i18n(CR_DESL[i]), ""), 56};
      ui_botao(b, C_CARD0 + i, i18n(CR_DESL[i]), ICO[i], "", a * u);
      bx += b.w + 14;
    }
  } else {
    const JorTxtCristal *que = &JORTXT_CRISTAL[crSel];
    int unico = fam == CQ_FAM_TRILHA && !k, top = fam == CQ_FAM_PREMIO && k == 1;
    int passos = fam == CQ_FAM_PREMIO && k != 1 ? 5 : fam == CQ_FAM_TRILHA && k == 1 ? 5 : 4;
    int andando = e && e->total && !unico && !regra->breve;
    float y = (andando ? 150 : 186) + CR_MEIO_DY + dy;
    texto(pn_estilo(60, 700), i18n(regra->nome), CR_COL, y, CR_LARG, PRI, a * u);
    texto(pn_estilo(26, 600), i18n(fam == CQ_FAM_PREMIO && k != 1 && que->que ? que->que : regra->desc), CR_COL, y + 84, CR_LARG, NV_C_GLASS_FG_88, a * u);
    if (andando) {
      // Em andamento: cada degrau diz quantos filmes pede, e os cartazes mostram quais ja contaram.
      static const int TOP[] = { 25, 50, 100, 250 };
      int v = cq_vistos(e), prox = 0, falta = 0;
      y = 316 + CR_MEIO_DY + dy;
      for (int i = 0; i < passos; i++) {
        int alvo = top ? TOP[i] : alvo_nivel(e, i + 1), de = !i ? 0 : top ? TOP[i - 1] : alvo_nivel(e, i);
        float vez_w = 192 + CQ_SOBRA(960.0f) / 5;
        GfxRect t = {CR_COL + vez_w * (float)i, y + 14, vez_w - 16, 6};
        float parte = e->nivel > i ? 1 : e->nivel == i && alvo > de ? fminf(.96f, (float)(v - de) / (float)(alvo - de)) : 0;
        cor(t, 3, NV_C_GLASS_SEG_ON, a * u);
        if (parte > .02f) gfx_cor((GfxRect){t.x, t.y, fmaxf(6, t.w * parte * g), t.h}, .5f, cr, cg, cb, a * u);
        int vez = e->nivel >= i;            // o que ja tem e o proximo; os outros ficam baixos
        texto(PAPEL(BODY), i18n(PASSOS_REGUA[i]), t.x, y + 34, 140, vez ? PRI : SEC, a * u);
        snprintf(s, sizeof s, "%d", alvo);
        texto(PAPEL(BODY), s, t.x + fminf(140, largura(PAPEL(BODY), i18n(PASSOS_REGUA[i]))) + 8, y + 34, 44, SEC, a * u);
        if (!falta && alvo > v) { falta = alvo - v; prox = i; }
      }
      snprintf(s, sizeof s, i18n("%d de %d vistos"), v, e->total);
      if (falta && fam != CQ_FAM_EXPLORADOR) {
        size_t m = strlen(s);
        snprintf(s + m, sizeof s - m, " · ");
        m = strlen(s);
        if (falta == 1) snprintf(s + m, sizeof s - m, i18n("Falta 1 filme para %s"), i18n(PASSOS_REGUA[prox]));
        else snprintf(s + m, sizeof s - m, i18n("Faltam %d filmes para %s"), falta, i18n(PASSOS_REGUA[prox]));
      } else if (crSlot[crSel].obtido && e->ganho) {
        char dt[64];
        size_t m = strlen(s);
        jor_data(e->ganho, dt, sizeof dt);
        snprintf(s + m, sizeof s - m, " · %s", dt);
      }
      texto(PAPEL(BODY_L), s, CR_COL, y + 112, CR_LARG, PRI, a * u);
      cr_cartazes(e, y + 162, a * u);
    } else if (regra->breve) texto(PAPEL(SECTION), i18n("Em breve"), CR_COL, y + 156, 900, SEC, a * u);
    else {
      y = 366 + CR_MEIO_DY + dy;
      float bw = 440 + CQ_SOBRA(960.0f) * .5f, bx = CR_COL + bw + 60;
      if (que->que && (fam != CQ_FAM_PREMIO || k == 1)) cr_bloco(i18n("O que é"), i18n(que->que), CR_COL, y, bw, a * u);
      if (crSlot[crSel].obtido && e) {
        jor_data(e->ganho, s, sizeof s);
        cr_bloco(i18n(e->nome), s, bx, y, bw, a * u);
      } else if (que->fora) cr_bloco(i18n("O que não conta aqui"), i18n(que->fora), bx, y, bw, a * u);
    }
    Item bt[2];
    int nb = 0, q[2];
    CacaFilme pf = {0};
    cr_por_botoes(bt, &nb);
    cr_botoes(q, &pf);
    for (int i = 0; i < nb; i++) {
      char rot[160];
      const char *ico;
      cr_botao(q[i], &pf, rot, sizeof rot, &ico);
      bt[i].r.y += dy;
      if (i) pn_abre(bt[i].r, rot, ico, qf(C_BTN0 + i), a * u); else pn_botao(bt[i].r, rot, ico, qf(C_BTN0 + i), a * u);
    }
  }

  // A prateleira: as seis familias, tres cristais cada.
  for (int i = 0; i < CR_N; i++) {
    u = ui_chega(i / 3, &dy);
    GfxRect r = r_cristal(i);
    r.y += dy;
    if (ligado && crSlot[i].nivel) emblema(r.x, r.y, r.w, &(CqEntrada){.familia = i / 3, .nivel = crSlot[i].nivel}, a * u);
    else emblema(r.x, r.y, r.w, &(CqEntrada){.familia = i / 3}, a * u);
    if (i % 3 || i / 3 != fam) continue;            // so a familia escolhida diz o nome
    static const char *const CURTO[CQ_FAM_N] = {"Trilhas", "Diretores", "Explorador", "Prêmios", "Comunidade", "Temporadas"};
    centro(PAPEL(BODY), i18n(CURTO[i / 3]), (GfxRect){CQ_X + CR_PASSO * (float)(i / 3) + 126 - 140, 962 + CR_BASE_DY, 280, 36}, SEC, a * u);
  }
}

// ------------------------------------------------------------ nenhuma jornada
#define CM_BASE_DY CQ_SOBRA(974.0f)            // os botoes ancoram embaixo; os cartoes, no meio
static GfxRect r_comecar(int i) {
  float w = 556 + CQ_SOBRA(1728.0f) / 3;
  return (GfxRect){CQ_X + (w + 30) * (float)i + uiLimite.x, 300 + CM_BASE_DY * .5f, w, 538};
}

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
      pn_botao(b, i18n("Começar jornada"), "aj_play", 1, a * u * pn_luz(f));
    }
    gfx_sem_transformar();
  }
}

// ----------------------------------------------------------- todas as jornadas
enum { CF_TUDO = 0, CF_SAGA, CF_PREMIO, CF_TRILHA, CF_TEMPORADA, CF_N };
static const char *const CF_ROT[CF_N] = {"Tudo", "Sagas", "Prêmios", "Trilhas", "Temporadas"};
static int catFiltro, catTopo, catVis[CATALOGO_N], catNVis, catVolta = -1;
static NvMola catRol;
static int catDoCristal;       // catalogo ou busca abertos por um cristal: Voltar volta a ele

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

#define CAT_TOPO_DY CQ_SOBRA(54.0f)
#define CAT_LISTA_Y (238.0f + CAT_TOPO_DY)
static GfxRect r_cat(int i) {
  float passo = (CQ_ANC(1728.0f) + 28) / CAT_COL;
  return (GfxRect){CQ_X + passo * (float)(i % CAT_COL) + uiLimite.x, CAT_LISTA_Y + 18 + 384 * ((float)(i / CAT_COL) - catRol.x), passo - 28, 356};
}

static void catalogo_abrir(int volta) {
  catVolta = volta;
  catDoCristal = 0;
  catFiltro = catTopo = 0;
  catRol = nv_mola(0, NV_MV_VIZINHO);
  view = V_CAT;
  catalogo_montar();
  foco = catNVis ? K_ITEM0 : T_ABA0;
}

static GfxRect r_cat_pessoa(void) {
  float w = pn_abre_w(i18n("Encontrar uma pessoa"), "aj_search", PN_FINO_H, qf(B_JOR_CACAR));
  return (GfxRect){CQ_DIR - w, 180 + CAT_TOPO_DY, w, PN_FINO_H};
}

static float cat_aba_w(int i, const char *num) { return pn_aba_w(i18n(CF_ROT[i]), num); }

static void pagina_catalogo(float a) {
  char s[320], k[96];
  float dy, u = ui_chega(0, &dy), x = CQ_X;
  texto(PAPEL(DISPLAY), i18n("Todas as jornadas"), CQ_X, 54 + CAT_TOPO_DY + dy, 1200, PRI, a * u);
  texto(PAPEL(SECTION), i18n("Uma jornada reúne filmes que valem ser vistos juntos."), CQ_X, 118 + CAT_TOPO_DY + dy, 1540, NV_C_GLASS_FG_88, a * u);
  for (int i = 0; i < CF_N; i++) {
    int n = catalogo_contar(i), id = T_ABA0 + i;
    if (!n) continue;
    snprintf(s, sizeof s, "%d", n);
    float on = foco_vivo(&catFiltro, i, i == catFiltro), w = cat_aba_w(i, s);
    GfxRect r = {x, 180 + CAT_TOPO_DY + dy, w, PN_FINO_H};
    pn_aba(r, i18n(CF_ROT[i]), s, on, qf(id), a * u);
    x += w + 8;
  }
  { GfxRect r = r_cat_pessoa();
    r.y += dy;
    pn_abre(r, i18n("Encontrar uma pessoa"), "aj_search", qf(B_JOR_CACAR), a * u); }
  GfxRecorteAnt rec = gfx_recorte_dentro(0, CAT_LISTA_Y, Q_W, Q_H - CAT_LISTA_Y);
  for (int i = 0; i < catNVis; i++) {
    CacaTrilha t;
    GfxRect r = r_cat(i);
    int total, v, id = K_ITEM0 + i;
    if (r.y > Q_H || r.y + r.h < CAT_LISTA_Y || !caca_trilha(catVis[i], &t)) continue;
    cat_chave(&t, k, sizeof k);
    v = cat_vistos(k, &total);
    int fam = cat_familia(&t, k);
    float f = qf(id);
    u = ui_chega(1 + (i % CAT_COL + i / CAT_COL) / 2, &dy);
    r.y += dy;
    float cr, cg, cb;
    GfxRect g = pn_maior(r, 5, 5, f), fio = pn_maior(g, 1.5f, 1.5f, 1);
    jor_cor(fam, &cr, &cg, &cb);
    // Como os cartoes do Perfil: parado, cartazes, nome e conta; em foco o texto sobe e explica.
    if (pn_luz(f) > .004f && !gfx_efeitos_minimos()) gfx_sombra_caixa_sob(g, PN_CARTAO_R, 0, 16, 40, NV_C_PN_SOMBRA_LARGA, a * u * pn_luz(f));
    gfx_cor(fio, (PN_CARTAO_R + 1.5f) / fio.h, 1, 1, 1, a * u * (.08f + .48f * pn_luz(f)));
    cor(g, PN_CARTAO_R, ajustes_vidro() ? NV_C_PANEL : NV_C_SOLID_INFO, a * u);
    if (ajustes_vidro()) gfx_luz_canto(g, PN_CARTAO_R, g.w * .5f, 40, 330, cr, cg, cb, (.05f + .11f * pn_luz(f)) * a * u);
    ui_leque((GfxRect){r.x + 24, r.y + 24, r.w - 48, 0}, 115, k, -1, fam, a * u);
    float lk = pn_luz(f), y = r.y + 242 - 28 * f07_c01(f);
    int nivel = cqregra_nivel(v, total, 0);
    if (nivel) emblema(r.x + r.w - 72, y + 24, 48, &(CqEntrada){.familia = fam, .nivel = nivel}, a * u);
    // O nome inteiro do Oscar internacional nao cabe e, cortado, igualava os dois premios.
    texto(TXT_CB_24B, strstr(t.lista, "oscar-filme-internacional") ? i18n("Melhor Filme Internacional") : i18n(t.nome), r.x + 24, y, r.w - 44, PRI, a * u);
    if (total && v) snprintf(s, sizeof s, i18n("%d de %d vistos"), v, total);
    else if (total) snprintf(s, sizeof s, i18n("%d títulos"), total);
    else snprintf(s, sizeof s, "%s", tipo_jornada_txt(t.tipo));
    { const float c[3] = {cr + (1 - cr) * .25f, cg + (1 - cg) * .25f, cb + (1 - cb) * .25f};
      texto(PAPEL(BODY), s, r.x + 24, y + 34, 300, v ? pn_rgb(c, 255) : SEC, a * u); }
    if (lk > .004f) txt_bloco_corta_bruto(PAPEL(BODY), jortxt_jornada(t.tipo, t.alvo, t.lista), GFX_TOK_BYTES(NV_C_GLASS_FG), r.x + 24, y + 68, r.w - (nivel ? 104 : 46), 26, .86f * a * u * lk, 2);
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
  return (GfxRect){CQ_X + PES_TECLA * (float)i + uiLimite.x * (foco < B_PESSOA0), 217 + PES_TOPO_DY, PES_TECLA - (i >= 26 ? 5.5f : 9.5f), 56};
}
static GfxRect r_rosto(int i) {
  float f = qf(B_PESSOA0 + i), w = 200 * (1 + (NV_MV_FOCO_ROSTO - 1) * f), h = w * 1.3f;
  return (GfxRect){CQ_X + PES_PASSO * (float)(i - pesTopo) + 100 - w / 2 + uiLimite.x * (foco >= B_PESSOA0), 592 + PES_MEIO_DY - h - 6 * f, w, h};
}
static const char *papel_nome(int tipo);
static GfxRect r_papel(int i) {           // encostados na margem direita, cada um do tamanho do nome
  float x = CQ_DIR, w = 0;
  for (int k = 3; k >= i; k--) { w = fmaxf(130, pn_botao_w(papel_nome(PES_TIPO[k]), NULL)); x -= w + (k < 3 ? 12 : 0); }
  return (GfxRect){x, 712 + PES_BASE_DY, w, 56};
}

static const char *papel_nome(int tipo) {
  return i18n(tipo == CACA_DIRECAO ? "Diretor" : tipo == CACA_ATUACAO ? "Atuação" : tipo == CACA_MUSICA ? "Música" : "Fotografia");
}

static void pagina_pessoas(float a) {
  float dy, u = ui_chega(0, &dy), rr, gg, bb;
  char s[160];
  int total = pes_total();
  ajustes_acento_tinta(&rr, &gg, &bb);
  texto(PAPEL(DISPLAY), i18n("Encontrar uma pessoa"), CQ_X, 58 + PES_TOPO_DY + dy, 1200, PRI, a * u);
  if (consulta[0]) {
    texto(PAPEL(HERO), consulta, CQ_X, 122 + PES_TOPO_DY + dy, 1400, PRI, a * u);
    gfx_cor((GfxRect){CQ_X + 6 + fminf(1400, largura(PAPEL(HERO), consulta)), 132 + PES_TOPO_DY + dy, 3, 48}, .5f, rr, gg, bb, a * u);
  } else texto(PAPEL(SECTION), i18n(pesN ? "Digite um nome, ou comece por quem fez o que você já viu." : "Digite pelo menos 3 letras."), CQ_X, 146 + PES_TOPO_DY + dy, 1400, NV_C_GLASS_FG_88, a * u);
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
    if (m) texto(PAPEL(SECTION), i18n(m), CQ_X, 340 + PES_TOPO_DY, 1400, SEC, a);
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
      GfxRect n = {CQ_X + PES_PASSO * (float)(i - pesTopo) - (PES_PASSO - 200) / 2 + uiLimite.x * (foco >= B_PESSOA0), 606 + PES_MEIO_DY + dy, PES_PASSO, 34};
      float nw = fminf(largura(PAPEL(BODY_L_STRONG), p->nome) + 32, PES_PASSO);
      pn_material((GfxRect){n.x + (n.w - nw) / 2, n.y - 3, nw, 40}, 1, 0, f, a * u);
      centro(i == pesAtual ? PAPEL(BODY_L_STRONG) : PAPEL(BODY_L), p->nome, n, pn_tinta_botao(i == pesAtual ? PRI : SEC, f), a * u);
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
  jor_pedra(&ci, e.familia, CQ_X, 696 + PES_BASE_DY + dy, 88, tem ? nivel_caca(&ci) : 0, tem ? nivel_caca(&ci) : 0, a * u);
  if (tem) snprintf(s, sizeof s, i18n("%d de %d vistos"), ci.vistos, ci.total);
  else snprintf(s, sizeof s, "%s", p->tmdb ? i18n(ci.estado == CACA_ERRO ? "Sem conexão" : "Carregando filmografia…") : pesFalhou && !consulta[0] ? i18n("Sem conexão") : p->nome);
  texto(PAPEL(TITLE), s, CQ_X + 112, 704 + PES_BASE_DY + dy, 800, PRI, a * u);
  texto(PAPEL(BODY_L), i18n(cheia ? "Limite de jornadas atingido" : ativa >= 0 ? "Abrir jornada" : "Começar jornada"), CQ_X + 112, 744 + PES_BASE_DY + dy, 800, SEC, a * u);
  for (int i = 0; i < 4; i++) {
    int id = B_PAPEL_DIR + i, sel = PES_TIPO[i] == tipo;
    GfxRect r = r_papel(i);
    if (!consulta[0]) break;             // a sugestao ja traz o papel certo
    r.y += dy;
    pn_pilula(r, papel_nome(PES_TIPO[i]), NULL, NULL, PRI, 0, (float)sel, qf(id), a * u);
  }
  if (!tem) return;
  int n = caca_n_filmes(idx), vao = 134, cabe = (int)((CQ_ANC(1728.0f) + 21) / 134), ini = 0;
  if (n > cabe) { int pr = caca_proximo_filme(idx, NULL); ini = pr > 6 ? pr - 6 : 0; if (ini > n - cabe) ini = n - cabe; }
  for (int i = 0; i < cabe && ini + i < n; i++) {
    CacaFilme f;
    CatItem arte;
    if (!caca_filme(idx, ini + i, &f)) continue;
    arte_filme(&f, &arte);
    GfxRect r = {CQ_X + (float)(vao * i), 812 + PES_BASE_DY + dy, 113, 170};
    float k = f07_c01(pesAssenta / 380 - .05f * (float)i);
    cor(r, 8, ajustes_vidro() ? NV_C_BG : NV_C_BG_NEUTRAL, a * u);
    foto(r, arte.poster, 8, a * u * (f.visto ? 1 : .32f) * (.3f + .7f * k));
  }
}

static void busca_abrir(int volta) {
  pesVolta = volta;
  catDoCristal = 0;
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
    float x = CQ_X;
    char s[16];
    for (int i = 0; i < CF_N; i++) {
      int q = catalogo_contar(i);
      if (!q) continue;
      snprintf(s, sizeof s, "%d", q);
      float w = cat_aba_w(i, s);
      poe(it, &n, T_ABA0 + i, (GfxRect){x, 180 + CAT_TOPO_DY, w, PN_FINO_H});
      x += w + 8;
    }
    poe(it, &n, B_JOR_CACAR, r_cat_pessoa());
    for (int i = 0; i < catNVis; i++) { GfxRect r = r_cat(i); if (r.y > CAT_LISTA_Y - 8 && r.y < Q_H - 100) poe(it, &n, K_ITEM0 + i, r); }
  } else if (hubSub == HUB_CONQUISTAS) {
    if (!ajustes_conquistas()) {
      float x = CQ_ANC(900);
      for (int i = 0; i < 2; i++) { float w = ui_botao_w(i18n(CR_DESL[i]), ""); poe(it, &n, C_CARD0 + i, (GfxRect){x, 470 + CR_MEIO_DY, w, 56}); x += w + 14; }
    } else {
      for (int i = 0; i < CR_N; i++) poe(it, &n, C_CARD0 + i, r_cristal(i));
      cr_por_botoes(it, &n);
    }
  } else {
    char q[16];
    for (int i = 0; i < nSug; i++) poe(it, &n, B_SUG0 + i, r_comecar(i));
    snprintf(q, sizeof q, "%d", caca_n_trilhas());
    float w = ui_botao_w(i18n("Encontrar uma pessoa"), "");
    poe(it, &n, B_JOR_CACAR, (GfxRect){CQ_X, 918 + CM_BASE_DY, w, 56});
    poe(it, &n, B_JOR_NOVA, (GfxRect){CQ_X + 14 + w, 918 + CM_BASE_DY, ui_botao_w(i18n("Todas as jornadas"), q), 56});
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
    if (foco == B_JOR_CACAR) { if (dx < 0) foco = T_ABA0 + catFiltro; else if (dx) ui_limite(dx); return; }
    for (int i = foco - T_ABA0 + dx; dx && i >= 0 && i < CF_N; i += dx)
      if (catalogo_contar(i)) { foco = T_ABA0 + i; catFiltro = i; catTopo = 0; catalogo_montar(); return; }
    if (dx > 0) foco = B_JOR_CACAR; else if (dx) ui_limite(dx);
    return;
  }
  if (hubSub == HUB_CONQUISTAS) {
    int i = crSel + dx;
    int n = ajustes_conquistas() ? CR_N : 2;      // desligados: so os dois botoes
    CacaFilme p;
    int q[2], nb = cr_botoes(q, &p);
    if (foco >= C_BTN0 && foco < C_BTN0 + 2) {
      int b = foco - C_BTN0 + dx;
      if (dy > 0) foco = C_CARD0 + crSel;
      else if (dx) { if (b < 0 || b >= nb) ui_limite(dx); else foco = C_BTN0 + b; }
      return;
    }
    if (dy < 0 && nb) { foco = C_BTN0; return; }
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
  catDoCristal = 0;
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
    if (foco == B_JOR_CACAR) { busca_abrir(V_HUB); return; }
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
    CacaFilme p = {0};
    int q[2], nb = cr_botoes(q, &p), b = foco - C_BTN0, modo = cr_abre();
    int que = b >= 0 && b < nb ? q[b] : nb && !modo ? q[0] : CRB_ABRIR;   // na prateleira, OK abre a jornada
    if (que == CRB_TODAS || que == CRB_ESCOLHER) { catalogo_abrir(V_HUB); catDoCristal = 1; return; }
    if (que == CRB_COMECAR) {
      static const char *const L[3] = { "oscar-melhor-filme", "", "oscar-filme-internacional" };
      int k = crSel % 3;
      const CqTrilha *tr = L[k][0] ? cqd_trilha_buscar(L[k]) : NULL;
      int novo = caca_criar(tr ? CACA_TRILHA : CACA_TOP_TMDB, 0, L[k], tr ? tr->nome : i18n("250 mais bem avaliados (TMDB)"), "");
      if (novo < 0) { ui_limite(1); return; }
      ui_criada(novo);
      jorVoltaVista = V_HUB;
      return;
    }
    if (que == CRB_PESSOA) { busca_abrir(V_HUB); catDoCristal = 1; return; }
    if (que == CRB_PROXIMO) {
      pediuFilme = p;
      snprintf(pediuImdb, sizeof pediuImdb, "%s", p.imdb);
      pediuTitulo = 1;
      return;
    }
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
  if (catDoCristal && (view == V_BUSCA || view == V_CAT)) {
    if (view == V_BUSCA) spotpessoa_pedir("", SDL_GetTicks());
    catDoCristal = 0;
    view = V_HUB; hubSub = HUB_CONQUISTAS; foco = C_CARD0 + crSel;
    return;
  }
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
