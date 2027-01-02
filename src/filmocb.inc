// CINEMA B · FICHA DA PESSOA (Fluxo 02, revisao de 26/12/2026: CS-01 a CS-06, CS-11,
// CS-12 e CF-06 a CF-11, CF-29, CF-30).
//
// Com o estilo Vitrine (detail_cinema_b), a ficha da pessoa e uma pagina de cinema:
// o retrato e o nome a esquerda, quatro abas no meio, Seguir e Cacar antes da Ilha.
// Os dados sao os da ficha 2.1 (fd_ficha, fm_*); a folha de opcoes do titulo, o quiz e
// a biografia paginada continuam na Ilha.
//
//   Historia     um papel por vez, com o nome do personagem grande sobre a cena; os
//                outros numa fila que corre por baixo dele, e a regua da carreira.
//                Abre em Destaques; os filtros trocam a fila e a regua.
//   Filmografia  a grade de sete colunas, papeis como filtro na linha de cima e o
//                resto dos filtros na folha da Ilha.
//   Sobre        retrato em tela cheia, biografia e dados; ↓ abre as parcerias.
//   Conquistas   a fila do que ja foi visto ate o proximo, o cristal do nivel e, no
//                pe, as outras conquistas com a pessoa.
//
// FOCO: o cartao grande e o dono da acao principal (o botao aceso); a segunda acao fica
// a um toque. Historia: ↑ dela, "Ver título", filtros, abas. Conquistas: ↓ da fila, "Já
// vi", as conquistas.
//
// Incluido por filmo.c (le os estaticos da ficha): nada aqui e publico.

#include "detail_troca.inc"
#include "cristalp.h"
#include "parceria.h"

// A 90% a tela virtual e 2133x1200 (escala.h). Margens e topo ficam no mesmo pixel;
// o que encosta embaixo desce junto. A 100% tudo abaixo vale o de sempre.
#define FC_M      ANC(120.0f)                   // margem esquerda
#define FC_FIM    (NV_TELA_W - ANC(120.0f))     // margem direita (120 da borda)
#define FC_X      (FC_M - 120.0f)               // quanto anda o que se mede da margem esquerda
#define FC_DIR_X  (FC_FIM - 1800.0f)            // idem, da direita
#define FC_TY     (ANC(41.0f) - 41.0f)          // idem, do topo
#define FC_BY     (NV_TELA_H - 1080.0f)         // idem, do pe
// A grade ganha uma coluna quando cabe; as colunas fecham de margem a margem.
#define FC_GR_COLS ((int)((FC_FIM - FC_M + 15.0f) / 235.0f))
#define FC_GR_PASSO_X ((FC_FIM - FC_M - FC_GR_W) / (float)(FC_GR_COLS - 1))
#define FC_GR_W 220.0f
#define FC_GR_H 330.0f
#define FC_GR_Y (198.0f + FC_TY)
#define FC_GR_PASSO_Y 438.0f
#define FC_CHAO NV_C_BG_NEUTRAL
// As tintas da ficha que nao sao da interface: o cartao sem arte e as pecas das conquistas.
static const float FC_SEM_ARTE[3] = { 0.106f, 0.110f, 0.125f }, FC_PONTO[3] = { 0.227f, 0.216f, 0.259f };
static const float FC_COBRE[3] = { 0.941f, 0.627f, 0.353f }, FC_OURO[3] = { 0.961f, 0.753f, 0.290f };
#define FC_APOIO ((NV_C_GLASS_FG & 0xFFFFFF00u) | 184u)

// Zonas do foco. Valem em todas as abas: 0 abas, 4 cabecalho; as outras sao da aba.
enum { FZ_ABAS = 0, FZ_FILA = 1, FZ_FILTRO = 2, FZ_SEGUNDA = 3, FZ_CAB = 4, FZ_REGUA = 5, FZ_PE = 6 };
static int   fcZona = FZ_FILA, fcCol, fcAtual = -1, fcAnt = -1;
static int   fcOrd[FM_MAX], fcNo;           // a fila da Historia, por data
static long  fcPessoa = -1;
static CbTroca fcTxt = CB_TROCA_PRONTA;     // o texto do titulo: fcAnt sai, fcAtual entra
static float fcAbaT = 10.0f, fcAbaDe = 1.0f;   // segundos desde a troca de aba; quanto a que sai aparecia
static int   fcAbaAnt = -1, fcSaindo;
static float fcBotX, fcBotV; static int fcBotPronto;     // bolinha da regua
static float fcPos, fcPosV;                 // o foco da fila da Historia corre por mola
static float fcFilaT = 10.0f;               // segundos desde a troca de filtro: a fila nova acende
static int   fcFu = -1, fcFuAnt = -1, fcFuPronto = 1, fcSegura;
static float fcFundoK = 1.0f, fcPasso = 10.0f;
static float fcRolar, fcRolarV;   // grade
static float fcFocoGr[FM_MAX];
static float fcGrT = 10.0f;                 // segundos desde a troca de filtro da grade
static float fcCacK, fcCacV;                // Cacar abre o rotulo com o foco
static AnimBorda fcBorda;
static float fcDt;
static int   fcHdr;                         // 0 Seguir, 1 Cacar
static int   fcNatural = -1;                // o proximo a ver: a Historia abre nele
static float fcParK, fcParKV, fcParPos, fcParPosV;   // Sobre: 0 biografia, 1 parcerias
static int   fcParFoco;
static Parceiro fcParF; static int fcParOn;   // Filmografia so com os titulos em comum
static int   fcCqSel, fcCqCol = -1;         // Conquistas: qual, e o cartaz em foco
static float fcCqPos, fcCqPosV, fcCqT = 10.0f;
static int   fcPa, fcPaUlt, fcPaL, fcPaC;   // folha da Ilha: 1 Filtrar, 2 Como conta
static float fcPaE, fcPaEV, fcPaA, fcPaAV;
static FmFiltro fcPaF; static int fcPaR;    // o filtro em rascunho; so vale em "Ver N títulos"

// ---- pecas ------------------------------------------------------------------
// ---- pecas ------------------------------------------------------------------
static float fcTexto(TxtEstilo est, const char *s, unsigned cor, float x, float y, float a) {
  TxtLinha l;
  if (!s || !s[0]) return 0.0f;
  l = linhaTinta(est, s, cor, 0.0f);
  if (a > 0.002f) linhaPintar(l, cor, x, y - txt_degrau_sobe(est), a);
  return (float)l.w;
}
static float fcTextoCorta(TxtEstilo est, const char *s, unsigned cor, float x, float y, float w, float a) {
  TxtLinha l;
  if (!s || !s[0]) return 0.0f;
  l = txt_linha_corta_bruta(est, s, GFX_TOK_BYTES(cor), 255, w);
  if (a > 0.002f) txt_desenhar_alpha(l, x, y - txt_degrau_sobe(est), a * GFX_TOK_A(cor));
  return (float)l.w;
}
static float fcLarg(TxtEstilo est, const char *s) { return s && s[0] ? (float)txt_largura(est, s) : 0.0f; }
static void fcIcone(const char *nome, float x, float y, float t, unsigned cor, float a) {
  if (a > 0.002f) gfx_icone((GfxRect){ x, y, t, t }, nome, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
}
// Foco da ficha: cada peca acende e apaga no lugar, e tudo nela sai do mesmo f.
static const char fcFocoDono;
static float fcFoco(int chave, int foco) { return foco_vivo(&fcFocoDono, chave, foco && !camada && !fcPa); }
// As tintas da ficha sao a mesma cor com outra opacidade: a mistura nao cria texto novo.
static unsigned fcTinta(unsigned a, unsigned b, float f) {
  return (a & 0xFFFFFF00u) | (unsigned)(anim_mistura((float)(a & 255u), (float)(b & 255u), f) + 0.5f);
}
// Largura que acompanha o rotulo novo sem saltar.
typedef struct { float w, v; unsigned q; } FcLarg;
static float fcLargViva(FcLarg *l, float alvo) {
  if (anim_dt_quadro <= 0.0f || anim_quadro_id - l->q > FOCO_VIVO_VAO) { l->w = alvo; l->v = 0.0f; }
  else if (l->q != anim_quadro_id) l->w = anim_mola2(&l->v, l->w, alvo, anim_dt_quadro, 20.0f);
  l->q = anim_quadro_id;
  return l->w;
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
// Os botoes e as pilulas sao os de sempre (bt, detail_troca.inc): 56 para acao, 44 para
// abas, filtros, Seguir e Cacar. Numa linha, uma altura so.
static float fcBotW(const char *rot) { return bt_larg("aj_x", rot, NULL, BT_ACAO); }
static float fcBot(float x, float y, const char *ico, const char *rot, float f, float a) { return bt(x, y, BT_ACAO, ico, rot, NULL, 0, NULL, f, BT_PAGINA, a); }
static float fcFino(float x, float y, const char *ico, const char *rot, float f, float a) { return bt(x, y, BT_FINO, ico, rot, NULL, 0, NULL, f, BT_PAGINA, a); }
static float fcFinoW(const char *rot) { return bt_larg("aj_x", rot, NULL, BT_FINO); }
// Pilula de escolha: a escolhida em cinza; com o foco na linha, na cor de destaque.
static float fcPilW(const char *rot, const char *cont) { return bt_larg(NULL, rot, cont, BT_FINO); }
static float fcPil(float x, float y, const char *rot, const char *cont, const void *dono, int item, int at, int foco, float a) {
  float sel = foco_vivo(dono, item, at), f = foco_vivo(dono, item + 1000, at && foco && !camada && !fcPa);
  return bt(x, y, BT_FINO, NULL, rot, cont, sel, NULL, f, BT_PAGINA | BT_ABA, a);
}
// Cartaz com a arte do TMDB; sem arte, o nome no lugar. A placa cobre ate a arte acender.
static void fcCartaz(const FmCredito *c, GfxRect r, float raio, float a) {
  const char *u = c->poster[0] ? fcUrlTam(c->poster, r.w > 240.0f ? "w500" : "w342") : "";
  GLuint t = u[0] ? tex_obter_larg(u, r.w > 240.0f ? 340 : 240) : 0;
  float f;
  if (a <= 0.002f) return;
  if (!t && u[0] && r.w > 240.0f) { u = fcUrlTam(c->poster, "w342"); t = tex_obter_larg(u, 240); }
  f = c->poster[0] ? arteChega(c->poster, t != 0) : 0.0f;
  if (!t || f < 0.998f) {
    TxtEstilo est = r.w < 180.0f ? TXT_CB_20B : TXT_CB_22B;
    float w = r.w - 24.0f, lh = r.w < 180.0f ? 25.0f : 28.0f, h;
    gfx_cor(r, raio / r.h, FC_SEM_ARTE[0], FC_SEM_ARTE[1], FC_SEM_ARTE[2], a);
    if (r.w >= 110.0f && f < 0.4f) {
      h = txt_bloco_corta_bruto(est, c->titulo, 255, 255, 255, 0, 0, w, lh, 0.0f, 3);
      txt_bloco_centro_bruto(est, c->titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), r.x + 12.0f, r.y + (r.h - h) * 0.5f, w, lh, 0.85f * a * (1.0f - 2.5f * f), 3);
    }
  }
  if (t) gfx_arte_cover(r, t, tex_aspecto(u), raio, 0, a * f);
}
static float fcAvanco(const FmCredito *c, const FmEstado *s) {
  return anim_clamp(s->estado == FM_VISTO ? 1.0f : c->tv && c->eps > 0 && s->epsVistos >= 0 ? (float)s->epsVistos / (float)c->eps : (float)s->pct / 100.0f, 0.0f, 1.0f);
}
// Visto: um check pequeno no canto. Em andamento: a barra no pe do cartaz.
static void fcEstadoCartaz(const FmCredito *c, const FmEstado *s, GfxRect r, float a) {
  float d = r.w >= 200.0f ? 30.0f : 26.0f, m = r.w >= 200.0f ? 12.0f : 8.0f;
  if (a <= 0.002f) return;
  if (s->estado == FM_VISTO) {
    GfxRect p = { r.x + r.w - d - m, r.y + m, d, d };
    gfx_cor(p, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), a);
    gfx_icone((GfxRect){ p.x + d * 0.2f, p.y + d * 0.2f, d * 0.6f, d * 0.6f }, "aj_check", 0.07f, 0.075f, 0.086f, a);
  } else if (s->estado == FM_ANDA) {
    GfxRect t = { r.x + 16.0f, r.y + r.h - 20.0f, r.w - 32.0f, 5.0f };
    if (r.w < 180.0f) { t.x = r.x + 10.0f; t.w = r.w - 20.0f; t.y = r.y + r.h - 14.0f; t.h = 4.0f; }
    gfx_cor(t, 0.5f, 1, 1, 1, 0.35f * a);
    t.w = fmaxf(t.h, t.w * fcAvanco(c, s));
    gfx_cor(t, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), a);
  }
}
static void fcSombra(GfxRect r, float raio, float a) {
  if (a > 0.02f) gfx_sombra_caixa(r, raio, 0.0f, 18.0f, 44.0f, cbAlfa(NV_C_FLOW00_SHADOW, a));
}
static void fcFoto(const char *u, GfxRect r, float raio, float a) {
  GLuint t = u && u[0] && !tex_falhou(u) ? tex_obter_larg(u, (int)r.w) : 0;
  float f = u && u[0] ? arteChega(u, t != 0) : 0.0f;
  if (a <= 0.002f) return;
  if (f < 0.998f) {
    gfx_cor(r, raio / r.h, FC_SEM_ARTE[0], FC_SEM_ARTE[1], FC_SEM_ARTE[2], a);
    if (!t) { float d = r.w * 0.32f; fcIcone("aj_user", r.x + (r.w - d) * 0.5f, r.y + (r.h - d) * 0.5f, d, NV_C_GLASS_FG_32, a); }
  }
  if (t) gfx_arte_cover(r, t, tex_aspecto(u), raio, 0, a * f);
}
// Junta pedacos com o respiro das pranchas.
static void fcJunta(char *b, size_t n, const char *s) {
  size_t o = strlen(b);
  if (s && s[0] && o < n) snprintf(b + o, n - o, "%s%s", o ? "  \xc2\xb7  " : "", s);
}
static void fcCentro(TxtEstilo est, const char *s, unsigned cor, float cx, float y, float w, float a) {
  TxtLinha l;
  if (!s || !s[0] || a <= 0.002f) return;
  l = txt_linha_corta_bruta(est, s, GFX_TOK_BYTES(cor), 255, w);
  txt_desenhar_alpha(l, cx - (float)l.w * 0.5f, y - txt_degrau_sobe(est), a * GFX_TOK_A(cor));
}
static void fcVeu(GfxRect r, int horiz, int n, const float *p, const unsigned *c, float a) {
  unsigned q[4];
  for (int i = 0; i < n; i++) q[i] = (FC_CHAO & 0xFFFFFF00u) | (unsigned)((float)c[i] * a + 0.5f);
  if (a > 0.002f) gfx_degrade(r, 0.0f, horiz, n, p, q);
}

