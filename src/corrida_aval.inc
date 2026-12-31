#include "txtprata.h"
// AVALIACOES DA PAGINA CORRIDA (29/12). Desenho: fluxo-detalhes.pen, "Avaliacoes ·
// Lista" e "· Regua"; movimento: "Specs · Avaliacoes · animacao e efeitos".
// As fontes sao as ligadas em Ajustes > Notas no titulo; a cor e a do filme e so
// o tom muda com a nota. Toca ao chegar na tela; qualquer tecla salta para o fim.
// Incluido por corrida.inc.

static int   cbCorAvVisao = -1;       // 0 lista, 1 regua (-1 = ainda nao lida)
static int   cbCorAvPulou;            // uma tecla levou a animacao ao fim
static float cbCorAvUlt, cbCorAvT;    // relogio da visita e o que o desenho usa

#define CR_AV_FIM 99.0f
#define CR_AV_ARQ "avaliacoes-visao.txt"

static int cbCorAvVisaoLer(void) {
  if (cbCorAvVisao < 0) {
    char *s = dados_ler(CR_AV_ARQ);
    cbCorAvVisao = s && s[0] == '1';
    free(s);
  }
  return cbCorAvVisao;
}
static void cbCorAvVisaoAlternar(void) {
  cbCorAvVisao = !cbCorAvVisaoLer();
  dados_gravar_leve(CR_AV_ARQ, cbCorAvVisao ? "1" : "0");
  cbCorAvPulou = 0; cbCorAvUlt = 1e9f;   // a outra visao entra com o movimento dela
}

// ---- relogio e curvas ---------------------------------------------------------
static float cbCorAvQ(float inicio, float dur) {   // saida quartica
  float k = 1.0f - anim_clamp((cbCorAvT - inicio) / dur, 0.0f, 1.0f);
  return 1.0f - k * k * k * k;
}
static float cbCorAvS(float inicio, float dur) {   // entrada e saida suaves
  float k = anim_clamp((cbCorAvT - inicio) / dur, 0.0f, 1.0f);
  return k * k * (3.0f - 2.0f * k);
}
// "Surgir": opacidade e escala a partir do centro da base. Devolve a opacidade.
static float cbCorAvSurge(float cx, float base, float inicio, float zoom, GfxTransforma *ant) {
  float a = cbCorAvQ(inicio, 0.7f);
  *ant = gfx_transforma_ler();
  if (a < 0.999f) gfx_transformar_sobre(cx, base, 1.0f - zoom * (1.0f - a), 0.0f, 0.0f);
  return a;
}
static void cbCorAvVolta(GfxTransforma ant) { gfx_transforma_por(ant); }
static void cbCorAvTexto(TxtEstilo est, const char *s, unsigned cor, float x, float y, float inicio, float a) {
  GfxTransforma ant;
  float k = cbCorAvSurge(x, y + 24.0f, inicio, 0.05f, &ant);
  cbTexto(est, s, cor, x, y, a * k);
  cbCorAvVolta(ant);
}

// Os algarismos rolam para cima ate o valor (1,5 s, 0,11 s de atraso por coluna).
// Virgula, barra e "de" nao rolam.
static float cbCorAvLarg(TxtEstilo est, const char *s) {
  float w = 0.0f;
  for (; *s; s++) { char c[2] = { *s, 0 }; w += (float)txt_largura(est, c); }
  return w;
}
static void cbCorAvRola(TxtEstilo est, const char *s, const float *cor, float x, float y, float inicio, float a) {
  int i, col = 0;
  const int prata = est == TXT_V2_NUM150;
  const float x0=x, largura=prata ? cbCorAvLarg(est,s) : 0;
  const float brilho=prata ? -0.28f + 1.56f * cbCorAvS(inicio + 1.6f, 2.65f) : 0;
  for (i = 0; s[i]; i++) {
    char c[2] = { s[i], 0 };
    TxtLinha l = txt_linha(est, c, 255, 255, 255, 255);
    int dig = s[i] >= '0' && s[i] <= '9';
    float t = cbCorAvT - inicio - (float)col * 0.11f, av = a * anim_clamp(t / 0.3f, 0.0f, 1.0f);
    if (dig && t < 1.5f) {
      float k = 1.0f - anim_clamp(t / 1.5f, 0.0f, 1.0f), roll = k * k * k * k * (float)(7 + col * 4);
      float pos = (float)(s[i] - '0') - roll, h = (float)l.h, passo = h * 0.75f;
      int base = (int)floorf(pos), j;
      float f = pos - (float)base;
      GfxRecorteAnt ant = gfx_recorte_dentro(x - 4.0f, y, (float)l.w + 8.0f, h);
      for (j = 0; j < 2; j++) {
        char d[2] = { (char)('0' + (((base + j) % 10) + 10) % 10), 0 };
        float dy = ((float)j - f) * passo, some = 1.0f - anim_clamp((fabsf(dy) - h * 0.3f) / (h * 0.42f), 0.0f, 1.0f);
        TxtLinha g = txt_linha(est, d, 255, 255, 255, 255);
        if (prata && largura>0) txt_prata(g,x,y+dy,(x-x0)/largura,largura,brilho,av*some);
        else txt_desenhar_tom(g, x, y + dy, cor[0], cor[1], cor[2], av * some);
      }
      gfx_recorte_voltar(ant);
    } else if (prata && largura>0) txt_prata(l,x,y,(x-x0)/largura,largura,brilho,av);
    else txt_desenhar_tom(l, x, y, cor[0], cor[1], cor[2], av);
    x += (float)l.w;
    if (dig) col++;
  }
}
// ---- fontes -------------------------------------------------------------------
typedef struct { int f, n100, cru; } CrFonte;
typedef struct { CrFonte v[EX_NFONTES]; int n, media, critica, publico, mdb; } CrNotas;

