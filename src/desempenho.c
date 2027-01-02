// Ver desempenho.h.
#include "desempenho.h"
#include "ajustes.h"
#include "gfx.h"
#include "nv_tokens.h"
#include "text.h"
#include "idioma.h"
#include "tex_cache.h"
#include "cacheboost.h"
#include "memlog.h"
#include "video.h"
#include <stdio.h>
#include <string.h>

#define DS_N 36   // 36 amostras de 3 s: os ultimos 1 min 48 s

static float piorSerie[DS_N];
static int   nSerie;
static float uFps, uPior, uTelaMb, uRss;
static long uLivre = -1;
static int   uJanks, uTela, uFila, uDesp, uDespTela, temAmostra, trailerTocando;
#ifdef DESEMPENHO_TESTE
static int formaFixa = -1;
void desempenho_teste_forma(int forma) { formaFixa = forma; }
#endif

void desempenho_amostra(float fps, float piorMs, int janks, int texTela, float texTelaMb,
                        int filaTex, int despejos, int despejosTela, float rssMb) {
  if (nSerie == DS_N) { memmove(piorSerie, piorSerie + 1, sizeof piorSerie - sizeof *piorSerie); nSerie--; }
  piorSerie[nSerie++] = piorMs;
  uFps = fps; uPior = piorMs; uJanks = janks; uTela = texTela; uTelaMb = texTelaMb;
  uFila = filaTex; uDesp = despejos; uDespTela = despejosTela; uRss = rssMb;
  uLivre = video_ativo() ? memlog_livre_mb() : -1;
  temAmostra = 1;
}

void desempenho_trailer(int tocando) { trailerTocando = tocando; }

int desempenho_forma(void) {
  int f = ajustes_medidor_desempenho();
#ifdef DESEMPENHO_TESTE
  if (formaFixa >= 0) f = formaFixa;
#endif
  if (!temAmostra || trailerTocando || f < DS_MINIMO || f > DS_GRANDE) return DS_DESLIGADO;
  return f;
}

// Prancha "Ilha · Medidor de desempenho" (dono, 01/01/2027): primeiro a palavra
// que responde se a interface esta fluida ou lenta, depois os numeros.
#define DS_VAO   14.0f     // o CT_VAO da ilha: hora | fio | conteudo
#define DS_PONTO 10.0f
#define DS_FRENTE (DS_VAO + 1.5f + DS_VAO)
#define DS_APAGADO GFX_TOK_A(NV_C_GLASS_FG_66)
#define DS_PIOR_MS 33.0f
static int lento(void) { return uFps < 45.0f; }
static TxtLinha dsT(TxtEstilo e, const char *s) { return txt_linha(e, s, GFX_TOK_BYTES(NV_C_GLASS_FG), 255); }
// As leituras de fluidez (fps, pior quadro, travamentos) ficam ambar na lenta.
static TxtLinha dsN(TxtEstilo e, const char *s) {
  return lento() ? txt_linha(e, s, GFX_TOK_BYTES(NV_C_PRESSURE_WARN), 255) : dsT(e, s);
}
static void memoria(char *s, size_t n) {
  if (uLivre >= 0 && video_ativo())
    snprintf(s, n, i18n("%.0f MB · %ld livre"), uRss, uLivre);
  else snprintf(s, n, "%.0f MB", uRss);
}
static void fps(char *s, size_t n) { snprintf(s, n, "%.0f", uFps); }
static void pior(char *s, size_t n) { snprintf(s, n, "%.0f ms", uPior); }
static const char *travou(void) { return uJanks == 1 ? i18n("travamento") : i18n("travamentos"); }