// ---- dados --------------------------------------------------------------------
// ---- dados --------------------------------------------------------------------
static float fcDataNum(const FmCredito *c) {
  int y = 0, m = 1, d = 1;
  if (c->lancamento[0] && sscanf(c->lancamento, "%d-%d-%d", &y, &m, &d) >= 1 && y > 0)
    return (float)y + (float)(m - 1) / 12.0f + (float)(d - 1) / 365.0f;
  return c->ano > 0 ? (float)c->ano + 0.5f : 0.0f;
}
// Filtros da Historia, na ordem da prancha.
enum { FH_DEST, FH_TODOS, FH_ATUA, FH_VOZ, FH_DIR, FH_ROT, FH_VI, FH_N };
static const char *const FH_NOME[FH_N] = { "Destaques", "Todos", "Atuação", "Voz", "Direção", "Roteiro", "Já vi" };
static int fcFil;
static int fcPassa(const FmCredito *c, const FmEstado *s, int fil) {
  switch (fil) {
    case FH_ATUA: return (c->papeis & FM_ATUA) != 0;
    case FH_VOZ:  return (c->papeis & FM_ATUA) && c->voz;
    case FH_DIR:  return (c->papeis & FM_DIR) != 0;
    case FH_ROT:  return (c->papeis & FM_ROT) != 0;
    case FH_VI:   return s->estado == FM_VISTO;
    default:      return 1;
  }
}
static int fcQuantos(const FdFicha *d, int fil) {
  int n = 0;
  for (int i = 0; i < d->n; i++) n += !d->c[i].ruido && fcPassa(&d->c[i], &d->st[i], fil);
  return n;
}
static void fcPorData(const FdFicha *d, int *v, int n) {   // sem data, no fim
  for (int i = 1; i < n; i++) {
    int q = v[i], j = i;
    float dv = fcDataNum(&d->c[q]);
    if (dv <= 0) dv = 99999.0f;
    while (j > 0) {
      float du = fcDataNum(&d->c[v[j - 1]]);
      if (du <= 0) du = 99999.0f;
      if (du <= dv) break;
      v[j] = v[j - 1]; j--;
    }
    v[j] = q;
  }
}
static void fcPoe(int i, int max) {
  for (int k = 0; k < fcNo; k++) if (fcOrd[k] == i) return;
  if (i >= 0 && fcNo < max) fcOrd[fcNo++] = i;
}
// DESTAQUES: o proximo a ver, os mais votados (com cartaz primeiro), os dois ultimos lancados e o que vem ai.
// Dez no total, que e o que a fila mostra de uma vez.
static void fcMontar(const FdFicha *d) {
  fcNo = 0;
  if (fcFil == FH_DEST) {
    int lib[FM_MAX], n = 0, breve = -1;
    for (int i = 0; i < d->n; i++) {
      if (d->c[i].ruido || fcDataNum(&d->c[i]) <= 0) continue;
      if (d->c[i].proximo) { if (breve < 0 || (d->c[i].poster[0] && !d->c[breve].poster[0])) breve = i; }
      else lib[n++] = i;
    }
    fcPorData(d, lib, n);
    fcPoe(fcNatural, 10); fcPoe(breve, 10);
    for (int k = 1; k <= 2 && k <= n; k++) fcPoe(lib[n - k], 10);
    while (fcNo < 10) {
      int m = -1, ja;
      for (int i = 0; i < n; i++) {
        ja = 0; for (int k = 0; k < fcNo; k++) ja |= fcOrd[k] == lib[i];
        if (ja) continue;
        if (m < 0 || (d->c[lib[i]].poster[0] != 0) > (d->c[m].poster[0] != 0) || (!d->c[lib[i]].poster[0] == !d->c[m].poster[0] && d->c[lib[i]].votos > d->c[m].votos)) m = lib[i];
      }
      if (m < 0) break;
      fcPoe(m, 10);
    }
  } else for (int i = 0; i < d->n; i++) if (!d->c[i].ruido && fcPassa(&d->c[i], &d->st[i], fcFil)) fcOrd[fcNo++] = i;
  fcPorData(d, fcOrd, fcNo);
}
static int fcPosDe(int idx) { for (int i = 0; i < fcNo; i++) if (fcOrd[i] == idx) return i; return -1; }
// O personagem, so o primeiro quando ha varios ("Ken / Narrador"). Vazio = nao ha.
static void fcPersonagem(const FmCredito *c, char *dst, size_t n) {
  char *p;
  dst[0] = 0;
  if (!(c->papeis & FM_ATUA)) return;
  fm_personagem(c, dst, n);
  if ((p = strstr(dst, " / ")) != NULL) *p = 0;
  dst[0] = (char)toupper((unsigned char)dst[0]);   // "narração"
}
static void fcMinCurto(int min, char *dst, size_t n) {
  if (min >= 60) snprintf(dst, n, min % 60 ? "%dh%02d" : "%dh", min / 60, min % 60); else snprintf(dst, n, "%d min", min);
}
static const CatItem *fcCat(const FmCredito *c) { int i = c->imdb[0] ? cat_indice_por_imdb(c->imdb) : -1; return i >= 0 ? cat_item(i) : NULL; }
// A acao principal do titulo. Em andamento toca de onde parou; visto, revê; o resto abre a pagina.
static const char *fcAcao1(const FmCredito *c, const FmEstado *s, char *b, size_t n, const char **ico) {
  const CatItem *it = fcCat(c);
  *ico = "aj_play";
  if (s->estado == FM_ANDA) {
    if (c->tv && it && it->temporada > 0 && it->episodio > 0) snprintf(b, n, "%s T%d E%d", i18n("Continuar"), it->temporada, it->episodio);
    else snprintf(b, n, "%s", i18n("Continuar"));
    return b;
  }
  if (s->estado == FM_VISTO) return i18n("Rever");
  *ico = "aj_info";
  return i18n("Ver título");
}
static int fcToca(int idx) { int e = idx >= 0 ? fd_ficha()->st[idx].estado : 0; return e == FM_ANDA || e == FM_VISTO; }
static void fcAbrir(int idx, int tocando) { pedido = idx; tocar = tocando; }
static int fcNaLista(const FmCredito *c) { const CatItem *it = fcCat(c); return it && it->naLista; }
// Filmografia "com Amy Poehler": so os titulos em comum (preparar() chama).
static int fcParPassa(const FmCredito *c) {
  if (!fcParOn || aba != 1 || !detail_cinema_b()) return 1;
  for (int i = 0; i < fcParF.n; i++) if (fcParF.tmdb[i] == c->tmdb && fcParF.tv[i] == (c->tv != 0)) return 1;
  return 0;
}

// ---- estado ------------------------------------------------------------------
static void fcEntrar(const FdFicha *d) {
  FmConquista cq[FM_CQ_MAX];
  int motivo, nivel, nc = fm_conquistas(d->pessoa, pessoa_nome(), d->c, d->st, d->n, cq);
  fcNatural = fm_proximo(d->c, d->st, d->n, FM_ATUA, cq, nc, &motivo, &nivel);
  fcMontar(d);
  fcAtual = fcPosDe(fcNatural) >= 0 ? fcNatural : fcNo ? fcOrd[fcNo - 1] : -1;
  fcAnt = fcFuAnt = -1; fcFu = fcAtual; fcTxt = (CbTroca)CB_TROCA_PRONTA; fcPasso = 10.0f; fcSegura = 0;
  fcBotPronto = 0; fcFundoK = 1.0f;
  fcPos = (float)(fcPosDe(fcAtual) < 0 ? 0 : fcPosDe(fcAtual)); fcPosV = 0.0f;
}
static void fcAbrirFicha(void) {
  if (fcPessoa != pessoa_id()) {
    fcPessoa = pessoa_id();
    fcFil = FH_DEST; fcAtual = fcNatural = -1; fcCol = 0; fcParOn = 0; fcParFoco = 0; fcCqSel = 0; fcCqCol = -1;
  }
  fcZona = FZ_FILA; fcAbaT = fcGrT = 0.0f; fcAbaAnt = -1; fcBotPronto = 0; fcPa = 0; fcPaE = fcPaEV = fcPaA = fcPaAV = 0.0f; tocar = 0;
  fcParK = fcParKV = 0.0f;
  fcRolar = fcRolarV = 0; memset(fcFocoGr, 0, sizeof fcFocoGr);
  memset(&fcBorda, 0, sizeof fcBorda);
}
static void fcTrocarTitulo(int novo, int dir) {
  (void)dir;
  if (novo == fcAtual) return;
  if (cbTrocaVai(&fcTxt)) fcAnt = fcAtual;
  fcSegura = fcPasso < 0.2f;
  fcAtual = novo; fcPasso = 0.0f;
}
static void fcFiltrarHistoria(const FdFicha *d, int fil) {
  int achou = -1;
  fcFil = fil; fcMontar(d); fcFilaT = 0.0f;
  // O titulo em foco fica se passa no filtro; senao, o mais perto na data.
  if (fcPosDe(fcAtual) >= 0) achou = fcAtual;
  else {
    float v = fcAtual >= 0 ? fcDataNum(&d->c[fcAtual]) : 0.0f, melhor = 1e9f;
    for (int i = 0; i < fcNo; i++) { float q = fabsf(fcDataNum(&d->c[fcOrd[i]]) - v); if (q < melhor) { melhor = q; achou = fcOrd[i]; } }
  }
  if (achou >= 0) { fcTrocarTitulo(achou, 0); fcPos = (float)fcPosDe(achou); fcPosV = 0.0f; }
}
static void fcBater(int dir) { anim_borda_bater(&fcBorda, (float)(dir * NV_MOTION_SHAKE_PX)); }
static float fcCascata(int k);
static void fcTrocarAba(int nova) {
  if (nova == aba) return;
  fcAbaDe = fcCascata(0); fcAbaAnt = aba;
  if (nova == 1) { fcRolar = fcRolarV = 0; fcGrT = 10.0f; }
  aba = nova; fcAbaT = 0.0f; topo = 0; filtro.ano = 0; fcCqCol = -1; fcCqT = 10.0f;
  if (aba == 2) { const FdFicha *d = fd_ficha(); fd_sobre(); if (d->pronto) parceria_pedir(d->pessoa, d->c, d->n); }
}
static void fcAtualizar(float dt) {
  const FdFicha *d = fd_ficha();
  int p;
  fcDt = dt; fcPasso += dt; fcAbaT += dt; fcFilaT += dt; fcGrT += dt; fcCqT += dt;
  cbTrocaPasso(&fcTxt, dt);
  if (d->pronto && (fcAtual < 0 || fcAtual >= d->n)) fcEntrar(d);
  if (d->pronto && aba == 2) parceria_pedir(d->pessoa, d->c, d->n);   // de graca; so vai a rede se o pedido ficou sem resposta
  p = fcPosDe(fcAtual);
  if (anim_politica_reduzida) { fcPos = (float)(p < 0 ? 0 : p); fcPosV = 0.0f; }
  else if (p >= 0) fcPos = anim_mola2(&fcPosV, fcPos, (float)p, dt, NV_MOTION_GLIDE_W);
  // A cena so troca quando o foco para e a foto nova chegou.
  if (fcFu != fcAtual) {
    if (fcFu < 0) { fcFu = fcAtual; fcFuAnt = -1; fcFundoK = 1.0f; }
    else if (fcFundoK >= 0.9f && !(fcSegura && fcPasso < CB_TROCA_CORRE_S)) { fcFuAnt = fcFu; fcFu = fcAtual; fcFundoK = 0.0f; }
  }
  if (fcFundoK > 0.0f || (fcPasso >= 0.12f && fcFuPronto)) fcFundoK = cbRampa(fcFundoK, 1.0f, dt, 420.0f);
  anim_borda_passo(&fcBorda, dt, anim_politica_reduzida);
  { float alvo = fcZona == FZ_CAB && fcHdr == 1 && !camada ? 1.0f : 0.0f;
    fcCacK = anim_politica_reduzida ? alvo : anim_mola2(&fcCacV, fcCacK, alvo, dt, NV_MOTION_GLIDE_W); }
  if (aba == 1) fcRolar = anim_mola2_reduzida(&fcRolarV, fcRolar, fcZona == FZ_FILA ? (float)(fcCol / FC_GR_COLS) * FC_GR_PASSO_Y : 0.0f, dt, NV_MOTION_GLIDE_W, anim_politica_reduzida);
  for (int i = 0; i < FM_MAX; i++) {
    int f = aba == 1 && fcZona == FZ_FILA && !camada && i < ni && i == fcCol;
    fcFocoGr[i] = anim_politica_reduzida ? (float)f : anim_mola(fcFocoGr[i], (float)f, dt, NV_MOTION_FOCUS_K);
  }
  { float alvo = aba == 2 && fcZona == FZ_PE ? 1.0f : 0.0f;
    if (aba == 2 || fcParK > 0.0f) fcParK = anim_politica_reduzida ? cbRampa(fcParK, alvo, dt, 1.0f) : anim_mola2(&fcParKV, fcParK, alvo, dt, 14.0f);
    fcParPos = anim_politica_reduzida ? (float)fcParFoco : anim_mola2(&fcParPosV, fcParPos, (float)fcParFoco, dt, NV_MOTION_GLIDE_W); }
  if (fcCqCol >= 0) fcCqPos = anim_politica_reduzida ? (float)fcCqCol : anim_mola2(&fcCqPosV, fcCqPos, (float)fcCqCol, dt, NV_MOTION_GLIDE_W);
  if (anim_politica_reduzida) { fcPaE = cbRampa(fcPaE, fcPa ? 1.0f : 0.0f, dt, 120.0f); fcPaEV = 0.0f; }
  else {   // a mola da Ilha: largura e altura separadas
    float q = fminf(dt, 0.05f);
    fcPaE = mov_mola_assenta(&fcPaEV, fcPaE, fcPa ? 1.0f : 0.0f, q, fcPa ? 16.0f : 22.0f, fcPa ? 0.84f : 1.0f);
    fcPaA = mov_mola_assenta(&fcPaAV, fcPaA, fcPa ? 1.0f : 0.0f, q, fcPa ? 16.0f : 22.0f, fcPa ? 0.86f : 1.0f);
  }
  if (!fcPa && fcPaE < 0.003f) fcPaE = fcPaEV = fcPaA = fcPaAV = 0.0f;
}