static void cbCorAvNotas(CrNotas *o) {
  int f, soma = 0, cs = 0, cq = 0, ps = 0, pq = 0, i, j;
  memset(o, 0, sizeof *o);
  for (f = 0; f < EX_NFONTES; f++) {
    int cru = extras_nota(f), n100;
    // extras_nota ja filtra as fontes desativadas. notaTitulo vale so para o hero.
    if (f == EX_IMDB && !cru && ajustes_mdblist_fonte(EX_IMDB)) cru = notaDe(idx);
    if (cru <= 0 || (n100 = nf_norm100(f, cru)) <= 0) continue;
    if (nf_grupo(f) == NF_AGREGADA) { o->mdb = n100; continue; }   // ja e uma media: fora da conta
    o->v[o->n++] = (CrFonte){ f, n100, cru };
    soma += n100;
    if (nf_grupo(f) == NF_CRITICA) { cs += n100; cq++; } else { ps += n100; pq++; }
  }
  // Da maior para a menor.
  for (i = 1; i < o->n; i++) {
    CrFonte x = o->v[i];
    for (j = i - 1; j >= 0 && o->v[j].n100 < x.n100; j--) o->v[j + 1] = o->v[j];
    o->v[j + 1] = x;
  }
  o->media = o->n ? (soma + o->n / 2) / o->n : 0;
  o->critica = cq ? (cs + cq / 2) / cq : 0;
  o->publico = pq ? (ps + pq / 2) / pq : 0;
}
// A nota como o site a escreve ("92%", "3,5 de 4").
static void cbCorAvOriginal(const CrFonte *v, char *dst, size_t cap) {
  char t[16], virg[8];
  badge_nota_texto(virg, sizeof virg, 15);
  if (v->f == EX_METACRITIC) { snprintf(dst, cap, i18n("%s de %d"), (snprintf(t, sizeof t, "%d", v->n100), t), 100); return; }
  if (v->f == EX_TMDB) { badge_nota_texto(t, sizeof t, v->n100); snprintf(dst, cap, i18n("%s de %d"), t, 10); return; }
  if (nf_escala_max(v->f) == 100) { snprintf(dst, cap, "%d%%", v->n100); return; }
  nf_texto(v->f, v->cru, strchr(virg, ',') != NULL, 0, t, sizeof t);
  if (strchr(t, '%')) snprintf(dst, cap, "%s", t);
  else snprintf(dst, cap, i18n("%s de %d"), t, nf_escala_max(v->f));
}
// A marca em branco, centrada em (cx, cy) e cabendo em `lado`.
static void cbCorAvMarca(int f, int n100, float cx, float cy, float lado, float a) {
  static const char *const ARQ[EX_NFONTES] = {
    [EX_TRAKT] = "mono_trakt", [EX_IMDB] = "mono_imdb", [EX_TMDB] = "mono_tmdb", [EX_TOMATOES] = "mono_tomatoes",
    [EX_AUDIENCE] = "mono_popcorn", [EX_METACRITIC] = "mono_metacritic", [EX_LETTERBOXD] = "mono_letterboxd",
    [EX_METAUSER] = "mono_metacritic" };
  const char *nome = f >= 0 && f < EX_NFONTES ? ARQ[f] : NULL;
  if (f == EX_TOMATOES && n100 < 60) nome = "mono_splat";
  if (nome) {
    const char *arq = extras_caminho_marca_nome(nome);
    GLuint tex = arq[0] && !tex_falhou(arq) ? tex_obter(arq) : 0;
    if (tex) {
      float asp = tex_aspecto(arq), w, h;
      if (asp <= 0.0f) asp = 1.0f;
      w = asp >= 1.0f ? lado : lado * asp; h = w / asp;
      gfx_tex_aspect_atual = 0.0f;
      gfx_rect((GfxRect){ cx - w * 0.5f, cy - h * 0.5f, w, h }, tex, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, 0.92f * a);
    }
  } else {
    const char *t = f == EX_MAL ? "MAL" : f == EX_EBERT ? "EBERT" : "MDB";
    float w = cbTextoLarg(TXT_CB_14B, t) + 14.0f;
    if (lado >= 40.0f) gfx_anel((GfxRect){ cx - w * 0.5f, cy - 13.0f, w, 26.0f }, 0.28f, 2.0f, 1, 1, 1, 0.9f * a);   // no pino o aro ja emoldura
    cbTexto(TXT_CB_14B, t, NV_C_GLASS_FG, cx - w * 0.5f + 7.0f, cy - 9.0f, a);
  }
}