// A VAGA DE UM NUMERO: todo algarismo vale o mais largo, e menos de dois valem
// dois. De uma amostra para a outra o trecho (e a ilha) nao danca de largura.
static float vaga(TxtEstilo e, const char *s) {
  char b[96];
  size_t n = 0, dig = 0;
  for (const char *c = s; *c; c++) if (*c >= '0' && *c <= '9') dig++;
  if (dig == 1) b[n++] = '8';
  for (; *s && n + 1 < sizeof b; s++) b[n++] = *s >= '0' && *s <= '9' ? '8' : *s;
  b[n] = 0;
  return (float)txt_largura(e, b);
}

// --- uma linha de trechos ----------------------------------------------------------
#define DS_TRECHOS 8
typedef struct { TxtLinha l[DS_TRECHOS]; float x[DS_TRECHOS], a[DS_TRECHOS], w; int n; } Linha;
// Soma um trecho depois de `vao`; com `vg` maior que o texto ele encosta a direita
// da vaga (o numero fica junto da unidade).
static void por(Linha *L, TxtLinha l, float vao, float vg, float a) {
  float w = vg > (float)l.w ? vg : (float)l.w;
  if (L->n >= DS_TRECHOS) return;
  if (L->n) L->w += vao;
  L->l[L->n] = l; L->a[L->n] = a; L->x[L->n] = L->w + w - (float)l.w;
  L->w += w; L->n++;
}
// O nome antes do numero: ele encosta no nome e a folga da vaga fica depois.
static void porJunto(Linha *L, TxtLinha l, float vao, float vg, float a) {
  float ini = L->w + (L->n ? vao : 0.0f);
  por(L, l, vao, vg, a);
  L->x[L->n - 1] = ini;
}
// Trechos de corpos diferentes dividem a linha de base, nao o meio.
static void desenhar(const Linha *L, float x, float yc, float a) {
  float h = 0.0f;
  for (int i = 0; i < L->n; i++) if ((float)L->l[i].h > h) h = (float)L->l[i].h;
  for (int i = 0; i < L->n; i++)
    txt_desenhar_alpha(L->l[i], x + L->x[i], yc + h * 0.28f - (float)L->l[i].h * 0.78f, a * L->a[i]);
}

// --- a linha da hora ---------------------------------------------------------------
static void palavra(Linha *L, const char *ok, const char *ruim) {
  // A vaga e a da palavra mais larga: mudar de estado nao mexe na ilha.
  float a = (float)txt_largura(TXT_PAPEL_LABEL, ok), b = (float)txt_largura(TXT_PAPEL_LABEL, ruim);
  por(L, dsT(TXT_PAPEL_LABEL, lento() ? ruim : ok), 0.0f, 0.0f, 1.0f);
  L->w = a > b ? a : b;
}
static float montar(int forma, Linha *L) {
  char s[96];
  memset(L, 0, sizeof *L);
  if (forma == DS_MINIMO) palavra(L, i18n("Fluida"), i18n("Lenta"));
  else palavra(L, i18n("Interface fluida"), i18n("Interface lenta"));
  if (forma != DS_GRANDE) {
    fps(s, sizeof s);
    por(L, dsN(TXT_PAPEL_LABEL, s), 12.0f, vaga(TXT_PAPEL_LABEL, s), 1.0f);
    // Sem a palavra "Interface" por perto, "UI" separa este numero do fps do video.
    por(L, dsT(TXT_PAPEL_CAPTION, forma == DS_MINIMO ? "UI fps" : "fps"), 5.0f, 0.0f, DS_APAGADO);
  }
  if (forma == DS_MINIMO) {
    por(L, dsT(TXT_PAPEL_CAPTION, i18n("pior")), 16.0f, 0.0f, DS_APAGADO);
    pior(s, sizeof s);
    porJunto(L, dsN(TXT_PAPEL_CAPTION_STRONG, s), 5.0f, vaga(TXT_PAPEL_CAPTION_STRONG, s), 1.0f);
    memoria(s, sizeof s);
    porJunto(L, dsT(TXT_PAPEL_CAPTION, s), 14.0f, vaga(TXT_PAPEL_CAPTION, s), DS_APAGADO);
  }
  return DS_FRENTE + DS_PONTO + 10.0f + L->w;
}