// ---- barra de cima ----------------------------------------------------------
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
      ac.thumb = c.foto; ac.voar = c.foto[0] != 0; ac.tipo = ILHA_OK;
      static CacaFolha folha;
      if (layout_tv_ativo()) cacafolha_por(i, &c, &ac, &folha);
      ilhaacao_feita(&ac);
    }
  }
}
// Seguir e Cacar, antes da Ilha. Cacar em repouso e so o alvo num circulo; com o foco
// abre o rotulo para a esquerda, e Seguir da lugar.
static float fcCacW(const char *rot) { return BT_FINO + (fcFinoW(rot) - BT_FINO) * anim_clamp(fcCacK, 0, 1.05f); }
static void fcCacBotao(float x, const char *rot, float a) {
  float w = fcCacW(rot), k = anim_clamp(fcCacK, 0, 1), g = 21.0f - 2.0f * k, f = fcFoco(401, fcZona == FZ_CAB && fcHdr == 1);
  GfxRect r = { x, 41.0f + FC_TY, w, BT_FINO };
  unsigned tinta = bt_tinta(f, BT_PAGINA, 1.0f);
  BtAntes ant;
  if (a <= 0.002f) return;
  ant = bt_fundo(r, 22.0f, 0, f, BT_PAGINA, a);
  fcIcone("aj_target", x + 11.5f + 4.5f * k, 41.0f + FC_TY + (BT_FINO - g) * 0.5f, g, tinta, a);
  if (k > 0.45f) {   // o rotulo aparece depois de 45% da largura ("abrir o rotulo")
    GfxRecorteAnt c = gfx_recorte_dentro(x, 41.0f + FC_TY, w - 10.0f, BT_FINO);
    fcTexto(TXT_CB_20B, rot, tinta, x + 43.0f, 51.0f + FC_TY, a * (k - 0.45f) / 0.55f);
    gfx_recorte_voltar(c);
  }
  bt_fim(ant);
}
static void fcBarra(float a) {
  const FdFicha *d = fd_ficha();
  static const char dono;
  static FcLarg larSeg;
  const char *seg = i18n(d->seguindo ? "Seguindo" : "Seguir");
  const char *cac = i18n(caca_achar(fcCacaTipo(), d->pessoa, "") >= 0 ? "Na caçada" : "Caçar");
  float total = 12.0f, x, tabX, wS, wC, xS, xC, nome;
  wS = fcLargViva(&larSeg, fcFinoW(seg)); wC = fcCacW(cac);
  xC = NV_TELA_W - ANC(219.0f) - wC;
  // A Ilha cresce com a enquete ou um aviso longo: Cacar termina 16 antes do relogio.
  if (ajustes_relogio_ligado()) {
    float esq = (NV_LAYOUT_REAL_W - REL_MARGEM_D - ilha_relogio_largura()) * NV_TELA_W / NV_LAYOUT_REAL_W;
    if (esq - 16.0f < NV_TELA_W - ANC(219.0f)) xC = esq - 16.0f - wC;
  }
  xS = xC - 6.0f - wS;
  for (int i = 0; i < 4; i++) total += fcPilW(i18n(abas[i]), NULL);
  tabX = (NV_TELA_W - total) * 0.5f;
  if (tabX + total > xS - 20.0f) tabX = xS - 20.0f - total;
  // Em Sobre o nome e grande na pagina: o pequeno do alto espera.
  nome = a * (1.0f - foco_vivo(&dono, 9, aba == 2 && fcZona != FZ_PE));
  fcFoto(pessoa_foto(), (GfxRect){ FC_M, 35.0f + FC_TY, 56.0f, 56.0f }, 28.0f, nome);
  if (tabX - FC_M - 96.0f > 40.0f) fcTextoCorta(TXT_CB_24B, pessoa_nome(), NV_C_GLASS_FG, FC_M + 72.0f, 48.0f + FC_TY, tabX - FC_M - 96.0f, nome);
  x = tabX;
  for (int i = 0; i < 4; i++) x += fcPil(x, 41.0f + FC_TY, i18n(abas[i]), NULL, &dono, 20 + i, i == aba, fcZona == FZ_ABAS, a) + 4.0f;
  a *= anim_clamp(1.0f - 2.2f * fcPaE, 0, 1);   // a folha da Ilha cobre este canto
  fcFino(xS, 41.0f + FC_TY, d->seguindo ? "visto" : "mais", seg, fcFoco(400, fcZona == FZ_CAB && fcHdr == 0), a);
  fcCacBotao(xC, cac, a);
}

// ---- fundos -------------------------------------------------------------------
static void fcVeuTopo(float a) {
  static const float p[2] = { 0.0f, 0.18f }; static const unsigned c[2] = { 128, 0 };
  fcVeu((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, 2, p, c, a);
}
// A cena da Historia: a foto do titulo entra pela direita. Sem foto, o cartaz desfocado.
static int fcCena(const FmCredito *c, float a) {
  GLuint t;
  if (c->fundo[0] && (t = tex_obter_larg(c->fundo, 1280)) != 0) {
    if (a > 0.002f) gfx_arte_cover((GfxRect){ ANC(330.0f), ANC(-30.0f), ANC(1920.0f), ANC(1080.0f) }, t, tex_aspecto(c->fundo), 0.0f, 0, a * 0.72f);
    return 1;
  }
  if (!c->fundo[0] && c->poster[0]) {
    const char *u = fcUrlTam(c->poster, "w342");
    if ((t = tex_obter_larg(u, 240)) != 0) {
      GLuint b = a > 0.002f ? gfx_desfocado(t, u) : 0;
      if (b) gfx_arte_cover((GfxRect){ ANC(760.0f), ANC(-160.0f), ANC(1160.0f), ANC(1740.0f) }, b, tex_aspecto(u), 0.0f, 0, a * 0.55f);
      if (b) { static const float p[2] = { 0.0f, 0.55f }; static const unsigned v[2] = { 255, 0 }; fcVeu((GfxRect){ ANC(758.0f), 0, ANC(1162.0f), NV_TELA_H }, 1, 2, p, v, a); }
      return 1;
    }
  }
  return !c->fundo[0] && !c->poster[0];
}
static void fcFundoHistoria(const FdFicha *d, float a) {
  static const float pl[3] = { 0.17f, 0.36f, 0.66f }, pb[4] = { 0.10f, 0.34f, 0.50f, 1.0f };
  static const unsigned cl[3] = { 255, 204, 0 }, cb[4] = { 0, 184, 242, 255 };
  GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  if (a <= 0.002f || fcFu < 0 || fcFu >= d->n) return;
  fcFuPronto = fcCena(&d->c[fcFu], fcFundoK > 0.5f || fcFuAnt < 0 ? a * anim_suave(fcFuAnt < 0 ? 1.0f : 2.0f * fcFundoK - 1.0f) : 0.0f) || fcPasso > 1.5f;
  // Uma apaga, a outra acende: as duas nunca se somam.
  if (fcFuAnt >= 0 && fcFuAnt < d->n && fcFundoK < 0.5f) fcCena(&d->c[fcFuAnt], a * anim_suave(1.0f - 2.0f * fcFundoK));
  fcVeu(tela, 1, 3, pl, cl, a);
  fcVeu(tela, 0, 4, pb, cb, a);
  fcVeuTopo(a);
}
static void fcFundoSobre(float a) {
  static const float pl[2] = { 0.0f, 0.5f }, pa[4] = { 0.0f, 0.16f, 0.66f, 1.0f }, pb[4] = { 0.02f, 0.26f, 0.42f, 1.0f };
  static const unsigned cl[2] = { 255, 0 }, ca[4] = { 128, 0, 0, 217 }, cb[4] = { 0, 184, 242, 255 };
  const char *f = pessoa_foto(), *u = f[0] ? fcUrlTam(f, "original") : "";
  GLuint t = u[0] && !tex_falhou(u) && a > 0.002f ? tex_obter_larg(u, 1020) : 0;
  float k = anim_clamp(fcParK, 0, 1);
  GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  if (a <= 0.002f) return;
  if (!t && f[0]) { u = fcUrlTam(f, "h632"); t = tex_obter_larg(u, 480); }
  if (t) {
    gfx_arte_cover((GfxRect){ ANC(900.0f), ANC(-60.0f), ANC(1020.0f), ANC(1532.0f) }, t, tex_aspecto(u), 0.0f, 0, a * (1.0f - 0.58f * k) * arteChega(f, 1));
    fcVeu((GfxRect){ ANC(899.0f), 0, ANC(1022.0f), NV_TELA_H }, 1, 2, pl, cl, a);
  }
  fcVeu(tela, 0, 4, pa, ca, a * (1.0f - k));
  fcVeu(tela, 0, 4, pb, cb, a * k);
  fcVeuTopo(a * k);
}
// ---- Historia (CS-01, CS-04, CF-06, CF-09) -----------------------------------
// O texto do papel: titulo e ano, o personagem grande, o que a pessoa fez ali.
static void fcTituloTexto(const FdFicha *d, int idx, const CbTroca *tr, float saida, float a) {
  const FmCredito *c = &d->c[idx];
  char l1[200] = "", l3[260] = "", nome[FM_PAP], b[80];
  float e0 = tr ? cbTrocaLinha(tr, 0) : saida, e1 = tr ? cbTrocaLinha(tr, 1) : saida, e2 = tr ? cbTrocaLinha(tr, 2) : saida, dy0 = tr ? cbTrocaDy(e0) : 0, dy1 = tr ? cbTrocaDy(e1) : 0, dy2 = tr ? cbTrocaDy(e2) : 0;
  fcPersonagem(c, nome, sizeof nome);
  if (nome[0]) fcJunta(l1, sizeof l1, c->titulo);
  if (c->ano > 0) { snprintf(b, sizeof b, "%d", c->ano); fcJunta(l1, sizeof l1, b); }
  if (c->proximo) fcJunta(l1, sizeof l1, i18n("Em breve"));
  fm_rotulo(c, b, sizeof b, i18n); fcJunta(l3, sizeof l3, b);
  if (c->tv && c->eps > 0) { snprintf(b, sizeof b, i18n(c->eps == 1 ? "%d episódio" : "%d episódios"), c->eps); fcJunta(l3, sizeof l3, b); }
  if (c->nota > 0) { char n[16]; badge_nota_texto(n, sizeof n, c->nota); snprintf(b, sizeof b, "TMDB %s", n); fcJunta(l3, sizeof l3, b); }
  fcTextoCorta(TXT_CB_26M, l1, NV_C_GLASS_FG_88, FC_M, 226.0f + FC_BY + dy0, 1000.0f, a * e0);
  txt_cabe_bruta(TXT_CB_96B, nome[0] ? nome : c->titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), FC_M, 260.0f + FC_BY + dy1, 1180.0f, 0.5f, a * e1);
  fcTextoCorta(TXT_CB_24M, l3, NV_C_GLASS_FG_88, FC_M, 384.0f + FC_BY + dy2, 1000.0f, a * e2);
}
// O vao entre dois cartazes vizinhos. Com poucos papeis, um intervalo de cinco anos ou
// mais abre a fila e diz quanto tempo passou.
static float fcVao(const FdFicha *d, int i, int foco, int *anosV) {
  int de = d->c[fcOrd[i]].ano, ate = d->c[fcOrd[i + 1]].ano, dif = de > 0 && ate > 0 ? ate - de : 0;
  *anosV = 0;
  if (fcNo <= 8 && fcFil != FH_DEST && dif >= 5) { *anosV = dif; return 150.0f + 14.4f * fminf((float)dif, 14.0f); }
  if (fcNo <= 6 && fcFil != FH_DEST) return 68.0f;
  if (i + 1 == foco) return 42.0f;
  if (i == foco) return 34.0f;
  // Destaques: a fila fecha de margem a margem, qualquer que seja o foco.
  if (fcFil == FH_DEST && i < foco && foco > 1) return anim_clamp((1372.0f - 132.0f * (float)(fcNo - 1) + (FC_FIM - FC_M - 1680.0f) - 22.0f * (float)(fcNo - foco - 2)) / (float)(foco - 1), 22.0f, 32.0f);
  return i < foco ? 32.0f : 22.0f;
}
#define FC_FOCO_X (786.0f + FC_X)
// O lugar do cartaz `i` com o foco parado em `foco`.
static float fcLugarCru(const FdFicha *d, int i, int foco) {
  float x = FC_FOCO_X;
  int v;
  if (i > foco) { x += 232.0f; for (int k = foco; k < i; k++) x += fcVao(d, k, foco, &v) + (k > foco ? 132.0f : 0.0f); }
  else for (int k = foco - 1; k >= i; k--) x -= fcVao(d, k, foco, &v) + 132.0f;
  return x;
}
// Fila que cabe inteira nao sai pela esquerda: ela toda anda para a direita, e o cartaz
// em foco vai junto. Para a esquerda nunca, porque ali moram os botoes.
static float fcLugar(const FdFicha *d, int i, int foco) {
  float x = fcLugarCru(d, i, foco), lo, sobra;
  if (fcNo > 12) return x;
  lo = fcLugarCru(d, 0, foco);
  sobra = FC_FIM - fcLugarCru(d, fcNo - 1, foco) - (foco == fcNo - 1 ? 232.0f : 132.0f);
  if (lo < FC_M && sobra > 0.0f) x += fminf(FC_M - lo, sobra);
  return x;
}
static void fcFila(const FdFicha *d, float a) {
  int f0 = (int)floorf(fcPos), f1 = f0 + 1, ini, fim;
  float fr = fcPos - (float)f0;
  if (f0 < 0) { f0 = f1 = 0; fr = 0; }
  if (f0 >= fcNo - 1) { f0 = f1 = fcNo - 1; fr = 0; }
  if (fcNo < 1) return;
  a *= anim_suave(anim_clamp(fcFilaT / 0.22f, 0, 1));
  ini = f0 - 6 < 0 ? 0 : f0 - 6; fim = f1 + 9 >= fcNo ? fcNo - 1 : f1 + 9;
  for (int volta = 0; volta < 2; volta++) for (int i = ini; i <= fim; i++) {
    const FmCredito *c = &d->c[fcOrd[i]];
    const FmEstado *s = &d->st[fcOrd[i]];
    float g = anim_clamp(1.0f - fabsf((float)i - fcPos), 0, 1), x = anim_mistura(fcLugar(d, i, f0), fcLugar(d, i, f1), fr), w = anim_mistura(132.0f, 232.0f, g), h = w * 1.5f, al, cx = x + w * 0.5f;
    GfxRect r = { x, 790.0f + FC_BY - h, w, h };
    char nome[FM_PAP], ano[24];
    int anosV;
    if ((g > 0.5f) != volta) continue;   // o que cresce passa por cima
    al = a * anim_clamp((x + 60.0f) / 120.0f, 0, 1) * anim_clamp((NV_TELA_W - ANC(58.0f) - x - w) / 60.0f, 0, 1);
    if (al <= 0.002f) continue;
    fcSombra(r, 14.0f + 6.0f * g, al * (0.35f + 0.65f * g));
    fcCartaz(c, r, 14.0f + 6.0f * g, al);
    fcEstadoCartaz(c, s, r, al);
    fcPersonagem(c, nome, sizeof nome);
    if (c->ano > 0) snprintf(ano, sizeof ano, "%d", c->ano); else ano[0] = 0;
    fcCentro(TXT_CB_20B, nome[0] ? nome : c->titulo, NV_C_GLASS_FG, cx, 802.0f + FC_BY, 152.0f + 48.0f * g, al * (0.85f + 0.15f * g));
    fcCentro(TXT_CB_19M, c->proximo ? i18n("Em breve") : ano, NV_C_GLASS_FG_62, cx, 830.0f + FC_BY, 152.0f, al);
    if (i < fcNo - 1) {
      float x2 = anim_mistura(fcLugar(d, i + 1, f0), fcLugar(d, i + 1, f1), fr), lx = x + w + 20.0f, lw = x2 - lx - 20.0f;
      fcVao(d, i, f0, &anosV);
      if (anosV && lw > 60.0f) {
        float av = al * anim_clamp((NV_TELA_W - ANC(80.0f) - x2) / 60.0f, 0, 1);
        snprintf(ano, sizeof ano, i18n("%d anos"), anosV);
        gfx_cor((GfxRect){ lx, 714.0f + FC_BY, lw, 1.0f }, 0, 1, 1, 1, 0.20f * av);
        fcCentro(TXT_CB_20M, ano, NV_C_GLASS_FG_62, lx + lw * 0.5f, 678.0f + FC_BY, lw, av);
      }
    }
  }
}
// Regua da carreira (atualizacao R, quadro y 868): os capitulos em trechos (o
// do titulo em foco claro), sob cada um o ano de inicio e o marco que o abre,
// um traco por titulo da sequencia (marco mais alto; visto claro, em
// andamento no acento, nao visto apagado, futuro em ponto) e a bolinha no
// titulo em foco. Acima, a direita, «capítulo · você viu X de Y».
#define FC_RG_Y (872.0f + FC_BY)
static float fcReguaX(float v, float y0, float y1) {
  return FC_M + (FC_FIM - FC_M) * anim_clamp((v - y0) / (y1 - y0), 0, 1);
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
// sequencia (o filtro vale). Devolve 0 no limite.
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
static int fcNaFila(int i) { for (int k = 0; k < fcNo; k++) if (fcOrd[k] == i) return 1; return 0; }
static void fcRegua(const FdFicha *d, float a) {
  FmMarco m[FM_MARCOS_MAX];
  FmCap caps[FM_CAP_MAX];
  int nm, nc = fcCaps(d, m, &nm, caps), a0 = 0, a1 = 0, ci = -1, marco[FM_CAP_MAX];
  float y0, y1, xs[FM_CAP_MAX + 1];
  static const char capVivo;
  static CbTxt txCap;
  float foco = fcFoco(500, aba == 0 && fcZona == FZ_REGUA);
  char b[200], t2[64];
  const FmCredito *cur = &d->c[fcAtual];
  for (int i = 0; i < d->n; i++) {
    if (d->c[i].ruido || d->c[i].ano <= 0) continue;
    if (!a0 || d->c[i].ano < a0) a0 = d->c[i].ano;
    if (d->c[i].ano > a1) a1 = d->c[i].ano;
  }
  if (!a0) return;
  y0 = (float)a0; y1 = (float)a1 + 1.0f;
  if (cur->ano > 0) ci = fcCapDe(caps, nc, cur->ano);
  // O titulo marco de cada capitulo (o traco alto).
  for (int i = 0; i < nc; i++) {
    marco[i] = -1;
    for (int j = 0; j < nm; j++) if (m[j].tipo == caps[i].tipo && m[j].ano == caps[i].de) marco[i] = m[j].idx;
  }
  // Sem filtro, o capitulo e quanto a pessoa viu dele; com filtro, quantos papeis e de quando.
  b[0] = 0;
  if (fcFil > FH_TODOS && fcNo > 0) {
    int de = d->c[fcOrd[0]].ano, ate = 0;
    for (int k = 0; k < fcNo; k++) if (d->c[fcOrd[k]].ano > ate) ate = d->c[fcOrd[k]].ano;
    fcJunta(b, sizeof b, i18n(FH_NOME[fcFil]));
    snprintf(t2, sizeof t2, i18n(fcNo == 1 ? "%d título" : "%d títulos"), fcNo); fcJunta(b, sizeof b, t2);
    if (de > 0) { if (ate > de) snprintf(t2, sizeof t2, "%d \xe2\x80\x93 %d", de, ate); else snprintf(t2, sizeof t2, "%d", de); fcJunta(b, sizeof b, t2); }
  } else if (ci >= 0) {
    int v = 0, t = 0;
    for (int k = 0; k < d->n; k++) {
      const FmCredito *c = &d->c[k];
      if (c->ruido || c->proximo || c->ano < caps[ci].de || c->ano > caps[ci].ate) continue;
      t++; v += d->st[k].estado == FM_VISTO;
    }
    snprintf(b, sizeof b, i18n("%s · você viu %d de %d"), i18n(fm_capitulo_nome(caps[ci].tipo)), v, t);
  }
  cbTextoVivo(&txCap, TXT_CB_22B, b, NV_C_GLASS_FG, FC_FIM, FC_RG_Y + 9.0f, 700.0f, 1, a);
  // Trechos.
  for (int i = 0; i < nc; i++) {
    float x0 = fcReguaX((float)caps[i].de, y0, y1) + (i ? 3.0f : 0.0f);
    float x1 = fcReguaX((float)caps[i].ate + 1.0f, y0, y1) - (i < nc - 1 ? 3.0f : 0.0f);
    unsigned cor = fcTinta(NV_C_GLASS_FG_32, fcTinta(NV_C_GLASS_FG_88, NV_C_GLASS_FG, foco), foco_vivo(&capVivo, i, i == ci));
    xs[i] = x0;
    if (x1 > x0) gfx_cor((GfxRect){ x0, FC_RG_Y + 94.0f, x1 - x0, 8.0f }, 0.5f, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
  }
  if (!nc) gfx_cor((GfxRect){ FC_M, FC_RG_Y + 94.0f, FC_FIM - FC_M, 8.0f }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG_32), GFX_TOK_A(NV_C_GLASS_FG_32) * a);
  // Um traco por titulo da carreira: marco mais alto, visto claro, o em foco na cor do
  // destaque, futuro baixo. Fora do filtro apaga; anos cheios afinam os tracos.
  for (int k = 0; k < d->n; k++) {
    const FmCredito *c = &d->c[k];
    const FmEstado *s = &d->st[k];
    float v = fcDataNum(c), x, h = 18.0f, w = 6.0f, op = a * (fcFil <= FH_TODOS || fcNaFila(k) ? 1.0f : 0.32f);
    int viz = 0;
    if (c->ruido || v <= 0) continue;
    x = fcReguaX(v, y0, y1);
    for (int j = 0; j < d->n; j++) viz += !d->c[j].ruido && d->c[j].ano == c->ano;
    if (viz > 6) w = viz > 9 ? 3.0f : 4.0f;
    for (int i = 0; i < nc; i++) if (marco[i] == k) h = 30.0f;
    if (c->proximo || s->estado == FM_EM_BREVE) h = 10.0f;
    { GfxRect r = { x - w * 0.5f, FC_RG_Y + 88.0f - h, w, h };
      if (k == fcAtual) { const Acetinado *m = cbAcet(); gfx_cor(r, 0.5f * fminf(w, h) / h, 0.3f + 0.7f * m->cima[0], 0.3f + 0.7f * m->cima[1], 0.3f + 0.7f * m->cima[2], a); }
      else {
        unsigned cor = s->estado == FM_VISTO || (fcFil > FH_TODOS && fcNaFila(k)) ? NV_C_GLASS_FG : NV_C_GLASS_FG_32;
        gfx_cor(r, 0.5f * fminf(w, h) / h, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * op);
      } }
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
      if ((x < prev + 16.0f || x < FC_M) && nome[0]) {
        snprintf(b, sizeof b, "%s", ano);
        w = fcLarg(TXT_CB_22B, b); x = xs[i];
        if (x + w > lim) x = lim - w;
      }
      if (x < prev + 16.0f || x < FC_M) continue;
      fcTexto(TXT_CB_22B, b, fcTinta(NV_C_GLASS_FG_62, NV_C_GLASS_FG, foco * foco_vivo(&capVivo, i, i == ci)), x, ly, a);
      prev = x + w;
    }
    if (temUlt && fimAno >= prev + 16.0f) fcTexto(TXT_CB_22B, ult, NV_C_GLASS_FG_62, fimAno, ly, a);
  }
}