// A barra acetinada: cresce da esquerda e depois um brilho a cruza.
static void cbCorAvBarra(GfxRect tr, float pct, const float *base, float inicio, float a) {
  float g = cbCorAvQ(inicio, 1.5f), c[3][3], x;
  const float pos[3] = { 0.0f, 0.85f, 1.0f };
  unsigned cor[3];
  GfxRect r = tr;
  int k;
  gfx_cor(tr, 0.5f, 1, 1, 1, 0.10f * a);
  if (g <= 0.001f) return;
  r.w = fmaxf(tr.h, tr.w * anim_clamp(pct, 0.02f, 1.0f) * g);
  for (k = 0; k < 3; k++) {
    c[0][k] = base[k] * 0.89f;
    c[1][k] = anim_mistura(base[k], 1.0f, 0.128f);
    c[2][k] = anim_mistura(base[k], 1.0f, 0.15f);
  }
  for (k = 0; k < 3; k++) cor[k] = cbRgb(c[k], a);
  gfx_degrade(r, r.h * 0.5f, 1, 3, pos, cor);
  x = -0.28f + 1.56f * cbCorAvS(inicio + 1.5f, 2.2f);
  if (x > -0.2f && x < 1.2f) {
    const float p2[3] = { 0.0f, 0.5f, 1.0f };
    const unsigned br[3] = { NV_C_CORRIDA_C_FFFFFF_00, NV_C_CORRIDA_C_FFFFFF_00 | (unsigned)(92.0f * a), NV_C_CORRIDA_C_FFFFFF_00 };
    float bw = fmaxf(16.0f, r.w * 0.19f);
    GfxRecorteAnt ant = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
    gfx_degrade((GfxRect){ r.x + r.w * x - bw * 0.5f, r.y, bw, r.h }, 0.0f, 1, 3, p2, br);
    gfx_recorte_voltar(ant);
  }
}