float desempenho_linha_w(int forma) {
  Linha L;
  if (forma <= DS_DESLIGADO || !temAmostra) return 0.0f;
  return montar(forma, &L);
}

static void trecho(const Linha *L, float x, float yc, float a) {
  GfxRect p = { x, yc - DS_PONTO * 0.5f, DS_PONTO, DS_PONTO };
  if (lento()) gfx_cor(p, 0.5f, GFX_TOK_RGB(NV_C_PRESSURE_WARN), a);
  else gfx_cor(p, 0.5f, GFX_TOK_RGB(NV_C_PRESSURE_OK), a);
  desenhar(L, x + DS_PONTO + 10.0f, yc, a);
}

void desempenho_linha(int forma, float x, float yc, float a) {
  Linha L;
  if (forma <= DS_DESLIGADO || !temAmostra || a < 0.01f) return;
  montar(forma, &L);
  x += DS_VAO;
  // O fio entre a hora e o medidor: o mesmo do cartao ao lado do relogio.
  gfx_cor((GfxRect){ x, yc - 13.0f, 1.5f, 26.0f }, 0.0f, 1.0f, 1.0f, 1.0f, 0.22f * a);
  trecho(&L, x + 1.5f + DS_VAO, yc, a);
}

void desempenho_linha_tv(int forma, float esq, float fim, float yc, float a) {
  Linha L;
  float x;
  if (forma <= DS_DESLIGADO || !temAmostra || a < 0.01f) return;
  x = fim - montar(forma, &L);
  // Com corpo embaixo a leitura alinha com ele; o fio antes da hora fica.
  if (forma != DS_MINIMO && esq < x) x = esq;
  gfx_cor((GfxRect){ fim - DS_VAO - 1.0f, yc - 9.0f, 1.0f, 18.0f }, 0.0f,   // o fio da capsula (REL_FIO)
          GFX_TOK_RGB(NV_C_GLASS_SEG_ON), GFX_TOK_A(NV_C_GLASS_SEG_ON) * a);
  trecho(&L, x, yc, a);
}

// --- Menor: a segunda linha --------------------------------------------------------
#define MN_PAD 28.0f
#define MN_H   38.0f
#define MN_VAO 24.0f
#define MN_GRUPOS 4
// "%d texturas" partido em volta do numero: cada idioma poe o numero no seu lugar.
static void frase(Linha *L, const char *f, int v) {
  const char *m = strstr(f, "%d");
  char antes[64], n[16], depois[64];
  snprintf(n, sizeof n, "%d", v);
  if (!m) { por(L, dsT(TXT_PAPEL_CAPTION, f), 0.0f, 0.0f, DS_APAGADO); return; }
  int k = (int)(m - f);
  while (k > 0 && f[k - 1] == ' ') k--;
  snprintf(antes, sizeof antes, "%.*s", k, f);
  for (m += 2; *m == ' '; m++) ;
  snprintf(depois, sizeof depois, "%s", m);
  if (antes[0]) por(L, dsT(TXT_PAPEL_CAPTION, antes), 0.0f, 0.0f, DS_APAGADO);
  por(L, dsT(TXT_PAPEL_CAPTION_STRONG, n), 5.0f, vaga(TXT_PAPEL_CAPTION_STRONG, n), 1.0f);
  if (depois[0]) por(L, dsT(TXT_PAPEL_CAPTION, depois), 5.0f, 0.0f, DS_APAGADO);
}
static float linhaMenor(Linha g[MN_GRUPOS]) {
  char s[96];
  float w = 0.0f;
  memset(g, 0, MN_GRUPOS * sizeof *g);
  por(&g[0], dsT(TXT_PAPEL_CAPTION, i18n("pior")), 0.0f, 0.0f, DS_APAGADO);
  pior(s, sizeof s);
  porJunto(&g[0], dsN(TXT_PAPEL_CAPTION_STRONG, s), 5.0f, vaga(TXT_PAPEL_CAPTION_STRONG, s), 1.0f);
  snprintf(s, sizeof s, "%d", uJanks);
  por(&g[1], dsN(TXT_PAPEL_CAPTION_STRONG, s), 0.0f, vaga(TXT_PAPEL_CAPTION_STRONG, s), 1.0f);
  por(&g[1], dsT(TXT_PAPEL_CAPTION, travou()), 5.0f, (float)txt_largura(TXT_PAPEL_CAPTION, i18n("travamentos")), DS_APAGADO);
  if (g[1].n == 2) g[1].x[1] = g[1].x[0] + (float)g[1].l[0].w + 5.0f;   // a palavra encosta no numero
  memoria(s, sizeof s);
  porJunto(&g[2], dsT(TXT_PAPEL_CAPTION_STRONG, s), 0.0f, vaga(TXT_PAPEL_CAPTION_STRONG, s), 1.0f);
  frase(&g[3], i18n("%d texturas"), uTela);
  for (int i = 0; i < MN_GRUPOS; i++) w += g[i].w;
  return w;
}