static void fcHistoria(const FdFicha *d, float a) {
  static const char dono;
  float e0 = fcCascata(0), e1 = fcCascata(1), e2 = fcCascata(2), e3 = fcCascata(3), dy = NV_MOTION_ENTER_DY, x = FC_M;
  if (fcAtual < 0 || fcAtual >= d->n) return;
  { for (int i = 0; i < FH_N; i++) {
      char n[16];
      int q = i ? fcQuantos(d, i) : 0;
      if (i && !q) continue;
      snprintf(n, sizeof n, "%d", q);
      x += fcPil(x, 126.0f + FC_TY, i18n(FH_NOME[i]), i ? n : NULL, &dono, i, i == fcFil, aba == 0 && fcZona == FZ_FILTRO, a * e0) + 4.0f;
    } }
  if (fcAnt >= 0 && fcAnt < d->n && fcTxt.sai > 0.002f) fcTituloTexto(d, fcAnt, NULL, fcTxt.sai, a * e1);
  { float yk = (1.0f - e1) * dy;
    if (yk > 0.1f) gfx_transformar(0, 0, 1, fcBorda.x, yk);
    fcTituloTexto(d, fcAtual, &fcTxt, 1.0f, a * e1);
    if (yk > 0.1f) { if (fcBorda.x != 0.0f) gfx_transformar(0, 0, 1, fcBorda.x, 0); else gfx_sem_transformar(); } }
  // As acoes: a principal acende com o cartaz em foco.
  { const FmCredito *c = &d->c[fcAtual];
    const FmEstado *s = &d->st[fcAtual];
    char b[96];
    const char *ico, *r1 = fcAcao1(c, s, b, sizeof b, &ico), *r2 = i18n(fcToca(fcAtual) ? "Ver título" : fcNaLista(c) ? "Na sua lista" : "Minha lista"), *i2 = fcToca(fcAtual) ? "aj_info" : fcNaLista(c) ? "visto" : "mais";
    float ao = a * e2 * fcTxt.ent, y = 444.0f + FC_BY + (1.0f - e2) * dy;
    x = FC_M + fcBot(FC_M, y, ico, r1, fcFoco(100, aba == 0 && fcZona == FZ_FILA), ao) + 12.0f;
    if (fcToca(fcAtual) || fcCat(c)) fcBot(x, y, i2, x + fcBotW(r2) < 770.0f + FC_X ? r2 : NULL, fcFoco(101, aba == 0 && fcZona == FZ_SEGUNDA), ao); }
  fcFila(d, a * e2);
  fcRegua(d, a * e3);
}
// ---- Filmografia (CS-02, CS-03, CF-07, CF-08) --------------------------------
static float fcCascata(int k) {
  if (fcSaindo) return 1.0f;
  if (anim_politica_reduzida) return fcRampa(fcAbaT, 0.0f, NV_MOTION_FADE_REDUCED_MS / 1000.0f);
  return anim_saida(anim_atraso(fcAbaT - 0.05f, k, NV_MOTION_STAGGER_MS, 320.0f));
}
static const struct { int papel, fil; const char *nome; } FC_PAP[5] = {
  { FM_P_TODOS, FH_TODOS, "Todas" }, { FM_P_ATUA, FH_ATUA, "Atuação" }, { FM_P_VOZ, FH_VOZ, "Voz" }, { FM_P_DIR, FH_DIR, "Direção" }, { FM_P_ROT, FH_ROT, "Roteiro" } };