// Os dois paineis da tela: o cartao cresce ate o pe; o das fontes, ate a margem direita.
#define CR_AV_PX CR_XE(728.0f)
#define CR_AV_PAINEL { CR_AV_PX, CR_TP(216.0f), CR_DIR - CR_AV_PX, 456.0f + CR_FOLGA }
// ---- o cartao da media ----------------------------------------------------------
static void cbCorAvCartao(const CrNotas *o, float a) {
  GfxRect r = { CR_X, CR_TP(216.0f), 600.0f, 768.0f + CR_FOLGA };
  const float yM = r.y + CR_FOLGA * 0.5f, yP = r.y + CR_FOLGA;   // a media no meio do vao; critica e publico no pe
  const Acetinado *m = cbAcet();
  static const float K[3] = { 0.0f, 0.24f, 0.52f }, D[3] = { 1.0f, 0.92f, 0.82f };
  const float p[4] = { 0, .16f, .56f, 1 };
  unsigned c[4], tinta = cbRgb(m->tinta, 1.0f);
  int i, nivel = cbCorNivel(o->media);
  char s[64];
  GfxTransforma ant;
  float k;
  for (i = 0; i < 4; i++) {
    // Luz difusa no alto, base mais profunda. Preserva o tom do titulo.
    float cor[3];
    for (int canal=0; canal<3; canal++) {
      float base=anim_mistura(m->cima[canal],m->baixo[canal],p[i]);
      cor[canal]=i==0 ? anim_mistura(base,1,.075f) : i==3 ? base*.91f : base;
    }
    float y = 0.299f * cor[0] + 0.587f * cor[1] + 0.114f * cor[2], v[3];
    int j;
    for (j = 0; j < 3; j++) v[j] = (cor[j] + (y - cor[j]) * K[nivel]) * D[nivel];
    c[i] = cbRgb(v, a);
  }
  gfx_sombra_caixa(r, 24.0f, 0, 16, 36, movfoco_cor(0, 0, 0, 0.45f * a));
  gfx_degrade(r, 24.0f, 0, 4, p, c);
  for (i = 0; i < 2; i++) {
    const char *arq = extras_caminho_marca_nome(i ? "louro_d" : "louro_e");
    GLuint tex = tex_obter(arq);
    if (!tex) continue;
    k = cbCorAvSurge(r.x + (i ? 474.0f : 126.0f), yM + 436.0f, 0.10f, 0.07f, &ant);
    gfx_tex_aspect_atual = 0.0f;
    gfx_rect((GfxRect){ r.x + (i ? 374.0f : 26.0f), yM + 86.0f, 200.0f, 350.0f }, tex, GFX_TEXTO, 0, 0, 0, 0.0f,
             m->tinta[0], m->tinta[1], m->tinta[2], a * k);
    cbCorAvVolta(ant);
  }
  snprintf(s, sizeof s, "%d", o->media);
  cbCorAvRola(TXT_V2_NUM150, s, m->tinta, r.x + (r.w - cbCorAvLarg(TXT_V2_NUM150, s)) * 0.5f, yM + 160.0f, 0.25f, a);
  cbCorAvTexto(TXT_CB_28B, i18n("Média das fontes"), tinta, r.x + (r.w - cbTextoLarg(TXT_CB_28B, i18n("Média das fontes"))) * 0.5f, yM + 470.0f, 0.55f, a);
  snprintf(s, sizeof s, i18n(o->n == 1 ? "de 100 · %d fonte" : "de 100 · %d fontes"), o->n);
  cbCorAvTexto(TXT_CB_22R, s, tinta, r.x + (r.w - cbTextoLarg(TXT_CB_22R, s)) * 0.5f, yM + 522.0f, 0.70f, a * 0.86f);
  gfx_cor((GfxRect){ r.x + 48.0f, yP + 590.0f, 504.0f, 1.0f }, 0, m->tinta[0], m->tinta[1], m->tinta[2], 0.2f * a * cbCorAvQ(0.85f, 0.7f));
  gfx_cor((GfxRect){ r.x + 300.0f, yP + 626.0f, 1.0f, 96.0f }, 0, m->tinta[0], m->tinta[1], m->tinta[2], 0.2f * a * cbCorAvQ(0.95f, 0.7f));
  for (i = 0; i < 2; i++) {
    int v = i ? o->publico : o->critica;
    float x = r.x + (i ? 344.0f : 80.0f), d = i ? 0.15f : 0.0f;
    k = cbCorAvSurge(x + 26.0f, yP + 700.0f, 0.95f + d, 0.05f, &ant);
    gfx_icone((GfxRect){ x, yP + 648.0f, 52.0f, 52.0f }, i ? "aj_popcorn" : "aj_feather", m->tinta[0], m->tinta[1], m->tinta[2], a * k);
    cbCorAvVolta(ant);
    if (v > 0) {
      snprintf(s, sizeof s, "%d", v);
      cbCorAvRola(TXT_CB_52B, s, m->tinta, x + 72.0f, yP + 636.0f, 1.0f + d, a);
    } else {
      cbCorAvTexto(TXT_CB_52B, "—", tinta, x + 72.0f, yP + 636.0f, 1.0f + d, a * 0.72f);
    }
    cbCorAvTexto(TXT_CB_19M, i18n(i ? "Público" : "Crítica"), tinta, x + 74.0f, yP + 706.0f, 1.10f + d, a * 0.86f);
  }
}