// --- Grande: o painel ---------------------------------------------------------------
#define GR_W     520.0f
#define GR_PAD   28.0f
#define GR_TOPO  (1 + 19 + 76)
#define GR_GRAF  90.0f
#define GR_EIXO  36.0f
#define GR_DADO  64.0f
#define GR_LINHA 44.0f
// F07: one more line ("Cache de seek") where the player has the cache.
#define GR_H (GR_TOPO + GR_GRAF + GR_EIXO + 2 * GR_DADO + (cacheboost_suportado() ? GR_LINHA : 0) + GR_LINHA + 1 + 8 + 24)
static void fio(float x, float y, float w, float a) {
  gfx_cor((GfxRect){ x, y, w, 1 }, 0, GFX_TOK_RGB(NV_C_GLASS_SEG), GFX_TOK_A(NV_C_GLASS_SEG) * a);
}
// O numero grande com o nome embaixo, encostado em `dir`. Devolve a largura.
static float destaque(const char *v, const char *nome, float dir, float y, float a) {
  TxtLinha lv = dsN(TXT_PAPEL_SECTION, v), ln = dsT(TXT_PAPEL_CAPTION, nome);
  txt_desenhar_alpha(lv, dir - (float)lv.w, y + 20.0f - (float)lv.h * 0.5f, a);
  txt_desenhar_alpha(ln, dir - (float)ln.w, y + 45.0f - (float)ln.h * 0.5f, DS_APAGADO * a);
  { float w = vaga(TXT_PAPEL_SECTION, v);
    return w > (float)ln.w ? w : (float)ln.w; }
}
// Um dado do painel: o nome em cima, o valor e o detalhe embaixo.
static void dado(const char *nome, const char *v, const char *detalhe, float x, float y, float w, float a) {
  TxtLinha ln = txt_linha_corta(TXT_PAPEL_CAPTION, nome, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, w);
  Linha L;
  memset(&L, 0, sizeof L);
  por(&L, dsT(TXT_PAPEL_LABEL_S, v), 0.0f, 0.0f, 1.0f);
  if (detalhe) por(&L, dsT(TXT_PAPEL_CAPTION, detalhe), 8.0f, 0.0f, DS_APAGADO);
  txt_desenhar_alpha(ln, x, y + 21.0f - (float)ln.h * 0.5f, DS_APAGADO * a);
  desenhar(&L, x, y + 43.0f, a);
}
static float cache(const char *nome, const char *v, float x, float y, float w, float a) {
  TxtLinha ln = dsT(TXT_PAPEL_CAPTION, nome), lv = dsT(TXT_PAPEL_CAPTION_STRONG, v);
  fio(x, y, w, a);
  txt_desenhar_alpha(ln, x, y + 23.0f - (float)ln.h * 0.5f, DS_APAGADO * a);
  txt_desenhar_alpha(lv, x + w - (float)lv.w, y + 23.0f - (float)lv.h * 0.5f, a);
  return GR_LINHA;
}
static void grafico(float x, float y, float cw, float a) {
  float gx = x + 10, gy = y + 10, gw = cw - 20, gh = 74, pw = gw / DS_N, ly = gy + gh * (1 - DS_PIOR_MS / 70.0f);
  TxtLinha l = dsT(TXT_PAPEL_MIN, "33 ms");
  gfx_cor((GfxRect){ x, y, cw, GR_GRAF }, 12.0f / GR_GRAF, 0, 0, 0, 0.18f * a);
  for (int i = 0; i < nSerie; i++) {
    float vv = piorSerie[i] / 70.0f, hh, bx = gx + gw - (nSerie - i) * pw;
    int agora = i == nSerie - 1;   // a leitura de agora acende inteira
    if (vv > 1) vv = 1;
    hh = gh * vv; if (hh < 3) hh = 3;
    GfxRect b = { bx, gy + gh - hh, pw - 2, hh };
    if (piorSerie[i] > DS_PIOR_MS) gfx_cor(b, 0, GFX_TOK_RGB(NV_C_PRESSURE_WARN), (agora ? 1.0f : 0.6f) * a);
    else gfx_cor(b, 0, GFX_TOK_RGB(NV_C_GLASS_FG), (agora ? 1.0f : GFX_TOK_A(NV_C_GLASS_FG_32)) * a);
  }
  for (float dx = 0; dx < gw; dx += 10)
    gfx_cor((GfxRect){ gx + dx, ly, 4, 1 }, 0, GFX_TOK_RGB(NV_C_GLASS_FG), GFX_TOK_A(NV_C_GLASS_FG_38) * a);
  txt_desenhar_alpha(l, gx + 4, ly - 6 - (float)l.h, DS_APAGADO * a);
}