static const char *const FC_ORD[FM_O_N] = { "Recentes", "Antigos", "Mais votados" };
// Os papeis que a pessoa tem, na ordem da linha de cima. Devolve quantos.
static int fcPapeisDa(const FdFicha *d, int *v) { int n = 0; for (int i = 0; i < 5; i++) if (!i || fcQuantos(d, FC_PAP[i].fil)) v[n++] = i; return n; }
static int fcFiltroExtra(void) { return filtro.tipo != FM_T_TODOS || filtro.status != FM_S_TODOS || ruido; }
static void fcGradeNova(void) { fcGrT = 0.0f; fcRolar = fcRolarV = 0.0f; fcCol = 0; preparar(); }
static void fcGrade(const FdFicha *d, float a) {
  static const char dono;
  float e0 = fcCascata(0), x = FC_M, y = 126.0f + FC_TY, lim, ag;
  int fz = aba == 1 && fcZona == FZ_FILTRO;
  int v[5], n = fcPapeisDa(d, v);
  char b[160];
  // Direita: a ordem e o painel de filtros.
  { const char *r2 = i18n("Filtrar"), *r1 = i18n(FC_ORD[filtro.ordem]);
    float x2 = FC_FIM - fcFinoW(r2), x1 = x2 - 6.0f - fcFinoW(r1);
    float ad = a * e0 * anim_clamp(1.0f - 2.2f * fcPaE, 0, 1);
    lim = x1 - 16.0f;
    fcFino(x1, y, "aj_arrow-up-down", r1, fcFoco(211, aba == 1 && fcZona == FZ_SEGUNDA && fcCol == 0), ad);
    fcFino(x2, y, "aj_sliders-horizontal", r2, fcFoco(212, aba == 1 && fcZona == FZ_SEGUNDA && fcCol == 1), ad);
    if (fcFiltroExtra()) gfx_cor((GfxRect){ FC_FIM - 11.0f, 125.0f + FC_TY, 11.0f, 11.0f }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), ad); }
  if (fcParOn) {   // so os titulos com a parceria
    snprintf(b, sizeof b, "%d", ni);
    x += fcPil(x, y, fcParF.nome, b, &dono, 90, 1, fz, a * e0) + 4.0f;
  }
  for (int i = 0; i < n; i++) {
    char c[16];
    int sel = !fcParOn && FC_PAP[v[i]].papel == filtro.papel;
    snprintf(c, sizeof c, "%d", fcQuantos(d, FC_PAP[v[i]].fil));
    if (x + fcPilW(i18n(FC_PAP[v[i]].nome), c) > lim) break;
    x += fcPil(x, y, i18n(FC_PAP[v[i]].nome), c, &dono, i, sel, fz, a * e0) + 4.0f;
  }
  if (!ni) { fcTexto(TXT_CB_24M, i18n("Nenhum título com esses filtros. Mude um filtro acima."), NV_C_GLASS_FG_62, FC_M, 260.0f + FC_TY, a * e0); return; }
  gfx_recorte(0, 180.0f + FC_TY, NV_TELA_W, NV_TELA_H - 180.0f - FC_TY);
  for (int volta = 0; volta < 2; volta++) for (int i = 0; i < ni; i++) {   // o que tem o foco passa por cima dos vizinhos
    int lin = i / FC_GR_COLS, cl = i % FC_GR_COLS;
    const FmCredito *c = &d->c[indices[i]];
    const FmEstado *s = &d->st[indices[i]];
    float yy = FC_GR_Y + (float)lin * FC_GR_PASSO_Y - fcRolar, g = fcSaindo ? 0.0f : fcFocoGr[i], e, px;
    BtAntes ant;
    GfxRect r;
    char p[FM_PAP];
    if ((g > 0.01f) != volta) continue;
    if (yy > NV_TELA_H) { if (volta) continue; break; }
    if (yy + FC_GR_PASSO_Y < 190.0f + FC_TY) continue;
    e = fmaxf(0.0f, fcCascata(cl + 2 * (lin - (int)(fcRolar / FC_GR_PASSO_Y))));
    ag = a * e * (fcSaindo ? 1.0f : anim_suave(anim_clamp(fcGrT / 0.24f, 0, 1)));
    // A linha que sobe por tras dos filtros apaga antes de encostar neles.
    ag *= anim_clamp((yy + 330.0f - 150.0f - FC_TY) / 160.0f, 0, 1);
    if (ag <= 0.002f) continue;
    yy += (1.0f - e) * NV_MOTION_ENTER_DY;
    g = foco_vivo(fcFocoGr, i, !fcSaindo && !fcPa && !camada && fcZona == FZ_FILA && i == fcCol);   // o foco de sempre (bt_ergue)
    px = 0.0f;
    if (!anim_politica_reduzida && fcZona == FZ_FILA && !fcSaindo && lin == fcCol / FC_GR_COLS && i != fcCol) {   // os vizinhos abrem 8 px
      float gv = foco_vivo(fcFocoGr, fcCol, !fcPa && !camada);
      px = (i > fcCol ? 8.0f : -8.0f) * gv; g = foco_vivo(fcFocoGr, i, 0);
    }
    r = (GfxRect){ FC_M + FC_GR_PASSO_X * (float)cl + px, yy, FC_GR_W, FC_GR_H };
    ant = bt_ergue(r, 18.0f, g, MOVF_CARTAZ, ag);
    fcCartaz(c, r, 18.0f, ag);
    fcEstadoCartaz(c, s, r, ag);
    bt_fio(r, 18.0f, g, ag);
    bt_fim(ant);
    fcTextoCorta(TXT_CB_21B, c->titulo, NV_C_GLASS_FG, FC_M + FC_GR_PASSO_X * (float)cl, yy + 342.0f + 6.0f * g, FC_GR_W, ag);
    fcPersonagem(c, p, sizeof p);
    if (!p[0]) fm_rotulo(c, p, sizeof p, i18n);
    if (c->ano > 0) snprintf(b, sizeof b, "%d%s%s", c->ano, p[0] ? " \xc2\xb7 " : "", p); else snprintf(b, sizeof b, "%s", p);
    fcTextoCorta(TXT_CB_19M, b, g > 0.5f ? NV_C_GLASS_FG_88 : NV_C_GLASS_FG_62, FC_M + FC_GR_PASSO_X * (float)cl, yy + 370.0f + 6.0f * g, FC_GR_W, ag);
  }
  gfx_sem_recorte();
  { float resta = FC_GR_Y + (float)((ni - 1) / FC_GR_COLS) * FC_GR_PASSO_Y + 393.0f - fcRolar - (NV_TELA_H - 80.0f);   // ha mais abaixo: o pe apaga
    static const float p[2] = { 0, 1 }; static const unsigned c[2] = { 0, 230 };
    if (resta > 0.0f) fcVeu((GfxRect){ 0, NV_TELA_H - 180.0f, NV_TELA_W, 180.0f }, 0, 2, p, c, a * fminf(resta / 60.0f, 1.0f)); }
}