// ---- Lista: critica | publico ---------------------------------------------------
static void cbCorAvLinha(const CrFonte *v, float x, float y, float w, float h, int ordem, float a) {
  float d = 0.14f * (float)ordem, cy = y + h * 0.5f, k, cor[3];
  char orig[48], num[8];
  GfxTransforma ant;
  cbCorTom(cbCorNivel(v->n100), &cor[0], &cor[1], &cor[2]);
  k = cbCorAvSurge(x + 24.0f, cy + 20.0f, 0.20f + d, 0.05f, &ant);
  cbCorAvMarca(v->f, v->n100, x + 24.0f, cy, 42.0f, a * k);
  cbCorAvVolta(ant);
  cbCorAvTexto(TXT_CB_20B, nf_nome(v->f), NV_C_GLASS_FG, x + 66.0f, cy - 24.0f, 0.28f + d, a);
  cbCorAvOriginal(v, orig, sizeof orig);
  cbCorAvTexto(TXT_CB_18S, orig, NV_C_GLASS_FG_62, x + 66.0f, cy + 2.0f, 0.36f + d, a);
  cbCorAvBarra((GfxRect){ x + 254.0f, cy - 3.0f, w - 338.0f, 6.0f }, (float)v->n100 / 100.0f, cor, 0.50f + d, a);
  snprintf(num, sizeof num, "%d", v->n100);
  cbCorAvRola(TXT_CB_32B, num, cor, x + w - cbCorAvLarg(TXT_CB_32B, num), cy - 20.0f, 0.50f + d, a);
}
static void cbCorAvLista(const CrNotas *o, float a) {
  const GfxRect P = CR_AV_PAINEL;
  int lado, i, n[2] = { 0, 0 }, maior;
  float h, w = (P.w - 120.0f) * 0.5f;   // 488
  gfx_cor(P, 24.0f / P.h, 1, 1, 1, 0.08f * a);
  gfx_cor((GfxRect){ P.x + P.w * 0.5f, P.y + 22.0f, 1.0f, P.h - 44.0f }, 0, 1, 1, 1, 0.12f * a);
  for (i = 0; i < o->n; i++) n[nf_grupo(o->v[i].f) == NF_CRITICA ? 0 : 1]++;
  maior = n[0] > n[1] ? n[0] : n[1];
  h = fminf(61.0f, (P.h - 88.0f) / (float)(maior > 0 ? maior : 1));
  for (lado = 0; lado < 2; lado++) {
    float x = P.x + (lado ? P.w * 0.5f + 28.0f : 32.0f), y = P.y + 80.0f;
    int media = lado ? o->publico : o->critica, ordem = 0;
    float cor[3];
    char s[8];
    gfx_icone((GfxRect){ x, P.y + 25.0f, 26.0f, 26.0f }, lado ? "aj_popcorn" : "aj_feather",
              GFX_TOK_RGB(NV_C_GLASS_FG), a * cbCorAvQ(0.20f, 0.7f));
    cbCorAvTexto(TXT_CB_24B, i18n(lado ? "Público" : "Crítica"), NV_C_GLASS_FG, x + 36.0f, P.y + 24.0f, 0.20f, a);
    if (media > 0) {
      cbCorTom(cbCorNivel(media), &cor[0], &cor[1], &cor[2]);
      snprintf(s, sizeof s, "%d", media);
      cbCorAvRola(TXT_CB_40B, s, cor, x + w - cbCorAvLarg(TXT_CB_40B, s), P.y + 14.0f, 0.50f, a);
    }
    gfx_cor((GfxRect){ x, P.y + 70.0f, w, 1.0f }, 0, 1, 1, 1, 0.14f * a);
    for (i = 0; i < o->n; i++) {
      if ((nf_grupo(o->v[i].f) == NF_CRITICA ? 0 : 1) != lado) continue;
      cbCorAvLinha(&o->v[i], x, y, w, h, ordem++, a);
      y += h;
    }
    if (!ordem) cbTexto(TXT_CB_19M, i18n("Nenhuma fonte ligada"), NV_C_GLASS_FG_62, x, y + 14.0f, a);
    // A nota do MDBList ja e uma media: aparece, mas fora da conta.
    if (!lado && o->mdb > 0 && y + 92.0f <= P.y + P.h) {
      float am = a * cbCorAvQ(0.20f + 0.14f * (float)ordem, 0.7f);
      char t[8];
      gfx_cor((GfxRect){ x, y + 6.0f, w, 1.0f }, 0, 1, 1, 1, 0.12f * am);
      cbTexto(TXT_CB_18S, i18n("Fora da média"), NV_C_GLASS_FG_62, x, y + 20.0f, am);
      cbCorAvMarca(EX_MDBSCORE, o->mdb, x + 24.0f, y + 72.0f, 42.0f, am);
      cbTexto(TXT_CB_20B, "MDBList", NV_C_GLASS_FG, x + 66.0f, y + 48.0f, am);
      cbTexto(TXT_CB_18S, i18n("Já é uma média de outras fontes"), NV_C_GLASS_FG_62, x + 66.0f, y + 74.0f, am);
      snprintf(t, sizeof t, "%d", o->mdb);
      cbCorDir(TXT_CB_32B, t, NV_C_GLASS_FG_66, x + w, y + 56.0f, am);
    }
  }
}