static void painel(GfxRect r, float a) {
  float x = r.x + GR_PAD, cw = r.w - 2 * GR_PAD, y = r.y, col = (cw - 24.0f) * 0.5f, x2 = x + col + 24.0f;
  char v[96], d[64];
  int itens, pend, quentes;
  long bytes, bytesQ, teto = tex_orcamento_bytes();
  tex_estatisticas(&itens, &pend, &bytes, &quentes, &bytesQ);
  // Fio sob a linha da hora: o cabecalho da ilha crescida (plrilha faz igual).
  fio(r.x, r.y, r.w, a);
  y += 20;
  { Linha L;
    memset(&L, 0, sizeof L);
    fps(v, sizeof v);
    por(&L, dsN(TXT_PAPEL_HERO, v), 0.0f, 0.0f, 1.0f);
    por(&L, dsT(TXT_PAPEL_BODY_L, "fps"), 8.0f, 0.0f, DS_APAGADO);
    desenhar(&L, x, y + 31.0f, a);
    snprintf(v, sizeof v, "%d", uJanks);
    float w = destaque(v, travou(), x + cw, y, a);
    pior(v, sizeof v);
    destaque(v, i18n("pior quadro"), x + cw - w - 28.0f, y, a); }
  y = r.y + GR_TOPO;
  grafico(x, y, cw, a);
  y += GR_GRAF;
  { int seg = nSerie * 3;
    if (seg < 60) snprintf(d, sizeof d, i18n("há %d s"), seg);
    else snprintf(d, sizeof d, i18n("há %d min"), (seg + 30) / 60);
    TxtLinha la = dsT(TXT_AJ_MINI14, d), lm = dsT(TXT_AJ_MINI14, i18n("pior quadro a cada 3 s")), lb = dsT(TXT_AJ_MINI14, i18n("agora"));
    float yc = y + 15.0f;
    txt_desenhar_alpha(la, x, yc - (float)la.h * 0.5f, DS_APAGADO * a);
    txt_desenhar_alpha(lm, x + (cw - (float)lm.w) * 0.5f, yc - (float)lm.h * 0.5f, DS_APAGADO * a);
    txt_desenhar_alpha(lb, x + cw - (float)lb.w, yc - (float)lb.h * 0.5f, DS_APAGADO * a); }
  y += GR_EIXO;
  fio(x, y, cw, a);
  memoria(v, sizeof v);
  dado(i18n("Memória do app"), v, NULL, x, y, col, a);
  snprintf(v, sizeof v, "%d", uTela); snprintf(d, sizeof d, "%.0f MB", uTelaMb);
  dado(i18n("Texturas na tela"), v, d, x2, y, col, a);
  y += GR_DADO;
  fio(x, y, cw, a);
  snprintf(v, sizeof v, "%d", uFila);
  dado(i18n("Fila de texturas"), v, NULL, x, y, col, a);
  snprintf(v, sizeof v, "%d", uDesp); snprintf(d, sizeof d, i18n("%d da tela"), uDespTela);
  dado(i18n("Texturas descartadas"), v, d, x2, y, col, a);
  y += GR_DADO;
  // F07: what the player's seek cache holds now / its effective limit, or why
  // it is off. Reported by the backend every 2 s; free to read here.
  if (cacheboost_suportado()) {
    cacheboost_cache_texto(d, sizeof d);
    y += cache(i18n("Cache de seek"), i18n(d), x, y, cw, a);
  }
  snprintf(v, sizeof v, "%ld / %ld MB", bytes >> 20, teto >> 20);
  y += cache(i18n("Cache de imagens"), v, x, y, cw, a) + 1;
  // Cheio nao e bom nem ruim: a barra e neutra, a cor fica para a fluidez.
  { float fr = teto > 0 ? (float)bytes / (float)teto : 0;
    if (fr > 1) fr = 1;
    gfx_cor((GfxRect){ x, y, cw, 8 }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_SEG_ON), GFX_TOK_A(NV_C_GLASS_SEG_ON) * a);
    if (fr > 0.005f) gfx_cor((GfxRect){ x, y, cw * fr < 8 ? 8 : cw * fr, 8 }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG_66), DS_APAGADO * a); }
}