// ---- Sobre (CS-05, CS-11, CF-10, CF-29) --------------------------------------
static void fcSobreFatos(const FdFicha *d, char f[3][200], const char *rot[3]) {
  char t[120];
  rot[0] = i18n("Nascimento"); rot[1] = i18n("Origem"); rot[2] = i18n("Prêmio");
  f[0][0] = f[1][0] = f[2][0] = 0;
  if (pessoa_nascimento()[0]) {
    desc_data_extenso(pessoa_nascimento(), f[0], 200);
    if (pessoa_morte()[0]) { desc_data_extenso(pessoa_morte(), t, sizeof t); snprintf(f[0] + strlen(f[0]), 200 - strlen(f[0]), " \xe2\x80\x93 %s", t); }
  }
  // "Santa Cruz, California, USA": cidade e regiao bastam.
  { const char *l = pessoa_lugar(), *v = strchr(l, ','), *v2 = v ? strchr(v + 1, ',') : NULL; snprintf(f[1], 200, "%.*s", (int)(v2 ? v2 - l : (long)strlen(l)), l); }
  if (d->np) { if (d->premios[0].ano) snprintf(f[2], 200, "%s, %d", d->premios[0].nome, d->premios[0].ano); else snprintf(f[2], 200, "%s", d->premios[0].nome); }
}
static void fcSobre(const FdFicha *d, float a) {
  float k = anim_clamp(fcParK, 0, 1), aA = a * anim_clamp(1.0f - 2.0f * k, 0, 1), aB = a * anim_clamp(2.0f * k - 1.0f, 0, 1), e0 = fcCascata(0), e1 = fcCascata(1), e2 = fcCascata(2), dy = NV_MOTION_ENTER_DY, h, y;
  char f[3][200], b[700];
  const char *rot[3];
  char *bio = pessoa_bio();
  const char *txt = bio && bio[0] ? bio : i18n("O TMDB ainda não tem biografia.");
  int np = parceria_n();
  fcSobreFatos(d, f, rot);
  if (aA > 0.002f) {
    float up = -30.0f * k;
    h = txt_bloco_corta_bruto(TXT_CB_28T, txt, 255, 255, 255, FC_M, 0, 860.0f, 40.0f, 0.0f, 4);
    y = 504.0f + FC_BY - h + up;
    txt_cabe_bruta(TXT_CB_84B, pessoa_nome(), GFX_TOK_BYTES(NV_C_GLASS_FG), FC_M, y - 120.0f + (1.0f - e0) * dy, 900.0f, 0.6f, aA * e0);
    txt_bloco_corta_bruto(TXT_CB_28T, txt, GFX_TOK_BYTES(NV_C_GLASS_FG), FC_M, y + (1.0f - e0) * dy, 860.0f, 40.0f, aA * e0 * 0.9f, 4);
    if (bio && bio[0]) fcBot(FC_M, 566.0f + FC_BY + up + (1.0f - e1) * dy, "aj_book-open", i18n("Ler biografia completa"), fcFoco(120, aba == 2 && fcZona == FZ_FILA), aA * e1);
    if (pessoa_bio_ingles() && bio && bio[0]) fcTextoCorta(TXT_CB_19M, i18n("Sem biografia em português no TMDB; esta é a versão em inglês."), NV_C_GLASS_FG_62, FC_M, 644.0f + FC_BY + up, 860.0f, aA * e1);
    { float x = FC_M;
      for (int i = 0; i < 3; i++) {
        if (!f[i][0]) continue;
        fcTexto(TXT_CB_22M, rot[i], NV_C_GLASS_FG_62, x, 694.0f + FC_BY + up + (1.0f - e1) * dy, aA * e1);
        fcTextoCorta(TXT_CB_26B, f[i], NV_C_GLASS_FG, x, 726.0f + FC_BY + up + (1.0f - e1) * dy, 306.0f, aA * e1);
        x += 330.0f;
      } }
    if (np) {
      fcTexto(TXT_CB_24B, i18n("Trabalha com"), NV_C_GLASS_FG, FC_M, 814.0f + FC_BY + up, aA * e2);
      for (int i = 0; i < np && i < 7; i++) {
        Parceiro p;
        float cx = 166.0f + FC_X + 126.0f * (float)i, yy = 862.0f + FC_BY + up + (1.0f - e2) * dy;
        if (!parceria_ler(i, &p)) break;
        fcFoto(p.foto, (GfxRect){ cx - 46.0f, yy, 92.0f, 92.0f }, 46.0f, aA * e2);
        fcCentro(TXT_PA_NOVO, p.nome, NV_C_GLASS_FG, cx, yy + 104.0f, 126.0f, aA * e2);
        snprintf(b, sizeof b, i18n("%d títulos"), p.n);
        fcCentro(TXT_PA_NOVO, b, NV_C_GLASS_FG_62, cx, yy + 128.0f, 126.0f, aA * e2);
      }
    }
  }
  if (aB > 0.002f && np) {
    float up = 30.0f * (1.0f - k), fp = fcParPos;
    Parceiro p;
    b[0] = 0;
    txt_bloco_corta_bruto(TXT_CB_30T, txt, GFX_TOK_BYTES(NV_C_GLASS_FG), FC_M, 190.0f + FC_TY + up, 1180.0f, 43.0f, aB, 3);
    for (int i = 0; i < 3; i++) fcJunta(b, sizeof b, f[i]);
    fcTextoCorta(TXT_CB_24M, b, FC_APOIO, FC_M, 346.0f + FC_TY + up, 1180.0f, aB);
    if (bio && bio[0]) fcBot(FC_FIM - fcBotW(i18n("Ler completa")), 192.0f + FC_TY + up, "aj_book-open", i18n("Ler completa"), 0.0f, aB);
    if (fcParFoco >= np) fcParFoco = np - 1;
    if (parceria_ler(fcParFoco, &p)) {
      static CbTxt v1, v2, v3;
      char vt[64];
      float tx = 1.0f - anim_suave(anim_clamp((fabsf((float)fcParFoco - fp) - 0.06f) / 0.22f, 0, 1));
      cbTextoVivo(&v1, TXT_CB_24M, i18n(fcParFoco ? "Parcerias frequentes" : "Parceria mais frequente"), FC_APOIO, 476.0f + FC_X, 548.0f + FC_BY + up, 900.0f, 0, aB);
      cbTextoVivo(&v2, TXT_CB_52B, p.nome, NV_C_GLASS_FG, 476.0f + FC_X, 580.0f + FC_BY + up, 960.0f, 0, aB * tx);
      snprintf(b, sizeof b, i18n("%d títulos juntos"), p.n);
      cbTextoVivo(&v3, TXT_CB_24M, b, NV_C_GLASS_FG_88, 476.0f + FC_X, 648.0f + FC_BY + up, 900.0f, 0, aB * tx);
      snprintf(vt, sizeof vt, i18n("Ver %d títulos"), p.n);
      fcBot(FC_FIM - fcBotW(vt), 588.0f + FC_BY + up, "aj_clapperboard", vt, fcFoco(121, aba == 2 && fcZona == FZ_PE), aB);
    }
    // O primeiro da fila cresce e viaja para o lugar do cartao grande.
    for (int i = np - 1; i >= 0; i--) {
      float q = (float)i - fp, op = 1.0f, m;
      GfxRect r;
      if (q <= -1.0f) continue;
      m = anim_clamp(q, 0, 1);
      r = (GfxRect){ anim_mistura(120.0f, 476.0f, m) + FC_X, anim_mistura(520.0f, 710.0f, m) + FC_BY + up, anim_mistura(320.0f, 202.0f, m), anim_mistura(480.0f, 256.0f, m) };
      if (q < 0.0f) { r.x += q * 220.0f; op = anim_clamp(1.0f + 2.2f * q, 0, 1); }
      if (q > 1.0f) r.x += (q - 1.0f) * 224.0f;
      op *= anim_clamp((NV_TELA_W - 10.0f - r.x - r.w) / 110.0f, 0, 1);
      if (op <= 0.002f || !parceria_ler(i, &p)) continue;
      if (q < 0.6f) fcSombra(r, 24.0f, aB * op * (1.0f - m));
      fcFoto(p.foto, r, anim_mistura(26.0f, 16.0f, m), aB * op);
      if (q > 0.5f) fcTextoCorta(TXT_CB_20B, p.nome, NV_C_GLASS_FG, r.x, 978.0f + FC_BY + up, 210.0f, aB * op * anim_clamp(2.0f * q - 1.0f, 0, 1));
    }
  }
  free(bio);
}
// ---- Conquistas (CS-06, CS-12, CF-11, CF-30) ---------------------------------
// Uma conquista: os titulos dela na ordem da tela. A filmografia vai do que ja foi visto
// ao proximo e ao que falta; "Cinco de" e "Da estreia ao último" cabem inteiras.
typedef struct { FmConquista q; int idx[FM_MAX], ok[FM_MAX], n, foco0, nx, nCq, curta, falta; char nome[80]; } FcCq;
static int fcVale(const FmCredito *c, int papel) { return !c->ruido && !c->proximo && (c->papeis & papel); }
static int fcCqLer(const FdFicha *d, int sel, FcCq *o) {
  FmConquista cq[FM_CQ_MAX];
  int motivo, nivel, n = fm_conquistas(d->pessoa, pessoa_nome(), d->c, d->st, d->n, cq), trilhas = 0, papel, v[FM_MAX], nv = 0, w[FM_MAX], nw = 0;
  memset(o, 0, sizeof *o);
  o->nCq = n; o->nx = -1;
  if (!n) return 0;
  if (sel < 0 || sel >= n) sel = 0;
  o->q = cq[sel]; o->curta = !cq[sel].trilha;
  for (int i = 0; i < n; i++) trilhas += cq[i].trilha != 0;
  snprintf(o->nome, sizeof o->nome, "%s", o->q.trilha && trilhas == 1 ? i18n("Filmografia completa") : i18n(o->q.nome));
  papel = !strncmp(o->q.chave, "dir:", 4) ? FM_DIR : o->q.trilha ? FM_ATUA : (FM_ATUA | FM_DIR | FM_ROT);
  o->nx = fm_proximo(d->c, d->st, d->n, papel == FM_DIR ? FM_DIR : FM_ATUA, cq, n, &motivo, &nivel);
  if (o->nx >= 0 && !fcVale(&d->c[o->nx], papel)) o->nx = -1;
  if (strstr(o->q.chave, "/ponta")) {
    int pa = -1, pz = -1;
    for (int k = 0; k < d->n; k++) {
      const FmCredito *c = &d->c[k];
      if (c->ruido || c->proximo || c->ano <= 0) continue;
      if (pa < 0 || c->ano < d->c[pa].ano) pa = k;
      if (pz < 0 || c->ano >= d->c[pz].ano) pz = k;
    }
    if (pa >= 0) o->idx[o->n++] = pa;
    if (pz >= 0 && pz != pa) o->idx[o->n++] = pz;
    for (int i = 0; i < o->n; i++) o->ok[i] = fm_conta(&d->st[o->idx[i]]);
    o->foco0 = o->n > 1 && o->ok[0] ? 1 : 0;
    return 1;
  }
  for (int i = 0; i < d->n; i++) if (fcVale(&d->c[i], papel)) { if (fm_conta(&d->st[i])) v[nv++] = i; else if (i != o->nx) w[nw++] = i; }
  fcPorData(d, v, nv); fcPorData(d, w, nw);
  if (o->curta) {
    for (int i = 0; i < nv && o->n < 5; i++) { o->ok[o->n] = 1; o->idx[o->n++] = v[i]; }
    o->foco0 = o->n < 5 ? o->n : 4;
    if (o->nx >= 0 && o->n < 5) o->idx[o->n++] = o->nx;
    while (o->n < 5 && nw) {   // completa com os mais votados que faltam
      int m = 0;
      for (int i = 1; i < nw; i++) if (d->c[w[i]].votos > d->c[w[m]].votos) m = i;
      o->idx[o->n++] = w[m]; w[m] = w[--nw];
    }
    if (o->foco0 >= o->n) o->foco0 = o->n - 1;
    return 1;
  }
  for (int i = 0; i < nv; i++) { o->ok[o->n] = 1; o->idx[o->n++] = v[i]; }
  o->foco0 = o->n;
  if (o->nx >= 0) o->idx[o->n++] = o->nx;
  // O que falta comeca pelos que vem depois do proximo na carreira.
  { float alvo = o->nx >= 0 ? fcDataNum(&d->c[o->nx]) : 0;
    for (int passe = 0; passe < 2; passe++) for (int i = 0; i < nw; i++) if ((fcDataNum(&d->c[w[i]]) >= alvo) == !passe) o->idx[o->n++] = w[i]; }
  if (o->foco0 >= o->n) o->foco0 = o->n - 1;
  o->falta = o->n - nv;
  return 1;
}
static void fcRadial(float cx, float cy, float rx, float ry, const float *c, float al, float a) {
  float pos[2] = { 0, 1 };
  unsigned cor[2] = { cbRgb(c, al * a), cbRgb(c, 0.0f) };
  if (a > 0.002f) gfx_degrade_radial((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, cx, cy, rx, ry, 2, pos, cor);
}
// Duas luzes no escuro: a do cartaz na cor do titulo, a do cristal na dele. Completa, as
// duas viram ouro.
static void fcFundoConquistas(const FdFicha *d, float a) {
  static const char dono;
  static const float OU1[3] = { 0.42f, 0.29f, 0.07f }, CR0[3] = { 0.478f, 0.267f, 0.094f }, CR1[3] = { 0.604f, 0.416f, 0.122f };
  static FcCq o;
  float ouro, c1[3], c2[3];
  if (a <= 0.002f || !fcCqLer(d, fcCqSel, &o)) return;
  ouro = foco_vivo_k(&dono, 0, o.q.nivel >= (o.curta ? 1 : 4), (float)NV_MOTION_VEIL_K);
  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, GFX_TOK_RGB(NV_C_BG), a);
  for (int i = 0; i < 3; i++) { c1[i] = anim_mistura(cbAcet()->baixo[i] * 0.86f, OU1[i], ouro); c2[i] = anim_mistura(CR0[i], CR1[i], ouro); }
  fcRadial(0.52f, 0.10f, 0.55f, 0.65f, c1, 0.55f, a);
  fcRadial(0.80f, 0.38f, 0.35f, 0.475f, c2, anim_mistura(0.30f, 0.40f, ouro), a);
}
static void fcCristal(int nivel, GfxRect r, float a) {
  GLuint t = cristalp_tex(nivel, r.w > 100.0f ? 470 : 88);
  if (!t || a <= 0.002f) return;
  gfx_tex_aspect_atual = 0.0f;
  gfx_rect(r, t, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, a);
}
static void fcPonto(float cx, float cy, float t, int ok, float a) {
  GfxRect p = { cx - t * 0.5f, cy - t * 0.5f, t, t };
  if (a <= 0.002f) return;
  if (!ok) { gfx_cor(p, 0.5f, FC_PONTO[0], FC_PONTO[1], FC_PONTO[2], a); return; }
  gfx_cor(p, 0.5f, FC_COBRE[0], FC_COBRE[1], FC_COBRE[2], a);
  gfx_icone((GfxRect){ cx - t * 0.32f, cy - t * 0.32f, t * 0.64f, t * 0.64f }, "aj_check", 0.10f, 0.06f, 0.04f, a);
}
// Fila da filmografia: o em foco grande e os outros diminuindo para longe dele.
static const float FC_CQ_W[7] = { 236, 98, 92, 88, 84, 80, 76 };
static float fcCqW(int dist) { return FC_CQ_W[dist > 6 ? 6 : dist]; }
static float fcCqX(int i, int foco) {
  float x = FC_M;
  int ini = foco > 5 ? foco - 5 : 0;
  if (i < ini) return FC_M - 88.0f * (float)(ini - i);
  for (int k = ini; k < i; k++) x += fcCqW(abs(k - foco)) + 12.0f;
  return x;
}
static void fcCqFila(const FdFicha *d, const FcCq *o, float a) {
  int f0 = (int)floorf(fcCqPos), f1, ini, fim, fora = 0;
  float fr = fcCqPos - (float)f0, xr;
  if (f0 < 0) { f0 = 0; fr = 0; }
  if (f0 > o->n - 1) f0 = o->n - 1;
  f1 = f0 + 1 < o->n ? f0 + 1 : f0; if (f1 == f0) fr = 0;
  ini = f0 - 6 < 0 ? 0 : f0 - 6; fim = f1 + 4 >= o->n ? o->n - 1 : f1 + 4;
  for (int volta = 0; volta < 2; volta++) for (int i = ini; i <= fim; i++) {
    const FmCredito *c = &d->c[o->idx[i]];
    float g = anim_clamp(1.0f - fabsf((float)i - fcCqPos), 0, 1), dist = (float)i - fcCqPos, w, h, x, al;
    GfxRect r;
    if ((g > 0.5f) != volta) continue;
    w = anim_mistura(fcCqW(abs(i - f0)), fcCqW(abs(i - f1)), fr); h = w * 1.5f;
    x = anim_mistura(fcCqX(i, f0), fcCqX(i, f1), fr);
    r = (GfxRect){ x, 654.0f + FC_BY - 4.0f * g - h, w, h };
    al = a * anim_clamp(4.0f - dist, 0, 1) * anim_clamp(6.0f + dist, 0, 1);
    if (al <= 0.002f) continue;
    fcSombra(r, 10.0f + 8.0f * g, al * (0.3f + 0.7f * g));
    if (!o->ok[i] && g < 0.99f) gfx_cor(r, 10.0f / h, GFX_TOK_RGB(NV_C_BG), al);
    fcCartaz(c, r, 10.0f + 8.0f * g, al * (o->ok[i] ? 1.0f : 0.38f + 0.62f * g));
    if (g > 0.5f && d->st[o->idx[i]].estado == FM_ANDA) fcEstadoCartaz(c, &d->st[o->idx[i]], r, al * (2.0f * g - 1.0f));
    fcPonto(x + w * 0.5f, 684.0f + FC_BY, 20.0f + 6.0f * g, o->ok[i], al);
  }
  for (int i = f0 + 4; i < o->n; i++) fora += !o->ok[i];
  if (fora) {
    char b[48];
    xr = anim_mistura(fcCqX(f0 + 4, f0), fcCqX(f1 + 4, f1), fr);
    snprintf(b, sizeof b, i18n("mais %d"), fora);
    fcTexto(TXT_CB_20B, b, NV_C_GLASS_FG, xr + 4.0f, 560.0f + FC_BY, a);
    fcTexto(TXT_CB_20M, i18n("a ver"), NV_C_GLASS_FG_62, xr + 4.0f, 588.0f + FC_BY, a);
  }
}
// As conquistas curtas: todos os cartazes a vista, na linha que acende.
static void fcCqCurta(const FdFicha *d, const FcCq *o, float a) {
  int ult = -1;
  for (int i = 0; i < o->n; i++) if (o->ok[i]) ult = i; else break;
  gfx_cor((GfxRect){ 205.0f + FC_X, 690.0f + FC_BY, 218.0f * (float)(o->n - 1), 3.0f }, 0.5f, 1, 1, 1, 0.12f * a);
  if (ult > 0) gfx_cor((GfxRect){ 205.0f + FC_X, 690.0f + FC_BY, 218.0f * (float)ult, 3.0f }, 0.5f, FC_COBRE[0], FC_COBRE[1], FC_COBRE[2], a);
  for (int i = 0; i < o->n; i++) {
    const FmCredito *c = &d->c[o->idx[i]];
    float g = anim_clamp(1.0f - fabsf((float)i - fcCqPos), 0, 1), cx = 205.0f + FC_X + 218.0f * (float)i, w = 170.0f + 18.0f * g;
    GfxRect r = { cx - w * 0.5f, 650.0f + FC_BY - w * 1.5f, w, w * 1.5f };
    char p[FM_PAP];
    fcSombra(r, 16.0f, a * (0.4f + 0.6f * g));
    if (!o->ok[i]) gfx_cor(r, 16.0f / r.h, GFX_TOK_RGB(NV_C_BG), a);
    fcCartaz(c, r, 16.0f, a * (o->ok[i] ? 1.0f : 0.5f + 0.5f * g));
    if (d->st[o->idx[i]].estado == FM_ANDA) fcEstadoCartaz(c, &d->st[o->idx[i]], r, a);
    fcPonto(cx, 691.0f + FC_BY, 30.0f, o->ok[i], a);
    fcCentro(TXT_CB_22B, c->titulo, NV_C_GLASS_FG, cx, 722.0f + FC_BY, 206.0f, a * (0.86f + 0.14f * g));
    fcPersonagem(c, p, sizeof p);
    if (!p[0] && c->ano > 0) snprintf(p, sizeof p, "%d", c->ano);
    fcCentro(TXT_CB_20M, p, NV_C_GLASS_FG_62, cx, 752.0f + FC_BY, 206.0f, a);
  }
}
static int fcCqNivel(const FmConquista *q) { return q->trilha ? q->nivel : q->nivel ? 4 : 0; }
static void fcConquistas(const FdFicha *d, float a) {
  static const char dono, dChip;
  static FcCq o;
  FmConquista cq[FM_CQ_MAX];
  float e0 = fcCascata(0), e1 = fcCascata(1), e2 = fcCascata(2), e3 = fcCascata(3), dy = NV_MOTION_ENTER_DY, x, t = anim_suave(anim_clamp(fcCqT / 0.26f, 0, 1));
  char b[260], s[160];
  int nv, col;
  if (!fcCqLer(d, fcCqSel, &o)) { txt_bloco(TXT_CB_24M, "Ainda não há uma trilha para esta pessoa.", GFX_TOK_BYTES(NV_C_GLASS_FG_88), FC_M, 180.0f + FC_TY, 900.0f, 35.0f, a * 0.88f, 2); return; }
  if (fcCqCol < 0 || fcCqCol >= o.n) { fcCqCol = o.foco0; fcCqPos = (float)o.foco0; fcCqPosV = 0; }
  col = fcCqCol; nv = fcCqNivel(&o.q);
  txt_cabe_bruta(TXT_CB_64B, o.nome, GFX_TOK_BYTES(NV_C_GLASS_FG), FC_M, 136.0f + FC_TY + (1.0f - e0) * dy, 1080.0f, 0.6f, a * e0 * t);
  snprintf(b, sizeof b, i18n("%d de %d vistos"), o.q.visto, o.q.total);
  fcTexto(TXT_CB_26M, b, FC_APOIO, FC_M, 218.0f + FC_TY + (1.0f - e0) * dy, a * e0 * t);
  if (o.n > 0) {
    const FmCredito *c = &d->c[o.idx[col]];
    const FmEstado *st = &d->st[o.idx[col]];
    if (o.curta) fcCqCurta(d, &o, a * e1 * t);
    else {
      static CbTxt v1, v2;
      char p[FM_PAP];
      fcCqFila(d, &o, a * e1 * t);
      cbTextoVivo(&v1, TXT_CB_44B, c->titulo, NV_C_GLASS_FG, FC_M, 722.0f + FC_BY, 1060.0f, 0, a * e2 * t);
      b[0] = 0;
      if (c->ano > 0) { snprintf(s, sizeof s, "%d", c->ano); fcJunta(b, sizeof b, s); }
      fcPersonagem(c, p, sizeof p);
      if (p[0]) { snprintf(s, sizeof s, i18n("como %s"), p); fcJunta(b, sizeof b, s); }
      if (st->estado == FM_VISTO) fcJunta(b, sizeof b, i18n("Visto"));
      else if (c->tv && c->eps > 0 && st->estado == FM_ANDA && st->epsVistos >= 0) {
        int fl = c->eps - st->epsVistos;
        if (fl == 1) snprintf(s, sizeof s, "%s", i18n("falta 1 episódio")); else snprintf(s, sizeof s, i18n("faltam %d episódios"), fl);
        fcJunta(b, sizeof b, s);
      } else if (st->estado == FM_ANDA) {
        const CatItem *it = fcCat(c);
        if (it && it->restanteMin > 0) { char m[32]; fcMinCurto(it->restanteMin, m, sizeof m); snprintf(s, sizeof s, i18n("%s restantes"), m); fcJunta(b, sizeof b, s); }
      } else { snprintf(s, sizeof s, i18n("ao terminar: %d de %d"), o.q.visto + 1, o.q.total); fcJunta(b, sizeof b, s); }
      cbTextoVivo(&v2, TXT_CB_24M, b, NV_C_GLASS_FG_88, FC_M, 784.0f + FC_BY, 1060.0f, 0, a * e2 * t);
    }
    { const char *ico, *r1 = fcAcao1(c, st, b, sizeof b, &ico), *r2 = i18n(st->estado == FM_VISTO ? "Ver título" : "Já vi");
      float y = 840.0f + FC_BY + (1.0f - e2) * dy;
      x = FC_M + fcBot(FC_M, y, ico, r1, fcFoco(130, aba == 3 && fcZona == FZ_FILA), a * e2 * t) + 12.0f;
      fcBot(x, y, st->estado == FM_VISTO ? "aj_info" : "aj_check", r2, fcFoco(131, aba == 3 && fcZona == FZ_SEGUNDA), a * e2 * t); }
  }
  // O cristal do nivel, o nome dele e quanto falta para o proximo.
  { float ac = a * e1, z = anim_politica_reduzida ? 1.0f : 0.94f + 0.06f * e1;
    GfxRect r = { 1560.0f + FC_DIR_X - 235.0f * z, 404.0f + FC_BY - 235.0f * z, 470.0f * z, 470.0f * z };
    for (int i = 0; i <= 5; i++) { float w = foco_vivo_k(&dono, i, i == nv, (float)NV_MOTION_VEIL_K); if (w > 0.004f || i == nv) fcCristal(i, r, ac * w); }
    fcIcone("aj_clapperboard", 1523.0f + FC_DIR_X, 367.0f + FC_BY, 74.0f, NV_C_GLASS_FG, ac * 0.95f);
    fcCentro(TXT_CB_38B, o.q.trilha ? i18n(fm_nivel_nome(nv)) : i18n(o.q.nivel ? "Completa" : o.q.visto ? "Em andamento" : "Ainda não"), NV_C_GLASS_FG, 1560.0f + FC_DIR_X, 612.0f + FC_BY, 520.0f, ac * t);
    b[0] = 0;
    if (o.q.trilha && nv < 4) {
      int fl = fm_precisa(nv + 1, o.q.total) - o.q.visto;
      if (fl == 1) snprintf(b, sizeof b, i18n("Mais 1 título leva a %s"), i18n(fm_nivel_nome(nv + 1)));
      else snprintf(b, sizeof b, i18n("Mais %d títulos levam a %s"), fl, i18n(fm_nivel_nome(nv + 1)));
    } else if (o.q.visto >= o.q.total) snprintf(b, sizeof b, i18n("Você já viu %d de %d"), o.q.visto, o.q.total);
    else snprintf(b, sizeof b, i18n("faltam %d"), o.q.total - o.q.visto);
    b[0] = (char)toupper((unsigned char)b[0]);
    fcCentro(TXT_CB_24M, b, NV_C_GLASS_FG_88, 1560.0f + FC_DIR_X, 664.0f + FC_BY, 520.0f, ac * t);
    for (int l = 1; l <= 4; l++) {
      GfxRect p = { 1376.0f + FC_DIR_X + 94.0f * (float)(l - 1), 730.0f + FC_BY, 86.0f, 6.0f };
      float de = o.q.trilha ? (float)fm_precisa(l - 1, o.q.total) : (float)o.q.total * (float)(l - 1) / 4.0f, ate = o.q.trilha ? (float)fm_precisa(l, o.q.total) : (float)o.q.total * (float)l / 4.0f;
      float q = ate > de ? anim_clamp(((float)o.q.visto - de) / (ate - de), 0, 1) : o.q.visto >= o.q.total;
      gfx_cor(p, 0.5f, 1, 1, 1, 0.18f * ac);
      p.w *= q * (fcSaindo ? 1.0f : anim_saida(anim_clamp(fminf(fcAbaT - 0.2f, fcCqT) / 0.6f - 0.12f * (float)(l - 1), 0, 1)));
      if (p.w > 1.0f) { p.w = fmaxf(p.w, 6.0f); if (nv >= 4) gfx_cor(p, 0.5f, FC_OURO[0], FC_OURO[1], FC_OURO[2], ac); else gfx_cor(p, 0.5f, FC_COBRE[0], FC_COBRE[1], FC_COBRE[2], ac); }
    } }
  // As conquistas com a pessoa, no pe.
  { int n = fm_conquistas(d->pessoa, pessoa_nome(), d->c, d->st, d->n, cq);
    float y = 948.0f + FC_BY + (1.0f - e3) * dy, ap = a * e3;
    static FcCq q;
    x = FC_M;
    for (int i = 0; i < n; i++) {
      float sel = foco_vivo(&dChip, i, i == fcCqSel), f = fcFoco(220 + i, aba == 3 && fcZona == FZ_PE && fcCol == i), w, wn;
      unsigned tinta = bt_tinta(f, BT_PAGINA, 0.80f + 0.20f * sel);
      fcCqLer(d, i, &q);
      snprintf(s, sizeof s, i18n("%d de %d"), cq[i].visto, cq[i].total);
      wn = fcLarg(TXT_CB_20B, q.nome); w = 50.0f + wn + 8.0f + fcLarg(TXT_CB_19M, s) + 18.0f;
      { BtAntes ant = bt_fundo((GfxRect){ x, y, w, BT_FINO }, BT_FINO * 0.5f, sel, f, BT_PAGINA, ap);
        fcCristal(fcCqNivel(&cq[i]), (GfxRect){ x + 8.0f, y + 6.0f, 32.0f, 32.0f }, ap);
        fcTexto(TXT_CB_20B, q.nome, tinta, x + 50.0f, y + 10.0f, ap);
        fcTexto(TXT_CB_19M, s, tinta, x + 58.0f + wn, y + 11.0f, ap * 0.66f);
        bt_fim(ant); }
      x += w + 6.0f;
    }
    fcFino(x, y, "aj_circle-help", x + fcFinoW(i18n("Como conta")) <= FC_FIM ? i18n("Como conta") : NULL, fcFoco(219, aba == 3 && fcZona == FZ_PE && fcCol >= n), ap); }
}