// ---- Regua: cada fonte no seu ponto ----------------------------------------------
static void cbCorAvRegua(const CrNotas *o, float a) {
  const GfxRect P0 = CR_AV_PAINEL;
  const GfxRect P = { P0.x, P0.y + CR_FOLGA * 0.5f, P0.w, 456.0f };   // a regua no meio do painel
  const float LR = P.w - 156.0f;   // 940
  static const float RAIA[2][3] = { { 120.0f, 66.0f, 174.0f }, { 268.0f, 328.0f, 388.0f } };
  float ultimo[2][3] = { { -999, -999, -999 }, { -999, -999, -999 } };
  float px[EX_NFONTES], py[EX_NFONTES];
  int i, k, lo = 100, hi = 0, passo, v, ordem = 0;
  const float EIXO = 196.0f;
  gfx_cor(P0, 24.0f / P0.h, 1, 1, 1, 0.08f * a);
  for (i = 0; i < o->n; i++) { if (o->v[i].n100 < lo) lo = o->v[i].n100; if (o->v[i].n100 > hi) hi = o->v[i].n100; }
  lo = ((lo - 2) / 5) * 5;
  if (lo < 0) lo = 0;
  hi += 2;
  if (hi < lo + 20) hi = lo + 20;
  passo = hi - lo > 40 ? 10 : 5;
#define CR_AV_X(n) (P.x + 84.0f + (float)((n) - lo) / (float)(hi - lo) * LR)
  { GfxRect eixo = { CR_AV_X(lo), P.y + EIXO - 2.0f, LR * cbCorAvS(0.2f, 1.0f), 4.0f };
    gfx_cor(eixo, 0.5f, 1, 1, 1, 0.16f * a); }
  for (v = lo - lo % passo; v <= hi; v += passo) {
    char t[8];
    if (v < lo) continue;
    gfx_cor((GfxRect){ CR_AV_X(v), P.y + EIXO - 10.0f, 2.0f, 20.0f }, 0, 1, 1, 1, 0.25f * a);
    snprintf(t, sizeof t, "%d", v);
    cbTexto(TXT_CB_18S, t, NV_C_GLASS_FG_62, CR_AV_X(v) - cbTextoLarg(TXT_CB_18S, t) * 0.5f, P.y + EIXO + 16.0f, a);
  }
  // As posicoes, da menor para a maior: a primeira raia com vaga.
  for (i = o->n - 1; i >= 0; i--) {
    int lado = nf_grupo(o->v[i].f) == NF_CRITICA ? 0 : 1, melhor = 0;
    float x = CR_AV_X(o->v[i].n100);
    for (k = 0; k < 3; k++) {
      if (x - ultimo[lado][k] >= 104.0f) { melhor = k; break; }
      if (ultimo[lado][k] < ultimo[lado][melhor]) melhor = k;
    }
    ultimo[lado][melhor] = x;
    px[i] = x; py[i] = P.y + RAIA[lado][melhor];
  }
  // A linha da media desce e a legenda surge depois.
  { float x = CR_AV_X(o->media), h = 374.0f * cbCorAvS(1.8f, 1.0f);
    char m[32];
    gfx_cor((GfxRect){ x - 1.0f, P.y + 44.0f, 3.0f, h }, 0, 1, 1, 1, 0.30f * a);
    snprintf(m, sizeof m, i18n("média %d"), o->media);
    cbCorAvTexto(TXT_CB_20B, m, NV_C_GLASS_FG, x + 14.0f, P.y + 20.0f, 2.6f, a); }
  for (i = 0; i < o->n; i++) {
    float ey = P.y + EIXO;
    gfx_cor((GfxRect){ px[i] - 1.0f, fminf(py[i], ey), 2.0f, fabsf(ey - py[i]) }, 0, 1, 1, 1, 0.16f * a * cbCorAvQ(0.3f + 0.08f * i, 0.7f));
  }
  for (i = 0; i < o->n; i++, ordem++) {
    float d = 0.10f * (float)ordem, cor[3], q;
    GfxTransforma ant;
    char num[8];
    GfxRect c = { px[i] - 28.0f, py[i] - 28.0f, 56.0f, 56.0f };
    cbCorTom(cbCorNivel(o->v[i].n100), &cor[0], &cor[1], &cor[2]);
    q = cbCorAvSurge(px[i], py[i] + 28.0f, 0.30f + d, 0.30f, &ant);
    gfx_cor(c, 0.5f, GFX_TOK_RGB(NV_C_CORRIDA_C_161414), q * a);
    gfx_anel(c, 0.5f, 3.0f, cor[0], cor[1], cor[2], q * a);
    cbCorAvMarca(o->v[i].f, o->v[i].n100, px[i], py[i], 32.0f, q * a);
    cbCorAvVolta(ant);
    snprintf(num, sizeof num, "%d", o->v[i].n100);
    cbCorAvRola(TXT_CB_24B, num, cor, px[i] + 36.0f, py[i] - 15.0f, 0.50f + d, a);
  }
#undef CR_AV_X
  for (i = 0; i < 2; i++) {
    float y = P.y + (i ? 410.0f : 22.0f), x = P.x + 32.0f, cor[3];
    int media = i ? o->publico : o->critica;
    const char *t = i18n(i ? "Público" : "Crítica");
    gfx_icone((GfxRect){ x, y + 1.0f, 26.0f, 26.0f }, i ? "aj_popcorn" : "aj_feather", GFX_TOK_RGB(NV_C_GLASS_FG), a);
    x += 36.0f;
    cbTexto(TXT_CB_24B, t, NV_C_GLASS_FG, x, y, a);
    if (media > 0) {
      char s[8];
      cbCorTom(cbCorNivel(media), &cor[0], &cor[1], &cor[2]);
      snprintf(s, sizeof s, "%d", media);
      cbCorAvRola(TXT_CB_24B, s, cor, x + cbTextoLarg(TXT_CB_24B, t) + 18.0f, y, 0.50f, a);
    }
  }
  if (o->mdb > 0) {
    char t[64];
    snprintf(t, sizeof t, "MDBList %d \xc2\xb7 %s", o->mdb, i18n("Fora da média"));
    cbCorDir(TXT_CB_18S, t, NV_C_GLASS_FG_62, P.x + P.w - 80.0f, P.y + 416.0f, a);
  }
}