void desempenho_corpo_tam(int forma, float *w, float *h) {
  float cw = 0.0f, ch = 0.0f;
  if (temAmostra && forma == DS_MENOR) {
    Linha g[MN_GRUPOS];
    cw = linhaMenor(g) + (MN_GRUPOS - 1) * MN_VAO + 2 * MN_PAD; ch = MN_H;
  } else if (temAmostra && forma == DS_GRANDE) { cw = GR_W; ch = GR_H; }
  if (w) *w = cw;
  if (h) *h = ch;
}

void desempenho_corpo(int forma, GfxRect r, float a) {
  if (!temAmostra || a < 0.01f) return;
  if (forma == DS_MENOR) {
    // Os quatro grupos vao de ponta a ponta, na margem da palavra de cima.
    Linha g[MN_GRUPOS];
    float vao = (r.w - 2 * MN_PAD - linhaMenor(g)) / (MN_GRUPOS - 1), x = r.x + MN_PAD;
    for (int i = 0; i < MN_GRUPOS; i++) { desenhar(&g[i], x, r.y + 12.0f, a); x += g[i].w + vao; }
  } else if (forma == DS_GRANDE) painel(r, a);
}

#ifdef DESEMPENHO_TESTE
void desempenho_teste_serie(const float *pior, int n) { int i; nSerie = 0; for (i = 0; i < n && i < DS_N; i++) piorSerie[nSerie++] = pior[i]; }
#endif