// ---- folha da Ilha: Filtrar (CS-03, CF-08) e Como conta -----------------------
#define FC_PA_X (NV_TELA_W - ANC(48.0f) - FC_PA_W)
#define FC_PA_Y ANC(31.0f)
#define FC_PY   (FC_PA_Y - 31.0f)
#define FC_PA_W 740.0f
typedef struct { const char *rot; int val, cont; } FcOp;   // cont -1 = sem contagem
static int fcPaOps(const FdFicha *d, int linha, FcOp *o) {
  int n = 0, v[5], np, vis = 0, br = 0;
  switch (linha) {
    case 0: np = fcPapeisDa(d, v); for (int i = 0; i < np; i++) o[n++] = (FcOp){ i18n(i ? FC_PAP[v[i]].nome : "Todos"), FC_PAP[v[i]].papel, fcQuantos(d, FC_PAP[v[i]].fil) }; break;
    case 1: o[n++] = (FcOp){ i18n("Todos"), FM_T_TODOS, -1 }; o[n++] = (FcOp){ i18n("Filmes"), FM_T_FILME, -1 }; o[n++] = (FcOp){ i18n("Séries"), FM_T_SERIE, -1 }; break;
    case 2:
      for (int i = 0; i < d->n; i++) if (!d->c[i].ruido) { vis += d->st[i].estado == FM_VISTO; br += d->st[i].estado == FM_EM_BREVE; }
      o[n++] = (FcOp){ i18n("Todas"), FM_S_TODOS, -1 }; o[n++] = (FcOp){ i18n("Vistos"), FM_S_VISTOS, vis }; o[n++] = (FcOp){ i18n("A ver"), FM_S_NAO, -1 };
      if (br) o[n++] = (FcOp){ i18n("Em breve"), FM_S_BREVE, br };
      break;
    case 3: for (int i = 0; i < FM_O_N; i++) o[n++] = (FcOp){ i18n(FC_ORD[i]), i, -1 }; break;
    default: break;
  }
  return n;
}
static int *fcPaVal(int linha) { return linha == 0 ? &fcPaF.papel : linha == 1 ? &fcPaF.tipo : linha == 2 ? &fcPaF.status : &fcPaF.ordem; }
static int fcPaTotal(const FdFicha *d) {
  int v[FM_MAX], n = fm_filtrar(d->c, d->st, d->n, &fcPaF, v, FM_MAX), k = 0;
  for (int i = 0; i < n; i++) k += fcPaR || !d->c[v[i]].ruido;
  return k;
}
static int fcPaSel(int linha) { FcOp o[6]; int n = fcPaOps(fd_ficha(), linha, o); for (int i = 0; i < n; i++) if (o[i].val == *fcPaVal(linha)) return i; return 0; }
// Opcao da folha: a escolhida leva o check; em foco, branca, como tudo dentro da Ilha.
static float fcPaOpW(const FcOp *o, int sel) { char n[16]; snprintf(n, sizeof n, "%d", o->cont); return bt_larg(sel ? "aj_check" : NULL, o->rot, o->cont >= 0 ? n : NULL, BT_FINO); }
static float fcPaOp(const FcOp *o, float x, float y, int sel, float f, float a) {
  char n[16];
  snprintf(n, sizeof n, "%d", o->cont);
  return bt(x, y, BT_FINO, sel ? "aj_check" : NULL, o->rot, o->cont >= 0 ? n : NULL, (float)sel, NULL, f, BT_ILHA, a);
}
static float fcPaBotao(float x, float y, const char *rot, float f, float a) { return bt(x, y, BT_ACAO, NULL, rot, NULL, 0, NULL, f, BT_ILHA, a); }
// As linhas da folha chegam em cascata depois que a forma abriu (o mesmo de cbFoCasc).
static float fcPaT;
static float fcPaCasc(int i) {
  float t = fcPaT - 0.034f * (float)i;
  if (anim_politica_reduzida) return anim_clamp(fcPaT / 0.12f, 0, 1);
  return t <= 0.0f ? 0.0f : 1.0f - (1.0f + 15.0f * t) * expf(-15.0f * t);
}
static void fcFolha(const FdFicha *d, float a) {
  static const char dono;
  static const char *const ROT[4] = { "Papel", "Tipo", "Situação", "Ordem" };
  static const float YL[4] = { 119, 227, 335, 443 };
  static float sai;
  float k = anim_politica_reduzida ? 1.0f : fcPaE, H = fcPaUlt == 2 ? 500.0f : 744.0f, ai;
  GfxRect r = { anim_mistura(NV_TELA_W - ANC(REL_MARGEM_D) - REL_W, FC_PA_X, k), anim_mistura(ANC(REL_TOPO), FC_PA_Y, k), anim_mistura(REL_W, FC_PA_W, k), anim_mistura(REL_H, H, anim_politica_reduzida ? 1.0f : fcPaA) };
  GfxRecorteAnt cr;
  char b[96];
  if (fcPaE <= 0.0f) { fcPaT = sai = 0.0f; return; }
  sai = cbRampa(sai, fcPa ? 1.0f : 0.0f, fcDt, fcPa ? 60.0f : 80.0f);
  if (fcPaE > 0.45f) fcPaT += fcDt;
  a *= anim_politica_reduzida ? fcPaE : anim_clamp(fcPaE * 6.0f, 0, 1);
  // Atras ha cartazes e texto: a folha fecha mais que as da pagina do titulo.
  gfx_cor(r, anim_mistura(REL_H * 0.5f, 36.0f, k) / r.h, GFX_TOK_RGB(NV_C_HOME21_C_0B0D10), a * 0.72f);
  plrui_material(r, anim_mistura(REL_H * 0.5f, 36.0f, k), 1, a);
  ilha_relogio_nu(a);
  ai = a * sai * anim_clamp(fcPaT / 0.10f, 0, 1);
  if (ai <= 0.002f) return;
  cr = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
  if (fcPaUlt == 2) {
    int gen = pessoa_genero();
    const char *p[4] = { i18n("Vale o histórico do Nuvio, do Trakt e do Simkl."),
      i18n(gen == 1 ? "Série conta com todos os episódios em que ela aparece." : gen == 2 ? "Série conta com todos os episódios em que ele aparece." : "Série conta com todos os episódios em que a pessoa aparece."),
      i18n("Já vi conta depois das perguntas."), i18n("Participações e estreias futuras ficam fora.") };
    static const char *const IC[4] = { "aj_history", "aj_tv", "aj_check", "aj_calendar" };
    float y = FC_PA_Y + 96.0f;
    fcTexto(TXT_CB_32B, i18n("Como conta"), NV_C_GLASS_FG, FC_PA_X + 36.0f, 43.5f + FC_PY, ai);
    for (int i = 0; i < 4; i++) {
      float e = fcPaCasc(i), dy = 16.0f * (1.0f - e);
      fcIcone(IC[i], FC_PA_X + 36.0f, y + 3.0f + dy, 24.0f, NV_C_GLASS_FG_88, ai * e);
      y += fmaxf(30.0f, txt_bloco_corta_bruto(TXT_CB_22M, p[i], GFX_TOK_BYTES(NV_C_GLASS_FG), FC_PA_X + 78.0f, y + dy, 626.0f, 31.0f, ai * e * 0.92f, 2)) + 22.0f;
    }
    fcPaBotao(FC_PA_X + 24.0f, FC_PA_Y + H - 80.0f, i18n("Fechar"), 1.0f, ai * fcPaCasc(4));
    gfx_recorte_voltar(cr);
    return;
  }
  fcTexto(TXT_CB_32B, i18n("Filtrar"), NV_C_GLASS_FG, FC_PA_X + 36.0f, 43.5f + FC_PY, ai);
  for (int l = 0; l < 4; l++) {
    FcOp o[6];
    int n = fcPaOps(d, l, o);
    float x = FC_PA_X + 24.0f, w = 0, e = fcPaCasc(l), dy = 16.0f * (1.0f - e);
    fcTexto(TXT_CB_20M, i18n(ROT[l]), NV_C_GLASS_FG_66, FC_PA_X + 36.0f, YL[l] + FC_PY + dy, ai * e);
    for (int i = 0; i < n; i++) w += fcPaOpW(&o[i], o[i].val == *fcPaVal(l)) + 6.0f;
    if (w > 700.0f) for (int i = 0; i < n; i++) o[i].cont = -1;
    for (int i = 0; i < n; i++) x += fcPaOp(&o[i], x, YL[l] + FC_PY + 36.0f + dy, o[i].val == *fcPaVal(l), foco_vivo(&dono, l * 10 + i, fcPaL == l && fcPaC == i), ai * e) + 6.0f;
  }
  ai *= fcPaCasc(4);
  gfx_cor((GfxRect){ FC_PA_X + 36.0f, 549.0f + FC_PY, 668.0f, 1.0f }, 0, 1, 1, 1, 0.10f * ai);
  { int g = pessoa_genero(), nr = 0;
    float f = foco_vivo(&dono, 90, fcPaL == 4), on = foco_vivo(&dono, 91, fcPaR);
    for (int i = 0; i < d->n; i++) nr += d->c[i].ruido != 0;
    if (f > 0.004f) gfx_cor((GfxRect){ FC_PA_X + 12.0f, 560.0f + FC_PY, 716.0f, 84.0f }, 24.0f / 84.0f, 1, 1, 1, 0.12f * ai * f);
    fcTextoCorta(TXT_CB_24B, i18n(g == 1 ? "Participações como ela mesma" : g == 2 ? "Participações como ele mesmo" : "Participações e entrevistas"), NV_C_GLASS_FG, FC_PA_X + 36.0f, 573.0f + FC_PY, 580.0f, ai);
    snprintf(b, sizeof b, i18n(nr == 1 ? "%d título" : "%d títulos"), nr);
    fcTexto(TXT_CB_20M, b, NV_C_GLASS_FG_66, FC_PA_X + 36.0f, 605.0f + FC_PY, ai);
    gfx_cor((GfxRect){ FC_PA_X + 640.0f, 582.0f + FC_PY, 64.0f, 38.0f }, 0.5f, 1, 1, 1, 0.18f * ai * (1.0f - on));
    if (on > 0.004f) cbAcetinado((GfxRect){ FC_PA_X + 640.0f, 582.0f + FC_PY, 64.0f, 38.0f }, 19.0f, ai * on);
    gfx_cor((GfxRect){ FC_PA_X + 644.0f + 26.0f * on, 586.0f + FC_PY, 30.0f, 30.0f }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), ai); }
  { int t = fcPaTotal(d);
    float x = FC_PA_X + 24.0f;
    if (t == 1) snprintf(b, sizeof b, "%s", i18n("Ver 1 título")); else snprintf(b, sizeof b, i18n("Ver %d títulos"), t);
    x += fcPaBotao(x, 695.0f + FC_PY, b, foco_vivo(&dono, 92, fcPaL == 5 && fcPaC == 0), ai) + 12.0f;
    fcPaBotao(x, 695.0f + FC_PY, i18n("Limpar"), foco_vivo(&dono, 93, fcPaL == 5 && fcPaC == 1), ai); }
  gfx_recorte_voltar(cr);
}
static void fcFolhaAbrir(int qual) { fcPa = fcPaUlt = qual; fcPaF = filtro; fcPaR = ruido; fcPaL = 0; fcPaC = qual == 1 ? fcPaSel(0) : 0; }
static void fcFolhaTecla(const FdFicha *d, SDL_Keycode k, int ok) {
  FcOp o[6];
  int n;
  if (fcPa == 2) { if (ok) fcPa = 0; else fcBater(0); return; }
  if (k == SDLK_UP || k == SDLK_DOWN) {
    int l = fcPaL + (k == SDLK_DOWN ? 1 : -1);
    if (l < 0 || l > 5) { fcBater(0); return; }
    fcPaL = l; fcPaC = l < 4 ? fcPaSel(l) : 0;
    return;
  }
  n = fcPaL < 4 ? fcPaOps(d, fcPaL, o) : fcPaL == 5 ? 2 : 1;
  if (k == SDLK_LEFT || k == SDLK_RIGHT) {
    int c = fcPaC + (k == SDLK_RIGHT ? 1 : -1);
    if (c < 0 || c >= n) fcBater(k == SDLK_RIGHT ? 1 : -1); else fcPaC = c;
    return;
  }
  if (!ok) return;
  if (fcPaL < 4) *fcPaVal(fcPaL) = o[fcPaC].val;
  else if (fcPaL == 4) fcPaR = !fcPaR;
  else if (fcPaC == 1) { memset(&fcPaF, 0, sizeof fcPaF); fcPaR = 0; }
  else if (!fcPaTotal(d)) fcBater(0);
  else { filtro = fcPaF; ruido = fcPaR; fcParOn = 0; fcPa = 0; fcGradeNova(); fcZona = FZ_FILA; }
}