// ---- o botao Lista | Regua --------------------------------------------------------
static void cbCorAvBotao(float a) {
  static char dono;
  // Com rotulos longos (outros idiomas) as reacoes avancam: o botao cede.
  GfxRect r = { fminf(CR_AV_PX, cbCorReaX - 260.0f), CR_TP(126.0f), 248.0f, 48.0f };
  float f = foco_vivo(&dono, 0, cbZona == CR_VISAO);
  int i, sel = cbCorAvVisaoLer();
  BtAntes fundo = bt_fundo(r, 24.0f, 0, 0.0f, BT_PAGINA, a);
  bt_fim(fundo);
  for (i = 0; i < 2; i++) {
    GfxRect s = { r.x + 4.0f + (float)i * 120.0f, r.y + 4.0f, 120.0f, 40.0f };
    const char *t = i18n(i ? "Régua" : "Lista");
    unsigned cor = i == sel ? NV_C_GLASS_FG : NV_C_GLASS_FG_62;
    if (i == sel) {
      BtAntes ant = bt_fundo(s, 20.0f, 1.0f, f, BT_PAGINA, a);
      if (f > 0.5f) cor = cbRgb(cbAcet()->tinta, 1.0f);
      cbTexto(TXT_CB_22B, t, cor, s.x + (s.w - cbTextoLarg(TXT_CB_22B, t)) * 0.5f, s.y + 6.5f, a);
      bt_fim(ant);
    } else cbTexto(TXT_CB_22B, t, cor, s.x + (s.w - cbTextoLarg(TXT_CB_22B, t)) * 0.5f, s.y + 6.5f, a);
  }
}