// ---- teclas -------------------------------------------------------------------
static void fcSegundaAcao(const FdFicha *d, int idx) {
  const FmCredito *c = &d->c[idx];
  int i;
  if (fcToca(idx)) { fcAbrir(idx, 0); return; }
  i = c->imdb[0] ? cat_indice_por_imdb(c->imdb) : -1;
  if (i >= 0) { const CatItem *ci = cat_item(i); salvos_definir(ci, !ci->naLista); cat_definir_na_lista(i, !ci->naLista); }
}
static void fcTeclaHistoria(const FdFicha *d, SDL_Keycode k, int ok) {
  int p = fcPosDe(fcAtual), dir = k == SDLK_RIGHT ? 1 : -1, lado = k == SDLK_LEFT || k == SDLK_RIGHT;
  int segunda = fcAtual >= 0 && (fcToca(fcAtual) || fcCat(&d->c[fcAtual]));
  switch (fcZona) {
    case FZ_FILTRO:
      if (k == SDLK_UP) fcZona = FZ_ABAS;
      else if (k == SDLK_DOWN || ok) fcZona = FZ_FILA;
      else if (lado) { int f = fcFil + dir; while (f > 0 && f < FH_N && !fcQuantos(d, f)) f += dir; if (f < 0 || f >= FH_N) fcBater(dir); else fcFiltrarHistoria(d, f); }
      break;
    case FZ_SEGUNDA:
      if (k == SDLK_UP) fcZona = FZ_FILTRO;
      else if (k == SDLK_DOWN || k == SDLK_LEFT) fcZona = FZ_FILA;
      else if (lado) fcBater(1);
      else if (ok) fcSegundaAcao(d, fcAtual);
      break;
    case FZ_REGUA:   // ← → vao de capitulo em capitulo
      if (k == SDLK_UP) fcZona = FZ_FILA;
      else if (k == SDLK_DOWN) fcBater(0);
      else if (lado && !fcCapPasso(d, dir)) fcBater(dir);
      break;
    default:
      if (k == SDLK_UP) fcZona = segunda ? FZ_SEGUNDA : FZ_FILTRO;
      else if (k == SDLK_DOWN) fcZona = FZ_REGUA;
      else if (lado) { if (p + dir >= 0 && p + dir < fcNo) fcTrocarTitulo(fcOrd[p + dir], dir); else fcBater(dir); }
      else if (ok && fcAtual >= 0) fcAbrir(fcAtual, fcToca(fcAtual));
  }
}
static void fcTeclaGrade(const FdFicha *d, SDL_Keycode k, int ok) {
  int dir = k == SDLK_RIGHT ? 1 : -1, lado = k == SDLK_LEFT || k == SDLK_RIGHT, v[5], n = fcPapeisDa(d, v), at = 0;
  for (int i = 0; i < n; i++) if (FC_PAP[v[i]].papel == filtro.papel) at = i;
  if (fcZona == FZ_FILTRO || fcZona == FZ_SEGUNDA) {
    if (k == SDLK_UP) fcZona = FZ_ABAS;
    else if (k == SDLK_DOWN) { if (ni) { fcZona = FZ_FILA; fcCol = 0; } else fcBater(0); }
    else if (fcZona == FZ_FILTRO) {
      if (ok) { if (ni) { fcZona = FZ_FILA; fcCol = 0; } }
      else if (fcParOn) { if (dir > 0) { fcParOn = 0; fcGradeNova(); } else fcBater(-1); }
      else if (at + dir < 0) fcBater(-1);
      else if (at + dir >= n) { fcZona = FZ_SEGUNDA; fcCol = 0; }
      else { filtro.papel = FC_PAP[v[at + dir]].papel; fcGradeNova(); }
    } else if (lado) {
      if (fcCol + dir > 1) fcBater(1); else if (fcCol + dir < 0) fcZona = FZ_FILTRO; else fcCol += dir;
    } else if (ok && fcCol == 0) { filtro.ordem = (filtro.ordem + 1) % FM_O_N; fcGradeNova(); }
    else if (ok) fcFolhaAbrir(1);
    return;
  }
  if (k == SDLK_UP) { if (fcCol >= FC_GR_COLS) fcCol -= FC_GR_COLS; else fcZona = FZ_FILTRO; }
  else if (k == SDLK_DOWN) {
    if (fcCol + FC_GR_COLS < ni) fcCol += FC_GR_COLS;
    else if ((fcCol / FC_GR_COLS + 1) * FC_GR_COLS < ni) fcCol = ni - 1;
    else fcBater(0);
  }
  else if (lado) { int c = fcCol % FC_GR_COLS + dir; if (c < 0 || c >= FC_GR_COLS || fcCol + dir >= ni) fcBater(dir); else fcCol += dir; }
  else if (ok && fcCol < ni) folha(indices[fcCol]);
}
static void fcTeclaSobre(const FdFicha *d, SDL_Keycode k, int ok) {
  int dir = k == SDLK_RIGHT ? 1 : -1, np = parceria_n();
  Parceiro p;
  (void)d;
  if (fcZona != FZ_PE) {
    if (k == SDLK_UP) fcZona = FZ_ABAS;
    else if (k == SDLK_DOWN) { if (np) { fcZona = FZ_PE; fcParFoco = 0; fcParPos = fcParPosV = 0; } else fcBater(0); }
    else if (k == SDLK_LEFT || k == SDLK_RIGHT) fcBater(dir);
    else if (ok) { camada = 5; bioPagina = 0; }
    return;
  }
  if (k == SDLK_UP) fcZona = FZ_FILA;
  else if (k == SDLK_DOWN) fcBater(0);
  else if (k == SDLK_LEFT || k == SDLK_RIGHT) { if (fcParFoco + dir < 0 || fcParFoco + dir >= np) fcBater(dir); else fcParFoco += dir; }
  else if (ok && parceria_ler(fcParFoco, &p)) {
    fcParF = p; memset(&filtro, 0, sizeof filtro); ruido = 0;
    fcTrocarAba(1); fcParOn = 1; fcCol = 0; fcZona = FZ_FILA; preparar();
  }
}
static void fcTeclaConquistas(const FdFicha *d, SDL_Keycode k, int ok) {
  static FcCq o;
  int dir = k == SDLK_RIGHT ? 1 : -1, lado = k == SDLK_LEFT || k == SDLK_RIGHT, idx;
  if (!fcCqLer(d, fcCqSel, &o) || !o.n) { if (k == SDLK_UP || fcZona != FZ_ABAS) fcZona = FZ_ABAS; return; }
  if (fcCqCol < 0 || fcCqCol >= o.n) fcCqCol = o.foco0;
  idx = o.idx[fcCqCol];
  if (fcZona == FZ_PE) {
    if (k == SDLK_UP) fcZona = FZ_FILA;
    else if (k == SDLK_DOWN) fcBater(0);
    else if (lado) {
      if (fcCol + dir < 0 || fcCol + dir > o.nCq) { fcBater(dir); return; }
      fcCol += dir;
      if (fcCol < o.nCq && fcCol != fcCqSel) { fcCqSel = fcCol; fcCqCol = -1; fcCqT = 0.0f; }
    } else if (ok) { if (fcCol >= o.nCq) fcFolhaAbrir(2); else fcZona = FZ_FILA; }
    return;
  }
  if (fcZona == FZ_SEGUNDA) {
    if (k == SDLK_UP || k == SDLK_LEFT) fcZona = FZ_FILA;
    else if (k == SDLK_DOWN) { fcZona = FZ_PE; fcCol = fcCqSel; }
    else if (lado) fcBater(1);
    else if (ok && d->st[idx].estado == FM_VISTO) fcAbrir(idx, 0);
    else if (ok) { int q[5], n; folha(idx); n = opcoes(q); for (int i = 0; i < n; i++) if (q[i] == 1) op = i; }
    return;
  }
  if (k == SDLK_UP) fcZona = FZ_ABAS;
  else if (k == SDLK_DOWN) fcZona = FZ_SEGUNDA;
  else if (lado) { if (fcCqCol + dir < 0 || fcCqCol + dir >= o.n) fcBater(dir); else fcCqCol += dir; }
  else if (ok) fcAbrir(idx, fcToca(idx));
}
static int fcEvento(const SDL_Event *e) {
  const FdFicha *d = fd_ficha();
  SDL_Keycode k;
  int ok, dir;
  if (e->type != SDL_KEYDOWN) return 0;
  if (conquistas_aviso_evento(e)) return 0;
  k = e->key.keysym.sym;
  if (nv_tecla_voltar(e)) { if (!e->key.repeat) { if (fcPa) fcPa = 0; else saindo = 1; } return 0; }
  ok = k == SDLK_RETURN || k == SDLK_KP_ENTER;
  if (ok && e->key.repeat) return 0;
  if (!d->pronto) return 0;
  dir = k == SDLK_RIGHT ? 1 : -1;
  if (ok) bt_ok(); else if (k == SDLK_LEFT || k == SDLK_RIGHT) bt_seta(dir); else if (k == SDLK_UP || k == SDLK_DOWN) bt_seta_v(k == SDLK_UP ? -1 : 1);
  preparar();
  if (fcPa) { fcFolhaTecla(d, k, ok); return 0; }
  // Seguir e Cacar continuam a linha das abas: → depois de Conquistas chega neles.
  if (fcZona == FZ_CAB) {
    if (k == SDLK_LEFT) { if (fcHdr > 0) fcHdr--; else fcZona = FZ_ABAS; }
    else if (k == SDLK_RIGHT) { if (fcHdr < 1) fcHdr++; else fcBater(1); }
    else if (k == SDLK_DOWN) fcZona = FZ_ABAS;
    else if (k == SDLK_UP) fcBater(0);
    else if (ok) { if (fcHdr == 0) fd_seguir(); else fcCacar(d); }
    return 0;
  }
  if (fcZona == FZ_ABAS) {
    if (k == SDLK_UP) { fcZona = FZ_CAB; fcHdr = 0; }
    else if (k == SDLK_LEFT || k == SDLK_RIGHT) {
      if (aba + dir < 0) fcBater(-1);
      else if (aba + dir > 3) { fcZona = FZ_CAB; fcHdr = 0; }
      else fcTrocarAba(aba + dir);
    } else if (k == SDLK_DOWN || ok) { fcZona = aba < 2 ? FZ_FILTRO : FZ_FILA; if (aba == 0 && ok) fcZona = FZ_FILA; }
    return 0;
  }
  if (aba == 0) fcTeclaHistoria(d, k, ok);
  else if (aba == 1) fcTeclaGrade(d, k, ok);
  else if (aba == 2) fcTeclaSobre(d, k, ok);
  else fcTeclaConquistas(d, k, ok);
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
static void fcFundoDe(const FdFicha *d, int qual, float a) {
  if (qual == 0) fcFundoHistoria(d, a);
  else if (qual == 2) fcFundoSobre(a);
  else if (qual == 3) fcFundoConquistas(d, a);
}
static void fcDesenhar(float a) {
  const FdFicha *d = fd_ficha();
  float dx = fcBorda.x;
  // O chao e a arte cobrem a pagina do titulo antes de o texto entrar: os dois
  // nomes nunca se leem um por cima do outro. Na volta, o contrario.
  float cont = anim_clamp((a - 0.5f) / 0.5f, 0.0f, 1.0f);
  a = anim_clamp(1.6f * a, 0.0f, 1.0f);
  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, GFX_TOK_RGB(FC_CHAO), a);
  if (d->pronto) {   // o fundo da aba que sai apaga antes de o da nova acender
    float sai = fcAbaAnt >= 0 && fcAbaAnt != aba ? 1.0f - fcRampa(fcAbaT, 0.0f, 0.16f) : 0.0f;
    if (sai > 0.002f) fcFundoDe(d, fcAbaAnt, a * anim_suave(sai));
    else fcFundoDe(d, aba, a * (fcAbaAnt >= 0 ? anim_suave(fcRampa(fcAbaT, 0.16f, 0.30f)) : 1.0f));
  }
  a = cont;
  fcBarra(a);
  if (!d->pronto) {
    t21_estado((GfxRect){ FC_M, 300.0f + FC_TY, FC_FIM - FC_M, 430.0f }, pessoa_falhou() ? T21_ERROR : T21_LOADING, "aj_user",
               i18n(pessoa_falhou() ? "Serviço indisponível" : "Carregando…"), NULL, NULL, tempo, a);
    return;
  }
  if (dx != 0.0f) gfx_transformar(0, 0, 1, dx, 0);
  // A aba que sai some da pose em que estava enquanto a nova entra em cascata.
  { float dur = anim_politica_reduzida ? NV_MOTION_FADE_REDUCED_MS / 1000.0f : 0.11f;
    if (fcAbaAnt >= 0 && fcAbaAnt != aba && fcAbaT < dur) { fcSaindo = 1; fcAba(d, fcAbaAnt, a * fcAbaDe * (1.0f - fcAbaT / dur)); fcSaindo = 0; } }
  fcAba(d, aba, a);
  if (dx != 0.0f) gfx_sem_transformar();
  fcFolha(d, a);
}