// ---- a tela ------------------------------------------------------------------------
static void cbCorAval(float a, float t) {
  static char dono;
  CrNotas o;
  int i, nre = cbCorNRe();
  if (!cbSaindoConteudo) {
    if (t < cbCorAvUlt - 0.05f) cbCorAvPulou = 0;   // chegou de novo na tela
    cbCorAvUlt = t;
  }
  cbCorAvT = cbCorAvPulou || anim_politica_reduzida || cbSaindoConteudo ? CR_AV_FIM : t;
  cbCorAvNotas(&o);
  cbCorTitulo(i18n("Avaliações"), CR_TP(124.0f), a);
  cbCorReacoes(a);
  if (o.n > 0) {
    cbCorAvBotao(a);
    cbCorAvCartao(&o, a);
    if (cbCorAvVisaoLer()) cbCorAvRegua(&o, a); else cbCorAvLista(&o, a);
  } else cbTexto(TXT_CB_24M, i18n("Ainda não há notas para este título"), NV_C_GLASS_FG_66, CR_X, CR_TP(232.0f), a);
  if (cbCorReFoco >= nre) cbCorReFoco = nre > 0 ? nre - 1 : 0;
  const float sobra = (CR_DIR - CR_AV_PX - 1096.0f) / 3.0f;   // os tres cartoes dividem a largura
  for (i = 0; i < 3 && i < nre; i++) {
    // Os tres cartoes andam junto quando o foco passa do terceiro.
    int k = cbCorReFoco > 2 ? cbCorReFoco - 2 + i : i, nota = extras_comentario_nota(k);
    GfxRect r = { CR_AV_PX + (float)i * (370.67f + sobra), CB_Y(696.0f), 354.67f + sobra, 288.0f };
    float f = foco_vivo(&dono, k, cbZona == CR_CARDS && k == cbCorReFoco), q;
    const char *quem = extras_comentario_usuario(k);
    char s[160];
    GfxTransforma ant;
    q = cbCorAvSurge(r.x + r.w * 0.5f, r.y + r.h, 1.10f + 0.15f * (float)i, 0.07f, &ant);
    if (q > 0.002f) {
      BtAntes erg = bt_ergue(r, 24.0f, f, MOVF_BOTAO, a * q);
      gfx_cor(r, 24.0f / r.h, 1, 1, 1, anim_mistura(0.08f, 0.18f, f) * a * q);
      if (nota > 0) { snprintf(s, sizeof s, "%d/10", nota); cbTexto(TXT_CB_40B, s, cbCorTomCor(cbCorNivel(nota * 10)), r.x + 32.0f, r.y + 28.0f, a * q); }
      cbReTrecho(k, r.x + 32.0f, r.y + 96.0f, TXT_CB_22B, 292.0f + sobra, 32.0f, 0.0f, 4, a * q);
      snprintf(s, sizeof s, "%s", quem && quem[0] ? quem : "Trakt");
      cbCorCorta(TXT_CB_19M, s, NV_C_GLASS_FG_62, r.x + 32.0f, r.y + 240.0f, 292.0f + sobra, a * q);
      movfoco_fio_imagem(r, 24.0f, 9.0f, f * a * q);   // cartao de texto: so o fio
      bt_fim(erg);
    }
    cbCorAvVolta(ant);
  }
}

static int cbCorAvalTecla(SDL_Keycode k, int ok) {
  int n = cbCorNRe();
  cbCorAvPulou = 1;   // qualquer tecla leva ao estado final, e ainda vale
  if (cbZona == CR_VISAO) {
    if (k == SDLK_RIGHT) { cbZona = CR_REACOES; cbReaFoco = 0; return 1; }
    if (k == SDLK_LEFT) return 0;
    if (ok == 2) cbCorAvVisaoAlternar();
    return ok ? 1 : 0;
  }
  if (cbZona == CR_REACOES) {
    CrNotas o;
    cbCorAvNotas(&o);
    if (k == SDLK_LEFT && cbReaFoco == 0 && o.n > 0) { cbZona = CR_VISAO; return 1; }
    return cbReaTecla(k, ok);
  }
  if (k == SDLK_LEFT || k == SDLK_RIGHT) {
    int d = k == SDLK_RIGHT ? 1 : -1;
    if (cbCorReFoco + d < 0 || cbCorReFoco + d >= n) return 0;
    cbCorReFoco += d; return 1;
  }
  if (ok == 2 && n > 0) { cbReFoco = cbCorReFoco; cbRwAbrir(CB_RW_LER); }
  return ok ? 1 : 0;
}
