// AS PREVIAS DO INSPETOR (Fluxo 08, pranchas 2.1 · 001 a 103 e o nivel 1 do atlas).
//
// Cada previa e desenhada UMA vez, em coordenadas da prancha (840 x 408 nas
// paginas, 840 x 460 no nivel 1), dentro de uma miniatura (GfxMini). Por quadro
// sobra um retangulo com a textura e o que se move: as linhas de progresso, a
// onda de audio e o cartaz que cresce (nuvio-f08-preview.glsl, laco de 7 s).
// Com movimento reduzido so o retangulo. A miniatura e refeita quando muda a
// pagina, o valor, o idioma ou enquanto uma arte ainda carrega.
#include "ajustes_tri_dados.inc"

// As cores das pranchas 2.1 que nao tem token: ficam aqui, num lugar so.
#define PC_TX     245, 247, 251   // titulos e valores
#define PC_MUDO   179, 191, 210   // legenda, valor em repouso, rotulo do fato
#define PC_DESC   223, 226, 235   // descricao
#define PC_MENTA  129, 235, 196   // o que esta ativo dentro da previa
#define PC_ESCURO  19,  24,  34   // tinta sobre branco
#define PV_W      840.0f
#define PV_H21    408.0f
#define PV_HN1    460.0f
#define PV_HP     525.0f    // a peca da rodada 2: 320 x 200

typedef struct {
  int pg;                 // prancha 2.1 (1 a 103), 0 = nivel 1 do atlas
  int tipo;               // PV_*
  int op, fora;           // opcao em foco; fora = nao e a que a prancha mostra em foco
  int liga;               // -1 nao e interruptor; 0 desligado; 1 ligado
  char val[96], rot[128];
  float H;
  int acab, forma;        // PV_CARTOES
  short peca, menu, opFoco;   // rodada 2: indice da peca + 1 (0 = nao e peca), o menu dela e a funcao contornada
} PvEst;

// O que se move por cima da miniatura (anotado durante a pintura).
enum { PV_VIVO_MAX = 14 };
typedef struct { GfxRect r; unsigned char cor[3]; } PvLinhaViva;
enum { PV_CONT_MAX = 6 };
typedef struct { GfxRect r; float raio; } PvContorno;
typedef struct {
  GfxMini mini;
  unsigned chave;
  int pronta, faltas, onda, zoom, nLin, tipo;
  float idade;            // segundos desde a ultima pintura com arte faltando
  float oy, H;
  PvLinhaViva lin[PV_VIVO_MAX];
  int nCont, peca;        // o contorno da funcao em foco, por cima da miniatura
  PvContorno cont[PV_CONT_MAX];
} PvCena;
static PvCena pvCena[2];
static PvCena *pvAlvo;      // a cena em pintura
static const PvEst *pvE;    // e o estado dela
static float pvOy;          // deslocamento vertical do conteudo (460 usa a arte de 408 no meio)
static int pvCurto(void) { return pvE->H < PV_H21; }
static float pvRelogio;     // o relogio do laco de 7 s
static float pvEsc = 1;     // escala com que pvMostrar desenha a cena
static GfxMini pvGota;      // a marca do Sense de 26, para a lista
static int pvSemSelo;       // vitrine da raiz: sem o selo "Prévia"
static void pvIcSense(float x, float y, float lado, float a);

static void pvCor3(GfxRect r, float raioPx, int cr, int cg, int cb, float a) {
  gfx_cor(r, r.h > 0 ? raioPx / r.h : 0, cr / 255.0f, cg / 255.0f, cb / 255.0f, a);
}
#define pvCor(r, raio, c, a) pvCor3((r), (raio), c, (a))
static float pvT3(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float maxW, float a) {
  TxtLinha t;
  if (!s || !s[0] || a <= 0.003f) return 0;
  t = maxW > 0 ? txt_linha_corta(e, s, r, g, b, 255, maxW) : txt_linha(e, s, r, g, b, 255);
  txt_desenhar_alpha(t, x, y, a);
  return t.w;
}
static void pvC3(TxtEstilo e, const char *s, int r, int g, int b, float cx, float y, float maxW, float a) {
  TxtLinha t;
  if (!s || !s[0] || a <= 0.003f) return;
  t = maxW > 0 ? txt_linha_corta(e, s, r, g, b, 255, maxW) : txt_linha(e, s, r, g, b, 255);
  txt_desenhar_alpha(t, cx - t.w * 0.5f, y, a);
}
#define pvT(e, s, c, x, y, w, a)  pvT3((e), (s), c, (x), (y), (w), (a))
#define pvC(e, s, c, cx, y, w, a) pvC3((e), (s), c, (cx), (y), (w), (a))
static void pvD3(TxtEstilo e, const char *s, int r, int g, int b, float xd, float y, float maxW, float a) {
  TxtLinha t;
  if (!s || !s[0]) return;
  t = maxW > 0 ? txt_linha_corta(e, s, r, g, b, 255, maxW) : txt_linha(e, s, r, g, b, 255);
  txt_desenhar_alpha(t, xd - t.w, y, a);
}
#define pvD(e, s, c, xd, y, w, a) pvD3((e), (s), c, (xd), (y), (w), (a))
static void pvIc(const char *nome, float x, float y, float lado, int r, int g, int b, float a) {
  char n[64];
  snprintf(n, sizeof n, "aj_%s", nome);
  if (strcmp(n, "aj_smartphone")) {   // o icone que ainda decodifica conta como arte faltando
    char rel[80], cam[1100];
    GLuint t;
    snprintf(rel, sizeof rel, "icones/%s.png", n);
    gfx_arte_caminho(rel, cam, sizeof cam);
    t = tex_obter_larg(cam, lado);
    if (!t) { if (!tex_falhou(cam)) ajCenaFaltas++; return; }
    // Direto, sem o acendimento de gfx_icone: a cena e assada uma vez e guardaria o meio dele.
    gfx_tex_aspect_atual = 0;
    gfx_rect((GfxRect){ x, y, lado, lado }, t, GFX_MARCA, 0, 0, 0, 0, r / 255.0f, g / 255.0f, b / 255.0f, a);
    return;
  }
  gfx_icone((GfxRect){ x, y, lado, lado }, n, r / 255.0f, g / 255.0f, b / 255.0f, a);
}
#define pvIcone(n, x, y, l, c, a) pvIc((n), (x), (y), (l), c, (a))

// "Interestelar|Fontes": cada pedaco traduzido, unidos pelo ponto medio; "^"
// une so com o espaco largo.
// %s o valor atual, %F a fonte da legenda, %C a conta, %P o perfil.
static const char *pvTexto(const char *s, char *b, size_t n) {
  size_t u = 0;
  int largo = 0;
  b[0] = 0;
  while (s && *s && u + 1 < n) {
    const char *f = strpbrk(s, "|^");
    size_t l = f ? (size_t)(f - s) : strlen(s);
    char p[200];
    const char *t, *m;
    if (l >= sizeof p) l = sizeof p - 1;
    memcpy(p, s, l); p[l] = 0;
    t = i18n(p);
    if (u) u += (size_t)snprintf(b + u, n - u, "%s", largo ? "   " : "   ·   ");
    largo = f && *f == '^';
    if (u >= n) break;
    m = strchr(t, '%');
    if (m && (m[1] == 's' || m[1] == 'F' || m[1] == 'C' || m[1] == 'P')) {
      char nome[128];
      nome[0] = 0;
      if (m[1] == 's') snprintf(nome, sizeof nome, "%s", pvE ? pvE->val : "");
      else if (m[1] == 'F') uxValorTexto(AJ_LEG1_FONTE, uxValorAtual(AJ_LEG1_FONTE), nome, sizeof nome);
      else if (m[1] == 'C') snprintf(nome, sizeof nome, "%s", iptvAlvo.nome[0] ? iptvAlvo.nome : ajIptvNome(iptv_conta_indice()));
      else { const ContaPerfil *pf = perfis_item_ativo(); snprintf(nome, sizeof nome, "%s", pf && pf->nome[0] ? pf->nome : "Marina"); }
      u += (size_t)snprintf(b + u, n - u, "%.*s%s%s", (int)(m - t), t, nome, m + 2);
    } else u += (size_t)snprintf(b + u, n - u, "%s", t);
    s = f ? f + 1 : NULL;
  }
  return b;
}
static const char *pvPath(const char *arq, char *b, size_t n) {
  char rel[96];
  snprintf(rel, sizeof rel, "guia20/%s.jpg", arq);
  gfx_arte_caminho(rel, b, (unsigned)n);
  return b;
}
static void pvImg(const char *arq, GfxRect r, float raio, float a) {
  char p[1100];
  ajImg(pvPath(arq, p, sizeof p), r, raio, a);
}
// Um recorte da arte: `full` e onde a arte inteira cairia, `r` a janela com
// cantos de raioPx (o canto sai em faixas de 1 px: so existe na pintura).
static float pvJanelaA = 1;
static void pvImgJanela(const char *arq, GfxRect full, GfxRect r, float raio) {
  char p[1100];
  int i, n = (int)(raio + 0.5f);
  GfxRecorteAnt ra = gfx_recorte_dentro(r.x, r.y + raio, r.w, r.h - 2 * raio);
  pvPath(arq, p, sizeof p);
  ajImg(p, full, 0, pvJanelaA);
  gfx_recorte_voltar(ra);
  for (i = 0; i < n; i++) {
    float d = raio - (i + 0.5f), in = raio - sqrtf(fmaxf(0, raio * raio - d * d));
    ra = gfx_recorte_dentro(r.x + in, r.y + i, r.w - 2 * in, 1);
    ajImg(p, full, 0, pvJanelaA);
    gfx_recorte_voltar(ra);
    ra = gfx_recorte_dentro(r.x + in, r.y + r.h - 1 - i, r.w - 2 * in, 1);
    ajImg(p, full, 0, pvJanelaA);
    gfx_recorte_voltar(ra);
  }
}
// A arte desfocada: a mesma janela somada em 16 posicoes de uma espiral. So
// roda quando a previa e assada; na tela ela e uma textura pronta.
static void pvImgFosca(const char *arq, GfxRect full, GfxRect r, float raio, float alcance) {
  int i;
  for (i = 0; i < 16; i++) {
    float g = 2.39996f * i, d = alcance * sqrtf((i + 0.5f) / 16.0f);
    pvJanelaA = 1.0f / (i + 1);
    pvImgJanela(arq, (GfxRect){ full.x + cosf(g) * d, full.y + sinf(g) * d, full.w, full.h }, r, raio);
  }
  pvJanelaA = 1;
}
#define PV_HEX(r, g, b, a) (((unsigned)(r) << 24) | ((unsigned)(g) << 16) | ((unsigned)(b) << 8) | (unsigned)((a) * 255.0f + 0.5f))
static void pvVert(GfxRect r, unsigned c0, unsigned c1) {
  gfx_degrade(r, 0, 0, 2, (const float[2]){ 0, 1 }, (const unsigned[2]){ c0, c1 });
}
static void pvVeu(float a0, float am, float pm, float a1) {
  GfxRect r = { 0, 0, PV_W, pvE->H };
  gfx_degrade(r, 0, 0, 3, (const float[3]){ 0, pm, 1 },
              (const unsigned[3]){ PV_HEX(9, 13, 25, a0), PV_HEX(9, 13, 25, am), PV_HEX(9, 13, 25, a1) });
}
// O degrade do Pencil com giro (graus, anti-horario; 180 = de cima para baixo),
// em faixas verticais: cada coluna tem o proprio par de cores exato.
static unsigned pvMix(unsigned a, unsigned b, float t) {
  unsigned r = 0;
  int k;
  t = t < 0 ? 0 : t > 1 ? 1 : t;
  for (k = 0; k < 32; k += 8) {
    float v = ((a >> k) & 255) + (((int)((b >> k) & 255)) - (int)((a >> k) & 255)) * t;
    r |= ((unsigned)(v + 0.5f) & 255u) << k;
  }
  return r;
}
static unsigned pvStop(int n, const float *pos, const unsigned *cor, float t) {
  int i;
  if (t <= pos[0]) return cor[0];
  for (i = 1; i < n; i++) if (t <= pos[i]) return pvMix(cor[i - 1], cor[i], (t - pos[i - 1]) / (pos[i] - pos[i - 1] + 1e-6f));
  return cor[n - 1];
}
// Uma coluna do degrade, com o canto arredondado: nas colunas do arco (1 px) a
// altura fracionaria vira uma linha com a cobertura dela, sem degrau.
static void pvGradColuna(GfxRect r, float raio, float x0, float x1, float tx, float ty, float t0, int n, const float *pos, const unsigned *cor) {
  float xm = (x0 + x1) * 0.5f, in = 0, d = 0, cheio, p[5]; unsigned c[5]; int k;
  if (raio > 0) {
    if (xm < raio) d = raio - xm; else if (xm > r.w - raio) d = raio - (r.w - xm);
    if (d > 0) in = raio - sqrtf(fmaxf(0, raio * raio - d * d));
  }
  cheio = ceilf(in);
  for (k = 0; k < 5; k++) {
    float y = cheio + (r.h - 2 * cheio) * k / 4.0f - r.h * 0.5f;
    p[k] = k / 4.0f;
    c[k] = pvStop(n, pos, cor, (xm - r.w * 0.5f) * tx + y * ty + t0);
  }
  gfx_degrade((GfxRect){ r.x + x0, r.y + cheio, x1 - x0 + (in > 0 ? 0 : 0.3f), r.h - 2 * cheio }, 0, 0, 5, p, c);
  if (cheio > in) {
    unsigned a = (unsigned)((cheio - in) * 255.0f + 0.5f), c0 = (c[0] & ~255u) | a, c1 = (c[4] & ~255u) | a;
    gfx_degrade((GfxRect){ r.x + x0, r.y + cheio - 1, x1 - x0, 1 }, 0, 0, 2, (const float[2]){ 0, 1 }, (const unsigned[2]){ c0, c0 });
    gfx_degrade((GfxRect){ r.x + x0, r.y + r.h - cheio, x1 - x0, 1 }, 0, 0, 2, (const float[2]){ 0, 1 }, (const unsigned[2]){ c1, c1 });
  }
}
static void pvGradEixo(GfxRect r, float raio, float tx, float ty, float t0, int n, const float *pos, const unsigned *cor) {
  int canto = raio > 0 ? (int)ceilf(raio) : 0, i, cols;
  float meio = r.w - 2.0f * canto;
  for (i = 0; i < canto; i++) {
    pvGradColuna(r, raio, i, i + 1, tx, ty, t0, n, pos, cor);
    pvGradColuna(r, raio, r.w - i - 1, r.w - i, tx, ty, t0, n, pos, cor);
  }
  cols = (int)(meio / 8.0f); if (cols < 6) cols = 6;
  for (i = 0; i < cols; i++) pvGradColuna(r, raio, canto + meio * i / cols, canto + meio * (i + 1) / cols, tx, ty, t0, n, pos, cor);
}
// O giro da prancha roda o degrade no quadrado unitario e so depois estica para
// a caixa (medido na raiz: 520x292, 380x214 e 268x150 dao o mesmo eixo).
static void pvGrad(GfxRect r, float raio, float giro, int n, const float *pos, const unsigned *cor) {
  float th = giro * (float)M_PI / 180.0f;
  pvGradEixo(r, raio, -sinf(th) / r.w, -cosf(th) / r.h, 0.5f, n, pos, cor);
}
// O degrade das cenas e dos cartazes do atlas: a cor, a 60% quatro decimos dela, e o preto.
static void pvGradCena(GfxRect r, float raio, unsigned c0, unsigned meio) {
  pvGrad(r, raio, 155, 3, (const float[3]){ 0, 0.6f, 1 }, (const unsigned[3]){ c0, meio, PV_HEX(11, 12, 14, 1) });
}
static unsigned pvEscuro(unsigned c) {   // quatro decimos da cor
  return ((unsigned)(((c >> 24) & 255) * 0.4f) << 24) | ((unsigned)(((c >> 16) & 255) * 0.4f) << 16) | ((unsigned)(((c >> 8) & 255) * 0.4f) << 8) | 255u;
}
static void pvGrad2(GfxRect r, float raio, float giro, unsigned c0, unsigned c1) {
  pvGrad(r, raio, giro, 2, (const float[2]){ 0, 1 }, (const unsigned[2]){ c0, c1 });
}
// A linha de progresso e viva: nao entra na miniatura, so a posicao dela.
static void pvLinha3(GfxRect r, int cr, int cg, int cb) {
  PvLinhaViva *l;
  if (pvSemSelo) { pvCor3((GfxRect){ r.x, r.y + pvOy, r.w, r.h }, r.h * 0.5f, cr, cg, cb, 1); return; }   // vitrine: parada
  if (!pvAlvo || pvAlvo->nLin >= PV_VIVO_MAX) return;
  l = &pvAlvo->lin[pvAlvo->nLin++];
  if (pvCurto() && r.y + pvOy > pvE->H - 14) r.y = pvE->H - 14 - pvOy;   // a linha do rodape fica dentro
  l->r = r; l->cor[0] = (unsigned char)cr; l->cor[1] = (unsigned char)cg; l->cor[2] = (unsigned char)cb;
}
#define pvLinha(r, c) pvLinha3((r), c)
static void pvPilula(GfxRect r, const char *s, TxtEstilo e, int clara) {
  char b[200];
  int cc[3] = { 245, 247, 251 }, ce[3] = { 14, 19, 33 };
  pvTexto(s, b, sizeof b);
  if (!b[0]) return;
  if (pvCurto() && r.y < 20) r.y = 20;   // na previa curta a etiqueta do alto fica inteira
  if (clara) pvCor3(r, r.h * 0.5f, cc[0], cc[1], cc[2], 1); else pvCor3(r, r.h * 0.5f, ce[0], ce[1], ce[2], 0.90f);
  { TxtLinha t = clara ? txt_linha_corta(e, b, PC_ESCURO, 255, r.w - 24) : txt_linha_corta(e, b, PC_TX, 255, r.w - 24);
    txt_desenhar(t, r.x + (r.w - t.w) * 0.5f, r.y + (r.h - t.h) * 0.5f); }
}
static void pvFundoNoite(unsigned marca) {
  GfxRect r = { 0, 0, PV_W, pvE->H };
  if (marca & PVF_AZUL)   // o eixo medido na prancha 2.1 · 042
    pvGradEixo(r, 0, -0.000414f, 0.001195f, 0.60f, 3, (const float[3]){ 0, 0.55f, 1 },
           (const unsigned[3]){ PV_HEX(54, 66, 122, 1), PV_HEX(24, 41, 62, 1), PV_HEX(13, 21, 38, 1) });
  else pvVert(r, PV_HEX(37, 51, 73, 1), PV_HEX(16, 21, 33, 1));
}
// O valor da linha em foco, quando a pagina e de outra opcao: menta, a direita
// da linha do titulo. Interruptor desligado escreve em cinza.
static void pvValorTitulo(float y, float xd) {
  char b[260];
  if (pvCurto() && y < 18) y = 18;
  if (!pvE->fora || pvE->liga < 0 ? !pvE->fora : 0) return;
  if (pvE->liga >= 0) snprintf(b, sizeof b, "%s", pvE->rot);
  else snprintf(b, sizeof b, "%s", pvE->val[0] ? pvE->val : pvE->rot);
  if (pvE->liga == 0) pvD(TXT_VOD_20S, b, PC_MUDO, xd, y, 420, 0.7f);
  else pvD(TXT_VOD_20S, b, PC_MENTA, xd, y, 420, 1);
}

// --- OS MODELOS DAS PAGINAS 2.1 -----------------------------------------------------
static void pvFluxo(const PgPagina *p) {
  static const unsigned char ONDA[53] = { 8,11,18,21,14,16,31,37,28,9,30,41,36,18,19,31,30,20,8,15,13,8,10,12,21,27,22,9,28,40,36,18,21,38,39,25,10,24,27,20,11,10,9,13,14,9,22,32,30,16,22,38,22 };
  char ic[2][40] = { "", "" }, b[240];
  const char *sep = strchr(p->arte, '|');
  float ap = pvCurto() ? 20 : 0;
  int off = pvE->liga == 0 && !pvE->fora && p->op != AJ_AJUSTES_DO_PRINCIPAL, i;   // esta desligada = preferencias proprias
  snprintf(ic[0], sizeof ic[0], "%.*s", sep ? (int)(sep - p->arte) : 40, p->arte);
  if (sep) snprintf(ic[1], sizeof ic[1], "%s", sep + 1);
  pvFundoNoite(p->marca);
  for (i = 0; i < 2; i++) {
    float x = i ? 582.0f : 146.0f;
    gfx_cor((GfxRect){ x, 63 + pvOy, 108, 108 }, 32.0f / 108, 1, 1, 1, 0.082f);
    if (i) pvIcone(ic[1], x + 24, 87 + pvOy, 60, PC_MENTA, off ? 0.45f : 1);
    else pvIcone(ic[0], x + 24, 87 + pvOy, 60, PC_TX, 1);
  }
  pvLinha(((GfxRect){ 280, 116, 268, 5 }), PC_MENTA);
  pvIcone("chevron-right", 535, 101 + pvOy, 34, PC_MENTA, off ? 0.45f : 1);
  pvC(TXT_VOD_28B, pvTexto(p->t[0], b, sizeof b), PC_TX, 200, 209 - ap * 0.5f + pvOy, 392, 1);
  pvC(TXT_VOD_21M, pvTexto(p->t[1], b, sizeof b), PC_MUDO, 200, 268 - ap + pvOy, 392, 1);
  if (pvE->fora && pvE->op >= 0) {
    pvC(TXT_VOD_28B, pvE->rot, PC_TX, 636, 209 - ap * 0.5f + pvOy, 392, 1);
    pvC(TXT_VOD_21M, pvE->val[0] ? pvE->val : pvTexto(p->t[2], b, sizeof b), PC_MUDO, 636, 268 - ap + pvOy, 392, 1);
  } else {
    pvC(TXT_VOD_28B, pvTexto(p->t[2], b, sizeof b), PC_TX, 636, 209 - ap * 0.5f + pvOy, 392, off ? 0.6f : 1);
    pvC(TXT_VOD_21M, off ? i18n("Desligado") : pvTexto(p->t[3], b, sizeof b), PC_MUDO, 636, 268 - ap + pvOy, 392, 1);
  }
  if (p->marca & PVF_ONDA) {
    for (i = 0; i < 53; i++)
      pvCor(((GfxRect){ 59.0f + 14.0f * i, 358 - 2.4f * ap + pvOy - ONDA[i] * 0.5f, 6, ONDA[i] }), 3, PC_MENTA, off ? 0.4f : 0.8f);
    pvAlvo->onda = off ? 0 : 334 - (int)(2.4f * ap);   // o y da onda, para o respiro
  }
}
static void pvLista(const PgPagina *p) {
  char b[240];
  int i, n = 0;
  if (p->arte) {
    pvImg(p->arte, (GfxRect){ 0, 0, PV_W, pvE->H }, 0, 1);
    pvVeu(0.62f, 0.72f, 0.5f, 0.90f);
  } else pvFundoNoite(p->marca);
  pvT(TXT_VOD_31B, pvTexto(p->t[0], b, sizeof b), PC_TX, 34, 32 + pvOy, pvE->fora ? 420 : 660, 1);
  if (p->marca & PVF_MUDO) pvIcone("volume-x", 735, 34 + pvOy, 34, PC_TX, 1);
  else pvValorTitulo(38 + pvOy, 806);
  while (n < 4 && p->t[1 + 2 * n]) n++;
  for (i = 0; i < n; i++) {
    float y = 100 + 68.0f * i + pvOy;
    TxtLinha d;
    const char *dir = pvTexto(p->t[2 + 2 * i], b, sizeof b);
    gfx_cor((GfxRect){ 32, y, 776, 60 }, 14.0f / 60, 1, 1, 1, i ? 0.05f : 0.11f);
    d = i ? txt_linha_corta(TXT_VOD_20M, dir, PC_MUDO, 255, 330) : txt_linha_corta(TXT_VOD_20M, dir, PC_MENTA, 255, 330);
    txt_desenhar(d, 32 + 750 - d.w, y + (60 - d.h) * 0.5f);
    { char e[240];
      TxtLinha l = txt_linha_corta(TXT_VOD_21S, pvTexto(p->t[1 + 2 * i], e, sizeof e), PC_TX, 255, 700 - d.w);
      txt_desenhar(l, 52, y + 15);
      if (!i && (p->marca & PVF_HDSD)) pvPilula((GfxRect){ 224, y + 6, 134, 48 }, "HD  +  SD", TXT_VOD_18M, 0); }
  }
  pvLinha(((GfxRect){ 35, 382, 768, 5 }), PC_MENTA);
}
static const char *const PV_POSTER[5] = { "dune-part-two-poster", "the-batman-poster", "blade-runner-2049-poster", "interstellar-poster", "past-lives-poster" };
static const char *const PV_HERO[5] = { "dune-part-two-hero", "the-batman-hero", "blade-runner-2049-hero", "interstellar-hero", "past-lives-hero" };
static void pgCurto(char *b, size_t n);                             // ajustes_tri_pagina.inc
static const char *pgTexto(const char *novo, const char *velho);
static void pvFileira(const PgPagina *p) {
  static const float PROG[5] = { 122, 100, 78, 56, 34 };
  char b[240];
  int i, thumb = p->marca & PVF_THUMB, off = pvE->liga == 0 && !pvE->fora;
  float ph = thumb ? 120.0f : 208.0f, py = thumb ? (p->marca & PVF_BAIXO ? 154.0f : 154.0f) : 132.0f, raio = 14;
  pvImg("blade-runner-2049-hero", (GfxRect){ 0, 0, PV_W, pvE->H }, 0, 1);
  pvVeu(0.82f, 0.82f, 0.5f, 0.88f);
  if (pvE->op == AJ_RAIO_DP) raio = fminf(60.0f, ajustes_raio_poster_dp() * 14.0f / 12.0f);
  pvT(TXT_VOD_30B, pvE->op == AJ_TRAKT || pvE->op == AJ_SIMKL ? pvE->rot : pvTexto(p->t[0], b, sizeof b), PC_TX, 36, 38 + pvOy, pvE->fora ? 400 : 768, 1);
  pvValorTitulo(44 + pvOy, 804);
  for (i = 0; i < 5; i++) {
    GfxRect r = { 36 + 154.0f * i, py + pvOy, 136, ph };
    int oculto = (p->marca & PVF_OCULTO) && i == 1 && !off;
    if ((p->marca & PVF_ZOOM) && i == 2) { pvAlvo->zoom = 1; continue; }
    if (oculto) {
      pvCor3(r, raio, 26, 30, 46, 1);
      pvIcone("eye-off", r.x + 52, r.y + 42, 34, PC_TX, 1);
    } else pvImg(thumb ? PV_HERO[i] : PV_POSTER[i], r, raio, 1);
    if ((p->marca & PVF_VISTO) && !(i & 1) && !off) {
      pvCor(((GfxRect){ r.x + 87, r.y + 12, 36, 36 }), 18, PC_MENTA, 1);
      pvIcone("check", r.x + 94, r.y + 19, 22, PC_ESCURO, 1);
    }
    if (p->marca & PVF_PROG) pvLinha(((GfxRect){ r.x, py + ph - 5, PROG[i], 5 }), PC_MENTA);
  }
  if (p->t[1]) pvT(TXT_VOD_26B, pvTexto(p->t[1], b, sizeof b), PC_TX, 36, 337 + pvOy, 700, 1);
}
// OS CARTOES DE VERDADE: o mesmo desenho da Home (gfx_cristal, gfx_projecao), na forma e no
// acabamento escolhidos. O do meio-esquerda esta em foco.
static const struct { const char *arq, *meta; } PV_CENA[5] = { { "severance", "2022" }, { "dune-part-two", "2024" }, { "past-lives", "2023" }, { "andor", "2022" }, { "blade-runner-2049", "2017" } };
static void pvCartao(GfxRect r, int k, float f, int cena, int texto) {
  char arq[64], p[1100]; const int ac = pvE->acab; const float raio = 16; GLuint t; float asp;
  if (f > 0) { const float g = 1.07f; r = (GfxRect){ r.x - r.w * (g - 1) * .5f, r.y - r.h * (g - 1) * .5f, r.w * g, r.h * g }; }
  snprintf(arq, sizeof arq, "%s-%s", PV_CENA[k].arq, cena ? "hero" : "poster"); pvPath(arq, p, sizeof p);
  t = tex_obter_larg(p, 700); asp = t ? tex_aspecto(p) : 0;
  if (!t || asp <= 0) { gfx_cor(r, raio / r.h, GFX_TOK_RGB(NV_C_SENSE_BLOCO), 0.6f); if (!tex_falhou(p)) ajCenaFaltas++; return; }
  if (f > 0) gfx_vidro_elevacao(r, 1, 1);
  if (ac) gfx_cristal(r, t, asp, raio / r.h, f, texto ? 0.52f : 0, 0, cena ? 0.5f : 0.3f, 0, 1);
  else { gfx_arte_cover(r, t, asp, raio, 0, 1); if (texto) gfx_degrade((GfxRect){ r.x, r.y + r.h * .4f, r.w, r.h * .6f }, raio, 0, 2, (const float[2]){ 0, 1 }, (const unsigned[2]){ PV_HEX(9, 11, 16, 0), PV_HEX(9, 11, 16, 0.86f) }); }
  if (!texto) return;
  { const float m = 15, base = r.y + r.h - m - (r.h > 220 ? 26 : 0);
    if (k < 4) { snprintf(arq, sizeof arq, "%s-logo", PV_CENA[k].arq); { char rel[96]; snprintf(rel, sizeof rel, "guia20/%s.png", arq); gfx_arte_caminho(rel, p, (unsigned)sizeof p); }
      GLuint l = tex_obter_logo_larg(p, 300); const float la = l ? tex_aspecto(p) : 0; if (la > 0) { float w = fminf(r.w - 2 * m, 150), h = w / la; if (h > 48) { h = 48; w = h * la; } gfx_logo((GfxRect){ r.x + m, base - h - (r.h > 220 ? 8 : 0), w, h }, l, 1); } else if (!tex_falhou(p)) ajCenaFaltas++; }
    if (r.h > 220 && PV_CENA[k].meta) pvT(TXT_VOD_20S, PV_CENA[k].meta, PC_DESC, r.x + m, base - 2, r.w - 2 * m, 1); }
}
static void pvCartoes(void) {
  // largura, altura, cena (1) ou poster (0), com texto dentro
  static const struct { float w, h; int cena, texto; } F[8] = { { 0 }, { 146, 219, 0, 0 }, { 184, 246, 1, 1 }, { 214, 286, 1, 1 }, { 292, 164, 1, 1 }, { 356, 200, 1, 1 }, { 312, 234, 1, 1 }, { 0 } };
  const int fo = pvE->forma >= 0 && pvE->forma < 8 ? pvE->forma : 0, ord = 1; const float vao = 20, cy = pvE->H * .5f, z = fo && fo < 7 ? fminf(1, (pvE->H - 34) / (F[fo].h * 1.07f)) : fminf(1, pvE->H / 320); float x = 34;
  pvGrad((GfxRect){ 0, 0, PV_W, pvE->H }, 0, 180, 2, (const float[2]){ 0, 1 }, (const unsigned[2]){ PV_HEX(30, 44, 52, 1), PV_HEX(12, 15, 21, 1) });
  if (fo == 7) {   // Palco: o do meio cresce, os vizinhos encolhem
    const float w = 168 * z, h = 252 * z, W = 236; for (int i = 0; i < 4; i++) if (i != 1) { const float px = i == 0 ? 64 : 64 + w + 24 + W * 2.0f + 24 + (float)(i - 2) * (w * .8f + 20); pvCartao((GfxRect){ px, cy - h * .4f, w * .8f, h * .8f }, i, 0, 0, 0); }
    { const GfxRect r = { 64 + w * .8f + 34, cy - 134 * z, W * 2.0f, 268 * z }; pvCartao(r, 1, 0, 1, 1); }
    return;
  }
  for (int volta = 0; volta < 2; volta++) {   // o em foco por ultimo: a sombra e a luz dele passam por cima
    x = 34;
    for (int i = 0; i < 6 && x < PV_W; i++) {
      const int k = i % 5; float w, h; int cena, texto;
      if (!fo) { const int d = i == 0 || i == 3; w = d ? 292 : 146; h = d ? 164 : 219; cena = texto = d; } else { w = F[fo].w * z; h = F[fo].h * z; cena = F[fo].cena; texto = F[fo].texto; }
      const GfxRect r = { x, cy - h * .5f, w, h };
      if ((i == ord) == volta) { if (volta && pvE->acab == 2) { char arq[64], p[1100]; snprintf(arq, sizeof arq, "%s-%s", PV_CENA[k].arq, cena ? "hero" : "poster"); pvPath(arq, p, sizeof p); GLuint t = tex_obter_larg(p, 700); if (t) { GLuint d = gfx_desfocado(t, "cristal"); gfx_projecao((GfxRect){ r.x - w * .275f, r.y + h * 1.035f - 6, w * 1.55f, fminf(h * .8f, pvE->H - r.y - h * 1.035f + 6) }, d ? d : t, .62f); } } pvCartao(r, k, volta ? 1 : 0, cena, texto); }
      x += w + vao;
    }
  }
}
static void pvFoto(const PgPagina *p) {
  char b[240];
  const char *pil = p->t[2] && p->t[2][0] ? p->t[2] : NULL;
  int off = pvE->liga == 0;
  pvImg(p->arte, (GfxRect){ 0, 0, PV_W, pvE->H }, 0, 1);
  pvVeu(0.03f, 0.16f, 0.45f, 0.94f);
  pvT(TXT_VOD_42B, pvTexto(p->t[0], b, sizeof b), PC_TX, 36, 229 + pvOy, 760, 1);
  if (!pil && pvE->fora) pvT(TXT_VOD_22M, pvE->val[0] ? pvE->val : pvE->rot, PC_TX, 38, 292 + pvOy, 760, 1);
  else pvT(TXT_VOD_22M, pvTexto(p->t[1], b, sizeof b), PC_TX, 38, 292 + pvOy, 760, 1);
  pvLinha(((GfxRect){ 38, 366, 456, 5 }), PC_MENTA);
  if (p->t[3]) pvIcone(pvE->op == AJ_HERO_TRAILER_SOM && off ? "volume-x" : p->t[3], 733, 46 + pvOy, 48, PC_TX, 1);
  // A pilula mostra o que a opcao poe na tela: desligada, ela sai.
  if (pil && !off) {
    GfxRect r = { 494, 38 + pvOy, 314, 48 };
    if (pvE->fora) pvPilula(r, pvE->liga == 1 || !pvE->val[0] ? pvE->rot : pvE->val, TXT_VOD_21S, 1);
    else pvPilula(r, pil, TXT_VOD_21S, 1);
  }
}
static void pvFoto2(const PgPagina *p) {
  char b[240];
  int off = pvE->liga == 0 && !pvE->fora;
  pvImg(p->arte, (GfxRect){ 0, 0, PV_W, pvE->H }, 0, 1);
  pvVeu(0.03f, 0.22f, 0.45f, 0.95f);
  pvT(TXT_VOD_50B, pvTexto(p->t[0], b, sizeof b), PC_TX, 36, 185 + pvOy, 768, 1);
  pvT(TXT_VOD_22M, pvTexto(p->t[1], b, sizeof b), PC_TX, 38, 258 + pvOy, 768, 1);
  if (p->t[3]) { if (!off) txt_bloco_corta(TXT_VOD_21M, i18n(p->t[3]), PC_TX, 38, 307 + pvOy, 660, 27, 1, 2); }
  else pvPilula((GfxRect){ 36, 312 + pvOy, 168, 48 }, p->t[2], TXT_VOD_20S, 1);
  pvValorTitulo(40 + pvOy, 804);
}
static void pvFita(const PgPagina *p) {
  static const char *const TP[5] = { "01:20:00", "01:21:00", "01:22:00", "01:23:00", "01:24:00" };
  char b[240];
  int i, off = pvE->liga == 0 && !pvE->fora;
  pvImg(p->arte, (GfxRect){ 0, 0, PV_W, pvE->H }, 0, 1);
  pvVeu(0.30f, 0.42f, 0.5f, 0.92f);
  pvT(TXT_VOD_34B, pvTexto(p->t[0], b, sizeof b), PC_TX, 36, 49 + pvOy, pvE->fora ? 420 : 760, 1);
  pvValorTitulo(58 + pvOy, 804);
  if (!off) for (i = 0; i < 5; i++) {
    int m = i == 2;
    GfxRect r = { 25 + 159.0f * i, (m ? 130.0f : 148.0f) + pvOy, 151, m ? 134.0f : 100.0f };
    float fh = 236, fw = fh * 16 / 9;
    pvImgJanela(p->arte, (GfxRect){ r.x - 66.0f * i, r.y - (fh - r.h) * 0.42f, fw, fh }, r, 11);
    gfx_cor((GfxRect){ r.x + 7, (m ? 189 : 207) + pvOy, 100, 34 }, 0.32f, 0, 0, 0, 0.66f);
    pvT(TXT_VOD_18M, TP[i], PC_TX, r.x + 16, (m ? 195 : 213) + pvOy, 90, 1);
  }
  gfx_cor((GfxRect){ 30, 304 + pvOy, 780, 5 }, 0.5f, 1, 1, 1, 0.31f);
  pvLinha(((GfxRect){ 30, 304, 390, 5 }), PC_MENTA);
  pvCor(((GfxRect){ 411, 298.5f + pvOy, 16, 16 }), 8, PC_TX, 1);
  if (pvE->op >= AJ_OPENSEEK_AJ_M30 && pvE->op <= AJ_OPENSEEK_AJ_P30) {
    static const char *const AJ[6] = { "−30", "−5", "−1", "+1", "+5", "+30" };
    const char *f = pgTexto("Ajuste de %s s", "");
    if (f[0]) snprintf(b, sizeof b, f, AJ[pvE->op - AJ_OPENSEEK_AJ_M30]);
    pvT(TXT_VOD_21M, f[0] ? b : pvE->rot, PC_TX, 35, 338 + pvOy, 500, 1);
  } else pvT(TXT_VOD_21M, pvTexto(p->t[1], b, sizeof b), PC_TX, 35, 338 + pvOy, 500, 1);
}
static void pvLegCaixa(GfxRect r, const char *s, TxtEstilo e, int cr, int cg, int cb, float fundo) {
  TxtLinha t = txt_linha_corta(e, s, cr, cg, cb, 255, 780);
  if (t.w + 60 > r.w) { r.x -= (t.w + 60 - r.w) * 0.5f; r.w = t.w + 60; }
  if (fundo > 0) gfx_cor(r, 6.0f / r.h, 0, 0, 0, fundo);
  else txt_desenhar_tom(t, r.x + (r.w - t.w) * 0.5f + 2, r.y + (r.h - t.h) * 0.5f + 2, 0, 0, 0, 0.85f);
  txt_desenhar(t, r.x + (r.w - t.w) * 0.5f, r.y + (r.h - t.h) * 0.5f);
}
static void pvLegenda(const PgPagina *p) {
  char b[240];
  float fundo = 0.84f, y1 = 298;
  int seg = p->t[2] && (pvE->op == AJ_LEG_LINGUA2 ? uxValorAtual(AJ_LEG_LINGUA2) > 0 : 1);
  int topo2 = pvE->op != AJ_LEG2_POS || 1;
  pvImg(p->arte, (GfxRect){ 0, 0, PV_W, pvE->H }, 0, 1);
  pvVeu(0.05f, 0.22f, 0.5f, 0.90f);
  // A previa segue o estilo salvo da legenda principal: a placa e a altura.
  if (ajLegendaPrincipal(pvE->op)) {
    const VideoLegendaEstilo *es = player_leg_estilo();
    if (es) fundo = es->fundo ? fmaxf(0.25f, es->fundoOpacidade > 1 ? es->fundoOpacidade / 100.0f : 0.84f) : 0;
    if (!lig(AJ_LEG_ESTILO_LIGADO)) fundo = 0.84f;
  }
  if (pvE->fora && (pvE->val[0] || pvE->liga >= 0))
    snprintf(b, sizeof b, "%s", pvE->liga == 1 ? pvE->rot : pvE->liga == 0 ? i18n("Desligado") : pvE->val);
  else pvTexto(p->t[0], b, sizeof b);
  { float w = fmaxf(228, txt_largura(TXT_VOD_21M, b) + 56.0f);
    GfxRect r = { 30, 26 + pvOy, fminf(w, 700), 48 };
    TxtLinha t = txt_linha_corta(TXT_VOD_21M, b, PC_TX, 255, r.w - 40);
    pvCor3(r, 24, 14, 19, 33, 0.92f);
    txt_desenhar(t, r.x + (r.w - t.w) * 0.5f, r.y + (r.h - t.h) * 0.5f); }
  pvLegCaixa((GfxRect){ 248, y1 + pvOy, 344, 57 }, i18n(p->t[1]), TXT_VOD_28B, PC_TX, fundo);
  if (seg && topo2) pvLegCaixa((GfxRect){ 266, 86 + pvOy, 309, 57 }, p->t[2], TXT_VOD_28B, PC_TX, fundo);
}
static void pvTres(const PgPagina *p) {
  char b[240], ic[3][40] = { "", "", "" };
  int i, k = 0, u = 0;
  const char *s;
  for (s = p->arte; *s && k < 3; s++) { if (*s == '|') { k++; u = 0; } else if (u < 38) { ic[k][u++] = *s; ic[k][u] = 0; } }
  pvFundoNoite(p->marca);
  pvT(TXT_VOD_31B, pvTexto(p->t[0], b, sizeof b), PC_TX, 36, 29 + pvOy, pvE->fora ? 380 : 768, 1);
  pvValorTitulo(38 + pvOy, 791);
  for (i = 0; i < 3; i++) {
    float x = 36 + 256.5f * i;
    pvCor3((GfxRect){ x, 108 + pvOy, 242, 240 }, 24, 11, 18, 31, 1);
    pvIcone(ic[i], x + 22, 131 + pvOy, 44, PC_MENTA, 1);
    pvT(TXT_VOD_22S, pvTexto(p->t[1 + 2 * i], b, sizeof b), PC_TX, x + 22, 208 + pvOy, 204, 1);
    pvT(TXT_VOD_20M, pvTexto(p->t[2 + 2 * i], b, sizeof b), PC_MUDO, x + 22, 277 + pvOy, 204, 1);
  }
  pvLinha(((GfxRect){ 38, 370, 750, 5 }), PC_MENTA);
}
static void pvCores(const PgPagina *p) {
  static const short PL[4] = { AJ_COR_PLAYER_VERMELHA, AJ_COR_PLAYER_VERDE, AJ_COR_PLAYER_AMARELA, AJ_COR_PLAYER_AZUL };
  static const short GU[4] = { AJ_COR_GUIA_VERMELHA, AJ_COR_GUIA_VERDE, AJ_COR_GUIA_AMARELA, AJ_COR_GUIA_AZUL };
  static const unsigned char COR[4][3] = { { 255, 123, 114 }, { 92, 220, 165 }, { 255, 219, 112 }, { 108, 180, 255 } };
  const short *L = p->op == AJ_COR_GUIA_AZUL ? GU : PL;
  char b[240], v[96];
  int i;
  pvFundoNoite(p->marca);
  pvT(TXT_VOD_34B, pvTexto(p->t[0], b, sizeof b), PC_TX, 38, 40 + pvOy, 760, 1);
  for (i = 0; i < 4; i++) {
    float yc = 128 + 66.0f * i + pvOy;
    pvCor3((GfxRect){ 40, yc - 18, 36, 36 }, 18, COR[i][0], COR[i][1], COR[i][2], 1);
    pvT(TXT_VOD_23S, pvTexto(p->t[1 + 2 * i], b, sizeof b), PC_TX, 98, yc - 16, 270, 1);
    uxValorTexto(L[i], uxValorAtual(L[i]), v, sizeof v);
    pgCurto(v, sizeof v);   // o mesmo valor da linha
    if (L[i] == pvE->op) pvT(TXT_VOD_23S, v, PC_MENTA, 383, yc - 16, 420, 1);
    else pvT(TXT_VOD_23S, v, PC_TX, 383, yc - 16, 420, 1);
  }
  pvLinha(((GfxRect){ 40, 375, 754, 5 }), PC_MENTA);
}
static void pvPlacar(const PgPagina *p) {
  char b[240];
  int oculto = lig(AJ_ESPORTES_SEM_SPOILER);
  pvFundoNoite(p->marca);
  pvT(TXT_VOD_26B, pvTexto(p->t[0], b, sizeof b), PC_TX, 40, 33 + pvOy, 700, 1);
  pvT(TXT_VOD_38B, i18n(p->t[1]), PC_TX, 64, 157 + pvOy, 270, 1);
  pvT(TXT_VOD_38B, i18n(p->t[2]), PC_TX, 562, 157 + pvOy, 270, 1);
  if (oculto) {
    pvIcone("eye-off", 382, 142 + pvOy, 72, PC_MENTA, 1);
    pvPilula((GfxRect){ 300, 272 + pvOy, 240, 48 }, p->t[3], TXT_VOD_20S, 1);
  } else pvC(TXT_VOD_50B, "2 - 1", PC_TX, 420, 148 + pvOy, 200, 1);
  pvLinha(((GfxRect){ 35, 365, 769, 5 }), PC_MENTA);
}
static void pvRemover(const PgPagina *p) {
  char b[240];
  pvFundoNoite(p->marca);
  pvIc("trash-2", 49, 60 + pvOy, 48, 255, 180, 162, 1);
  pvT(TXT_VOD_38B, pvTexto(p->t[0], b, sizeof b), PC_TX, 48, 146 + pvOy, 760, 1);
  pvT(TXT_VOD_23M, pvTexto(p->t[1], b, sizeof b), PC_MUDO, 48, 210 + pvOy, 760, 1);
  pvPilula((GfxRect){ 48, (pvCurto() ? 272 : 300) + pvOy, 200, 48 }, p->t[2], TXT_VOD_20S, strcmp(pvE->val, i18n("Remover")) != 0);
  pvPilula((GfxRect){ 270, (pvCurto() ? 272 : 300) + pvOy, 194, 48 }, p->t[3], TXT_VOD_20S, !strcmp(pvE->val, i18n("Remover")));
}
static void pvLateral(const PgPagina *p) {
  static const char *const IC[5] = { "house", "search", "tv", "trophy", "user" };
  char b[240];
  int i;
  pvImg(p->arte, (GfxRect){ 0, 0, PV_W, pvE->H }, 0, 1);
  pvVeu(0.03f, 0.20f, 0.45f, 0.95f);
  pvCor3((GfxRect){ 21, 20 + pvOy, 86, 366 }, 24, 14, 22, 40, 1);
  for (i = 0; i < 5; i++) {
    float yc = 65 + 66.3f * i + pvOy;
    if (i == 3 && (p->marca & PVF_TROFEU)) pvIcone(IC[i], 48, yc - 16, 32, PC_MENTA, 1);
    else pvIcone(IC[i], 48, yc - 16, 32, PC_TX, 1);
  }
  pvT(TXT_VOD_40B, pvTexto(p->t[0], b, sizeof b), PC_TX, 144, 254 + pvOy, 660, 1);
  pvT(TXT_VOD_21M, pvTexto(p->t[1], b, sizeof b), PC_TX, 146, 316 + pvOy, 660, 1);
  pvValorTitulo(40 + pvOy, 804);
}
static void pvPerfis(const PgPagina *p) {
  static const unsigned char COR[4][3] = { { 91, 82, 163 }, { 143, 74, 99 }, { 39, 118, 106 }, { 143, 90, 51 } };
  static const char *const N[4] = { "Marina", "Rafa", "José", "Ana" };
  char b[240];
  int i;
  pvFundoNoite(p->marca);
  pvT(TXT_VOD_36B, pvTexto(p->t[0], b, sizeof b), PC_TX, 42, 48 + pvOy, pvE->fora ? 420 : 760, 1);
  pvValorTitulo(58 + pvOy, 804);
  for (i = 0; i < 4; i++) {
    float x = 41 + 191.0f * i;
    char l[2] = { N[i][0], 0 };
    TxtLinha t = txt_linha(TXT_VOD_57B, l, PC_TX, 255);
    pvCor3((GfxRect){ x, 147 + pvOy, 141, 141 }, 70.5f, COR[i][0], COR[i][1], COR[i][2], 1);
    txt_desenhar(t, x + 70.5f - t.w * 0.5f, 217.5f + pvOy - t.h * 0.5f);
    pvC(TXT_VOD_21M, N[i], PC_TX, x + 70.5f, 305 + pvOy, 180, 1);
  }
}
static void pvVidro(const PgPagina *p) {
  char b[240];
  float a = 0.81f;
  if (pvE->op == AJ_VIDRO && !ajVid()) a = 1;
  pvImg(p->arte, (GfxRect){ 0, 0, PV_W, pvE->H }, 0, 1);
  pvVeu(0.38f, 0.42f, 0.5f, 0.88f);
  pvValorTitulo(44 + pvOy, 796);
  pvCor3((GfxRect){ 44, 171 + pvOy, 752, 191 }, 26, 14, 19, 33, a);
  if (p->marca & PVF_MENOR) pvT(TXT_VOD_34B, pvTexto(p->t[0], b, sizeof b), PC_TX, 72, 197 + pvOy, 690, 1);
  else pvT(TXT_VOD_40B, pvTexto(p->t[0], b, sizeof b), PC_TX, 72, 193 + pvOy, 690, 1);
  pvT(TXT_VOD_21M, pvTexto(p->t[1], b, sizeof b), PC_TX, 74, 259 + pvOy, 690, 1);
  pvLinha(((GfxRect){ 74, 319, 414, 5 }), PC_MENTA);
}
static void pvGrande(const PgPagina *p) {
  char b[240];
  pvImg(p->arte, (GfxRect){ 0, 0, PV_W, pvE->H }, 0, 1);
  pvVeu(0.10f, 0.42f, 0.5f, 0.95f);
  pvT(TXT_VOD_68B, pvTexto(p->t[0], b, sizeof b), PC_TX, 42, 184 + pvOy, 760, 1);
  if (pvE->op == AJ_RELOGIO_12H && uxValorAtual(AJ_RELOGIO_12H) != valorPadrao[AJ_RELOGIO_12H]) pvT(TXT_VOD_23M, pvE->val, PC_TX, 46, 291 + pvOy, 760, 1);
  else if (pvE->fora) pvT(TXT_VOD_23M, pvE->val[0] ? pvE->val : pvE->rot, PC_TX, 46, 291 + pvOy, 760, 1);
  else pvT(TXT_VOD_23M, pvTexto(p->t[1], b, sizeof b), PC_TX, 46, 291 + pvOy, 760, 1);
  pvPilula((GfxRect){ 622, 25 + pvOy, 186, 48 }, p->t[2], TXT_VOD_20S, 1);
}
static void pvPagina(const PgPagina *p) {
  // Abas e Palco sairam do app (dono, 17/12): a prancha mostra as quatro, o app duas.
  static const char *const CH[2] = { "Vitrine", "Fluxo" };
  char b[240];
  int i, v = -1, trilha = !strcmp(p->t[0], "trilha"), desf;
  float ey, ew, ep;
  if (!strcmp(p->t[0], "vitrine")) v = 0; else if (!strcmp(p->t[0], "orbita")) v = 1;
  pvImg(p->arte, (GfxRect){ 0, 0, PV_W, pvE->H }, 0, 1);
  pvVeu(0.38f, 0.45f, 0.45f, 0.97f);
  if (v >= 0) for (i = 0; i < 2; i++) pvPilula((GfxRect){ 30 + 142.0f * i, 26 + pvOy, 130, 48 }, CH[i], TXT_VOD_21S, i == v);
  pvT(TXT_VOD_46B, "Ruptura", PC_TX, 34, 108 + pvOy, 500, 1);
  pvT(TXT_VOD_22M, pvTexto("Temporada 1|Episódio 3 de 9", b, sizeof b), PC_TX, 36, 172 + pvOy, 600, 1);
  if (trilha) {
    for (i = 0; i < 8; i++) {
      if (i < 2) pvCor(((GfxRect){ 65 + 88.0f * i, 300.5f + pvOy, 88, 5 }), 0, PC_MENTA, 0.52f);
      else pvCor3((GfxRect){ 65 + 88.0f * i, 300.5f + pvOy, 88, 5 }, 0, 120, 128, 150, 0.65f);
    }
    for (i = 0; i < 9; i++) {
      char n[4];
      TxtLinha t;
      snprintf(n, sizeof n, "%d", i + 1);
      if (i < 3) pvCor(((GfxRect){ 45 + 88.0f * i, 283 + pvOy, 40, 40 }), 20, PC_MENTA, 1);
      else pvCor3((GfxRect){ 45 + 88.0f * i, 283 + pvOy, 40, 40 }, 20, 52, 60, 76, 1);
      t = i < 3 ? txt_linha(TXT_VOD_18B, n, PC_ESCURO, 255) : txt_linha(TXT_VOD_18B, n, PC_TX, 255);
      txt_desenhar(t, 65 + 88.0f * i - t.w * 0.5f, 303 + pvOy - t.h * 0.5f);
    }
    return;
  }
  // Fluxo mantem a temporada e os episodios na mesma tela.
  if (v == 1) {
    pvPilula((GfxRect){34,218+pvOy,154,38},i18n("Ver todos"),TXT_VOD_18B,0);
    for (i=0;i<2;i++) {
      snprintf(b,sizeof b,"%s %d",i18n("Temporada"),i+1);
      pvT(TXT_VOD_21S,b,PC_TX,210+188*i,225+pvOy,180,i ? .62f : 1);
    }
    pvLinha(((GfxRect){210,255+pvOy,32,3}),PC_TX);
  }
  ey = v >= 0 ? 271.0f : 245.0f; ew = v == 0 ? 143.0f : 182.0f; ep = v == 0 ? 157.0f : 196.0f;
  if (v == 0) pvT(TXT_VOD_22S, i18n("Episódios da temporada"), PC_TX, 35, 220 + pvOy, 600, 1);
  desf = pvE->op == AJ_DET_BLUR_NAO_VISTOS ? lig(AJ_DET_BLUR_NAO_VISTOS) : 1;
  for (i = 0; i < (v == 0 ? 5 : 4); i++) {
    GfxRect r = { 34 + ep * i, ey + pvOy, ew, 105 };
    char n[8];
    if (i < 3 || !desf) {
      float fh = 190, fw = fh * 16 / 9;
      pvImgJanela(p->arte, (GfxRect){ r.x - 28.0f * i - (v == 0 ? 10 : 0), r.y - 32, fw, fh }, r, 12);
      gfx_degrade((GfxRect){ r.x, r.y + 40, r.w, r.h - 40 }, 0, 0, 2, (const float[2]){ 0, 1 },
                  (const unsigned[2]){ PV_HEX(9, 13, 25, 0), PV_HEX(9, 13, 25, 0.72f) });
    } else {
      float fh = 190, fw = fh * 16 / 9;   // a miniatura escondida: a mesma arte, desfocada
      pvImgFosca(p->arte, (GfxRect){ r.x - 28.0f * i - (v == 0 ? 10 : 0), r.y - 32, fw, fh }, r, 12, 18);
      gfx_degrade(r, 12, 0, 2, (const float[2]){ 0, 1 }, (const unsigned[2]){ PV_HEX(9, 13, 25, 0.12f), PV_HEX(9, 13, 25, 0.86f) });
      if (v != 1) pvIcone("eye-off", r.x + r.w * 0.5f - 15, r.y + 33, 30, PC_TX, 1);
    }
    snprintf(n, sizeof n, "E%d", i + 1);
    pvT(TXT_VOD_21S, n, PC_TX, r.x + 14, r.y + 59, 80, 1);
    if (i < 3) pvLinha(((GfxRect){ r.x + 1, ey + 100, (i < 2 ? 1.0f : 0.42f) * (ew - 2), 5 }), PC_MENTA);
  }
}
static void pvNotas(const PgPagina *p) {
  static const char *const N[4][2] = { { "IMDb", "8,5" }, { "Trakt", "87%" }, { "TMDB", "8,2" }, { "Letterboxd", "4,4" } };
  static const float X[4] = { 36, 218, 395, 586 }, W[4] = { 166, 162, 176, 220 };
  char b[240];
  int i, sel = 0, fora = 0;
  switch (pvE->op) {
    case AJ_NT_TRAKT: case AJ_MDB_TRAKT: sel = 1; break;
    case AJ_NT_TMDB: case AJ_MDB_TMDB: sel = 2; break;
    case AJ_NT_LETTER: case AJ_MDB_LETTER: sel = 3; break;
    case AJ_NT_IMDB: case AJ_MDB_IMDB: case AJ_NT_ORDEM: sel = 0; break;
    default: sel = pvE->fora ? 3 : 0; fora = pvE->fora; break;
  }
  if (pvE->op == p->op) sel = 0;
  pvImg(p->arte, (GfxRect){ 0, 0, PV_W, pvE->H }, 0, 1);
  pvVeu(0.03f, 0.20f, 0.45f, 0.95f);
  pvT(TXT_VOD_44B, pvTexto(p->t[0], b, sizeof b), PC_TX, 38, 199 + pvOy, 760, 1);
  for (i = 0; i < 4; i++) {
    GfxRect r = { X[i], 303 + pvOy, W[i], 48 };
    int on = i == sel;
    if (i == 3 && fora) snprintf(b, sizeof b, "%s", pvE->rot);
    else snprintf(b, sizeof b, "%s   %s", N[i][0], N[i][1]);
    if (on && pvE->liga == 0 && pvE->op != p->op) continue;   // nota desligada: sai da pagina
    pvPilula(r, b, TXT_VOD_21S, on);
  }
}
static void pvAviso(const PgPagina *p) {
  char b[240];
  float a = pvE->liga == 0 ? 0.0f : 1.0f;
  pvImg(p->arte, (GfxRect){ 0, 0, PV_W, pvE->H }, 0, 1);
  pvVeu(0.03f, 0.22f, 0.5f, 0.93f);
  if (a <= 0) { pvPilula((GfxRect){ 594, 43 + pvOy, 210, 48 }, "Desligado", TXT_VOD_20S, 0); return; }
  pvCor3((GfxRect){ 198, 43 + pvOy, 605, 104 }, 24, 17, 25, 42, 0.97f);
  pvIcone(p->t[0], 225, 71 + pvOy, 44, PC_MENTA, 1);
  pvT(TXT_VOD_26B, pvE->fora ? pvE->rot : pvTexto(p->t[1], b, sizeof b), PC_TX, 298, 60 + pvOy, 480, 1);
  pvT(TXT_VOD_20M, pvE->fora && pvE->liga < 0 && pvE->val[0] ? pvE->val : pvTexto(p->t[2], b, sizeof b), PC_MUDO, 298, 99 + pvOy, 480, 1);
}
static void pvTrava(const PgPagina *p) {
  char b[240];
  pvImg(p->arte, (GfxRect){ 0, 0, PV_W, pvE->H }, 0, 1);
  pvVeu(0.05f, 0.22f, 0.5f, 0.90f);
  pvCor3((GfxRect){ 44, 196 + pvOy, 748, 162 }, 24, 14, 19, 33, 0.94f);
  pvIcone("lock", 78, 252 + pvOy, 50, PC_TX, 1);
  pvT(TXT_VOD_30B, pvTexto(p->t[0], b, sizeof b), PC_TX, 166, 232 + pvOy, 600, 1);
  pvT(TXT_VOD_22M, pvTexto(p->t[1], b, sizeof b), PC_MUDO, 166, 285 + pvOy, 600, 1);
}

// --- O NIVEL 1 DO ATLAS (840 x 460) ---------------------------------------------------
// As cenas do atlas sao de 460; em 408 (paginas) e 300 (editor) aparece o meio delas.
static float pvTopoN1(const PvEst *e) { return e->tipo > PV_N21 && e->tipo != PV_A_MATERIAL && e->tipo != PV_CARTOES && e->H < PV_HN1 ? (PV_HN1 - e->H) * 0.5f : 0; }
static void pvN1Selo(const char *s) {
  TxtLinha t = txt_linha(TXT_VOD_16M, s, 243, 242, 239, 255);
  float sy = 24 + pvTopoN1(pvE);
  gfx_cor((GfxRect){ 24, sy, t.w + 24, 32 }, 8.0f / 32, GFX_TOK_RGB(NV_C_GLASS_BG), 0.70f);
  txt_desenhar_alpha(t, 36, sy + (32 - t.h) * 0.5f, 0.88f);
}
// As seis cores de cartaz do nivel 1 do atlas.
#define PV_N1_1 PV_HEX(107, 46, 58, 1)
#define PV_N1_2 PV_HEX(46, 74, 107, 1)
#define PV_N1_3 PV_HEX(107, 90, 46, 1)
#define PV_N1_4 PV_HEX(58, 46, 107, 1)
#define PV_N1_5 PV_HEX(46, 107, 85, 1)
#define PV_N1_6 PV_HEX(107, 62, 46, 1)
static const GfxRect PV_N1R = { 0, 0, PV_W, PV_HN1 };
static void pvN1Player(int legenda) {
  char b[200];
  float ar, ag, ab;
  ajustes_acento(&ar, &ag, &ab);
  if (legenda)
  {
    pvGradCena(PV_N1R, 0, PV_HEX(43, 53, 80, 1), PV_HEX(16, 22, 38, 1));
    gfx_degrade(PV_N1R, 0, 0, 2, (const float[2]){ 0.33f, 1 }, (const unsigned[2]){ PV_HEX(0, 0, 0, 0), PV_HEX(0, 0, 0, 0.70f) });
  }
  else {
    pvGrad(PV_N1R, 0, 155, 3, (const float[3]){ 0, 0.6f, 1 }, (const unsigned[3]){ PV_HEX(91, 53, 80, 1), PV_HEX(33, 20, 42, 1), PV_HEX(11, 12, 14, 1) });
    gfx_degrade(PV_N1R, 0, 1, 2, (const float[2]){ 0.25f, 1 }, (const unsigned[2]){ PV_HEX(0, 0, 0, 0), PV_HEX(0, 0, 0, 0.62f) });
  }
  if (legenda) pvLegCaixa((GfxRect){ 186, 224, 470, 46 }, i18n("Ninguém sai daqui sem a senha."), TXT_VOD_26B, 243, 242, 239, 0.62f);
  pvT3(TXT_VOD_28B, "Fallout", 243, 242, 239, 40, 290, 600, 1);
  snprintf(b, sizeof b, "T1:E1 · %s", i18n("O Fim"));
  pvT3(TXT_VOD_16M, b, 243, 242, 239, 40, 329, 600, 0.88f);
  gfx_cor((GfxRect){ 40, 400, 784, 4 }, 0.5f, 1, 1, 1, 0.2f);
  gfx_cor((GfxRect){ 40, 400, legenda ? 392 : 420, 4 }, 0.5f, ar, ag, ab, 1);
}
static void pvN1Bola(float x, float y, float d, unsigned c) {
  gfx_cor((GfxRect){ x, y, d, d }, 0.5f, ((c >> 24) & 255) / 255.0f, ((c >> 16) & 255) / 255.0f, ((c >> 8) & 255) / 255.0f, 1);
}
#define PV_C_ROXO  PV_HEX(61, 48, 116, 1)
#define PV_C_VINHO PV_HEX(104, 44, 56, 1)
#define PV_C_VERDE PV_HEX(18, 76, 70, 1)
#define PV_C_OCRE  PV_HEX(112, 78, 44, 1)
// Os perfis e os add-ons de verdade; sem nenhum, os nomes ilustrativos da prancha.
static void pvPerfilInicial(int i, char *b, size_t n) {
  const ContaPerfil *p = perfis_item(i);
  size_t k = 1;
  b[0] = 0;
  if (!p || !p->nome[0]) return;
  while (k + 1 < n && ((unsigned char)p->nome[k] & 0xC0) == 0x80) k++;   // a primeira letra, inteira
  memcpy(b, p->nome, k); b[k] = 0;
}
static void pvN1Perfis(int parental) {
  static const char *const L[4] = { "M", "R", "J", "A" };
  const unsigned C[4] = { PV_C_ROXO, PV_C_VINHO, PV_C_VERDE, PV_C_OCRE };
  int i, real = perfis_n(), n = real > 0 ? (real < 4 ? real : 4) : 4, anel = -1;
  float x0 = 120 + 80.25f * (4 - n);
  if (parental) {
    anel = real > 0 ? 0 : 2;
    for (i = 0; i < n && real > 0; i++) { const ContaPerfil *p = perfis_item(i); if (p && p->indice == perfis_ativo()) anel = i; }
  }
  pvGradCena(PV_N1R, 0, PV_HEX(46, 36, 64, 1), PV_HEX(17, 16, 25, 1));
  for (i = 0; i < n; i++) {
    float x = x0 + 160.5f * i;
    char ini[12];
    TxtLinha t;
    pvPerfilInicial(i, ini, sizeof ini);
    t = txt_linha(TXT_VOD_28B, real > 0 && ini[0] ? ini : L[i], 243, 242, 239, 255);
    pvN1Bola(x, 202, 112, C[i]);
    if (anel == i) gfx_anel_fora((GfxRect){ x, 202, 112, 112 }, 0.5f, -1, 4, 1, 1, 1, 1);
    txt_desenhar(t, x + 56 - t.w * 0.5f, 258 - t.h * 0.5f);
  }
}
static void pvN1Addons(void) {
  static const char *const N[4] = { "AIOStreams", "Cinemeta", "OpenSubtitles", "Torrentio" };
  const unsigned C[4] = { PV_HEX(110, 48, 62, 1), PV_HEX(44, 76, 112, 1), PV_HEX(112, 94, 50, 1), PV_C_ROXO };
  int i, real = addons_n(), n = real > 0 ? (real < 4 ? real : 4) : 4;
  pvGradCena(PV_N1R, 0, PV_HEX(42, 59, 46, 1), PV_HEX(16, 24, 18, 1));
  for (i = 0; i < n; i++) {
    const char *nome = real > 0 ? addons_nome(i) : N[i];
    float y = 152 + 28.0f * (4 - n) + 56.0f * i;
    pvN1Bola(32, y, 40, C[i]);
    pvT3(TXT_VOD_22M, nome ? nome : "", 243, 242, 239, 88, y + 7, 700, 1);
  }
}
static void pvN1Guia(void) {
  int l, c;
  pvGradCena(PV_N1R, 0, PV_HEX(29, 53, 80, 1), PV_HEX(15, 27, 41, 1));
  for (l = 0; l < 5; l++) {
    float y = 68 + 75.5f * l;
    if (l == 1) gfx_cor((GfxRect){ 40, y, 158, 63 }, 12.0f / 63, GFX_TOK_RGB(NV_C_BIBLIO_ROW_SOLID), 1);
    else gfx_cor((GfxRect){ 40, y, 158, 63 }, 12.0f / 63, GFX_TOK_RGB(NV_C_SOLID_ROW_FOCUS), 1);
    gfx_cor((GfxRect){ 54, y + 11, 40, 40 }, 0.25f, 1, 1, 1, 0.10f);
    pvIc("tv-minimal-play", 63, y + 20, 22, 243, 242, 239, 0.88f);
    gfx_cor((GfxRect){ 102, y + 27, 75, 9 }, 0.5f, 1, 1, 1, l == 1 ? 0.60f : 0.50f);
    for (c = 0; c < 3; c++) {
      float x = 210 + 205.5f * c;
      gfx_cor((GfxRect){ x, y, 194, 63 }, 12.0f / 63, GFX_TOK_RGB(NV_C_HOME21_C_292B33), 0.77f);
      gfx_cor((GfxRect){ x + 16, y + 27, c ? 105 : 118, 9 }, 0.5f, 1, 1, 1, 0.50f);
    }
  }
  gfx_cor((GfxRect){ 315, 54, 3, 394 }, 0, GFX_TOK_RGB(NV_C_GLASS_FG), 0.66f);
}
static void pvN1Fileiras(int fotos) {
  static const float W[6] = { 63, 82, 31, 100, 44, 60 };
  static const char *const A[6] = { "dune-part-two-hero", "the-batman-hero", "blade-runner-2049-hero", "interstellar-hero", "past-lives-hero", "oppenheimer-poster" };
  static const char *const B[6] = { "arrival-hero", "andor-hero", "severance-hero", "interstellar-hero", "past-lives-hero", "dune-part-two-hero" };
  const unsigned C[6] = { PV_N1_1, PV_N1_2, PV_N1_3, PV_N1_4, PV_N1_5, PV_N1_6 }, D[6] = { PV_N1_4, PV_N1_5, PV_N1_6, PV_HEX(74, 46, 107, 1), PV_N1_1, PV_N1_2 };
  int i;
  float th = fotos ? 105 : 79, y1 = fotos ? 117 : 176, y2 = fotos ? 290 : 290;
  if (fotos) {
    pvImg("andor-hero", PV_N1R, 0, 1);
    gfx_cor(PV_N1R, 0, GFX_TOK_RGB(NV_C_HOME21_C_080D19), 0.85f);
  } else pvGradCena(PV_N1R, 0, PV_HEX(58, 36, 64, 1), PV_HEX(21, 16, 25, 1));
  pvT3(TXT_VOD_16M, i18n("Continuar assistindo"), 243, 242, 239, 32, fotos ? 82 : 150, 600, 0.88f);
  pvT3(TXT_VOD_16M, i18n("Em alta"), 243, 242, 239, 32, fotos ? 254 : 264, 600, 0.88f);
  for (i = 0; i < 6; i++) {
    GfxRect a = { 32 + 130.0f * i, y1, 118, th }, b = { 32 + 130.0f * i, y2, 118, th };
    if (fotos) {
      pvImg(A[i], a, 12, 1); pvImg(B[i], b, 12, 1);
      pvLinha3((GfxRect){ a.x + 8, a.y + th - 4, W[i], 4 }, 243, 242, 239);
    } else {
      pvGradCena(a, 12, C[i], pvEscuro(C[i]));
      pvGradCena(b, 12, D[i], pvEscuro(D[i]));
    }
  }
}
static void pvN1Cores(void) {
  static const unsigned C[5][3] = {
    { PV_HEX(136, 121, 175, 1), PV_HEX(79, 63, 117, 1), PV_HEX(34, 27, 52, 1) },
    { PV_HEX(196, 173, 127, 1), PV_HEX(146, 124, 77, 1), PV_HEX(85, 75, 53, 1) },
    { PV_HEX(106, 129, 179, 1), PV_HEX(48, 71, 121, 1), PV_HEX(20, 30, 54, 1) },
    { PV_HEX(175, 117, 148, 1), PV_HEX(117, 60, 90, 1), PV_HEX(52, 25, 39, 1) },
    { PV_HEX(113, 156, 129, 1), PV_HEX(56, 98, 71, 1), PV_HEX(23, 42, 30, 1) },
  };
  float ar, ag, ab;
  int i;
  ajustes_acento(&ar, &ag, &ab);
  pvGradCena(PV_N1R, 0, PV_HEX(60, 42, 85, 1), PV_HEX(27, 20, 38, 1));
  for (i = 0; i < 5; i++) {
    GfxRect r = { 53 + 152.0f * i, 132, 132, 197 };
    if (i == 1) {   // a luz do acento atras do cartaz em foco
      unsigned c = PV_HEX(ar * 255, ag * 255, ab * 255, 0);
      gfx_degrade_radial((GfxRect){ r.x - 70, r.y - 50, r.w + 140, r.h + 120 }, 0.5f, 0.5f, 0.5f, 0.5f, 3, (const float[3]){ 0.45f, 0.72f, 1 }, (const unsigned[3]){ c | 110u, c | 34u, c });
    }
    pvGrad(r, 14, 180, 3, (const float[3]){ 0, 0.5f, 1 }, C[i]);
    gfx_cor((GfxRect){ r.x + 16, r.y + 164, 81, 8 }, 0.5f, 1, 1, 1, 0.80f);
    gfx_cor((GfxRect){ r.x + 16, r.y + 178, 51, 5 }, 0.5f, 1, 1, 1, 0.50f);
  }
}
static void pvN1Notas(void) {
  const unsigned N[4] = { PV_HEX(240, 200, 72, 1), PV_HEX(232, 92, 76, 1), PV_HEX(228, 66, 80, 1), PV_HEX(86, 148, 232, 1) };
  const unsigned E[5] = { PV_HEX(78, 80, 100, 1), PV_HEX(104, 78, 100, 1), PV_HEX(126, 78, 100, 1), PV_HEX(148, 78, 98, 1), PV_HEX(172, 78, 98, 1) };
  int i;
  pvVert(PV_N1R, PV_HEX(132, 112, 172, 1), PV_HEX(20, 18, 28, 1));
  gfx_degrade(PV_N1R, 0, 1, 3, (const float[3]){ 0, 0.42f, 0.75f }, (const unsigned[3]){ PV_HEX(14, 13, 20, 0.97f), PV_HEX(14, 13, 20, 0.72f), PV_HEX(14, 13, 20, 0) });
  gfx_cor((GfxRect){ 45, 78, 276, 39 }, 0.25f, GFX_TOK_RGB(NV_C_HOME21_C_F2F2F0), 1);
  gfx_cor((GfxRect){ 45, 141, 197, 9 }, 0.5f, 1, 1, 1, 0.55f);
  gfx_cor((GfxRect){ 38, 162, 309, 39 }, 0.28f, 1, 1, 1, 0.20f);
  for (i = 0; i < 4; i++) {
    GfxRect r = { 45 + 76.0f * i, 167, 66, 29 };
    gfx_cor(r, 0.24f, ((N[i] >> 24) & 255) / 255.0f, ((N[i] >> 16) & 255) / 255.0f, ((N[i] >> 8) & 255) / 255.0f, 1);
    gfx_cor((GfxRect){ r.x + 10, r.y + 11, 32, 7 }, 0.5f, 0, 0, 0, 0.45f);
  }
  gfx_cor((GfxRect){ 45, 225, 395, 9 }, 0.5f, 1, 1, 1, 0.55f);
  gfx_cor((GfxRect){ 45, 242, 340, 9 }, 0.5f, 1, 1, 1, 0.45f);
  gfx_cor((GfxRect){ 45, 259, 217, 9 }, 0.5f, 1, 1, 1, 0.38f);
  for (i = 0; i < 5; i++) pvN1Bola(42 + 68.5f * i, 380, 53, E[i]);
}
static void pvN1Cartaz(void) {
  const unsigned C[5] = { PV_N1_1, PV_N1_2, PV_N1_3, PV_N1_4, PV_N1_5 };
  int i;
  pvGradCena(PV_N1R, 0, PV_HEX(46, 58, 74, 1), PV_HEX(16, 21, 29, 1));
  for (i = 0; i < 5; i++) {
    GfxRect r = { 60 + 150.0f * i, 157, 120, 199 };
    if (i == 2) r = (GfxRect){ 352, 144, 136, 225 };
    pvGradCena(r, 14, C[i], pvEscuro(C[i]));
  }
}
static void pvN1Diagnostico(void) {
  static const char *const P[5] = { "Manifestos, catálogos e fontes de vídeo dos add-ons", "Cada fonte de arte: TMDB, Trakt, fanart.tv e outras",
    "As mesmas artes pelo cache, com o perfil atual", "Aplica o candidato e mede as mesmas artes de novo", "Aplica só se ajudar; senão restaura o perfil anterior" };
  int i;
  pvGradCena(PV_N1R, 0, PV_HEX(36, 48, 58, 1), PV_HEX(14, 20, 23, 1));
  pvT3(TXT_VOD_20S, i18n("O diagnóstico mede, nesta ordem"), 243, 242, 239, 32, 118, 780, 1);
  for (i = 0; i < 5; i++) {
    char n[4];
    TxtLinha t;
    snprintf(n, sizeof n, "%d", i + 1);
    gfx_cor((GfxRect){ 32, 157 + 42.0f * i, 32, 32 }, 0.5f, 1, 1, 1, 0.10f);
    t = txt_linha(TXT_VOD_16S, n, 243, 242, 239, 255);
    txt_desenhar(t, 48 - t.w * 0.5f, 173 + 42.0f * i - t.h * 0.5f);
    pvT3(TXT_VOD_20R, i18n(P[i]), 243, 242, 239, 78, 161 + 42.0f * i, 740, 0.88f);
  }
  pvT3(TXT_VOD_16M, i18n("Até 3 títulos, 6 fontes e 12 imagens; até 8 minutos."), 243, 242, 239, 32, 380, 780, 0.66f);
}
// O editor do material (prancha kYCoi): uma placa do material pendente sobre a cor.
static void pvN1Material(int solido) {
  static const float P[3] = { 0, 0.55f, 1 };
  GfxRect r = { 0, 0, PV_W, 300 }, p = { 40, 40, 380, 220 };
  float br = solido ? 0.12f : 0.18f;
  gfx_degrade(r, 0, 0, 3, P, (const unsigned[3]){ PV_HEX(48, 34, 68, 1), PV_HEX(24, 18, 32, 1), PV_HEX(11, 12, 14, 1) });
  gfx_degrade_radial(r, 0.80f, 0.12f, 0.62f, 0.95f, 3, P, (const unsigned[3]){ PV_HEX(100, 48, 108, 0.96f), PV_HEX(78, 38, 86, 0.55f), PV_HEX(60, 30, 70, 0) });
  if (solido) gfx_cor(p, 24.0f / 220, GFX_TOK_RGB(NV_C_GLASS_SOLID), 1);
  else { gfx_cor(p, 24.0f / 220, GFX_TOK_RGB(NV_C_GLASS_SOLID), 0.46f); gfx_anel(p, 24.0f / 220, 1, 1, 1, 1, 0.14f); }
  pvT3(TXT_VOD_22M, pvE->val, 243, 242, 239, 64, 62, 330, 1);
  if (solido) gfx_cor((GfxRect){ 64, 103, 300, 44 }, 10.0f / 44, GFX_TOK_RGB(NV_C_SOLID_ROW_FOCUS), 1);
  else gfx_cor((GfxRect){ 64, 103, 300, 44 }, 10.0f / 44, 1, 1, 1, 0.14f);
  gfx_cor((GfxRect){ 64, 159, 240, 12 }, 0.5f, 1, 1, 1, br);
  gfx_cor((GfxRect){ 64, 183, 270, 12 }, 0.5f, 1, 1, 1, br);
}
static void pvN1Sense(void) {
  pvVert(PV_N1R, PV_HEX(16, 17, 21, 1), PV_HEX(12, 13, 16, 1));
  gfx_degrade((GfxRect){ 0, 0, PV_W, 180 }, 0, 1, 4, (const float[4]){ 0, 0.35f, 0.62f, 1 },
              (const unsigned[4]){ PV_HEX(20, 92, 98, 1), PV_HEX(26, 44, 104, 1), PV_HEX(48, 30, 98, 1), PV_HEX(82, 32, 102, 1) });
  gfx_degrade((GfxRect){ 0, 0, PV_W, 181 }, 0, 0, 2, (const float[2]){ 0, 1 }, (const unsigned[2]){ PV_HEX(16, 17, 21, 0), PV_HEX(16, 17, 21, 1) });
  pvIcSense(396, 234, 48, 1);
}
// A marca do Sense (prancha L6aDu): circulo com o canto de cima a esquerda
// quase reto e o degrade ciano, azul, violeta e rosa na diagonal. Pinta em
// colunas de meio pixel; so dentro de miniatura (pgSenseIc guarda a da lista).
static void pvIcSense(float x, float y, float lado, float a) {
  static const float T[4] = { 0.10f, 0.385f, 0.63f, 0.85f };
  const unsigned C[4] = { PV_HEX(10, 250, 255, a), PV_HEX(59, 127, 255, a), PV_HEX(140, 57, 255, a), PV_HEX(220, 76, 255, a) };
  float R = lado * 0.5f, r = lado * 0.115f, u = 0.5f, xx;
  for (xx = 0; xx < lado; xx += u) {
    float xm = xx + u * 0.5f, d = fabsf(R - xm), arco = R - sqrtf(fmaxf(0, R * R - d * d)), cima = arco, tq, bq;
    int k;
    if (xm < R) { d = r - xm; cima = d > 0 ? r - sqrtf(fmaxf(0, r * r - d * d)) : 0; }
    tq = ceilf(cima / u) * u; bq = ceilf(arco / u) * u;
    for (k = 0; k < 3; k++) {   // borda de cima, corpo, borda de baixo
      float y0 = k == 0 ? tq - u : k == 1 ? tq : lado - bq, y1 = k == 0 ? tq : k == 1 ? lado - bq : lado - bq + u;
      float cob = k == 0 ? (tq - cima) / u : k == 1 ? 1 : (bq - arco) / u, p[4];
      unsigned c[4]; int j;
      if (cob <= 0.004f || y1 <= y0) continue;
      for (j = 0; j < 4; j++) {
        float yy = y0 + (y1 - y0) * j / 3;
        p[j] = j / 3.0f; c[j] = pvStop(4, T, C, 0.5f + (xm - yy) / (2 * lado));
        c[j] = (c[j] & ~255u) | (unsigned)((c[j] & 255) * cob + 0.5f);
      }
      gfx_degrade((GfxRect){ x + xx, y + y0, u, y1 - y0 }, 0, 0, 4, p, c);
    }
  }
}

// --- A MINIATURA -------------------------------------------------------------------------
static void pcPintar(const PvEst *e);          // ajustes_pecas.inc
static unsigned pcChave(const PvEst *e);
static void pvPintar(const PvEst *e) {
  const PgPagina *p = &PG_PAGINA[e->pg > 0 && e->pg < PG_N_PAGINAS ? e->pg : 0];
  pvE = e;
  if (e->peca) { pcPintar(e); return; }
  // O miolo de 408 fica no centro de 460. Na previa curta do editor (300) o alto
  // manda: a lista e cortada embaixo, o fluxo e a remocao se apertam (pvCurto).
  pvOy = e->tipo >= PV_N21 ? 0 : e->H > PV_H21 ? (e->H - PV_H21) * 0.5f : !pvCurto() ? 0 : e->tipo == PV_FLUXO ? -43 : e->tipo == PV_REMOVER ? -40 : e->tipo == PV_LISTA ? -12 : (e->H - PV_H21) * 0.5f;
  switch (e->tipo) {
    case PV_FLUXO: pvFluxo(p); break;
    case PV_LISTA: pvLista(p); break;
    case PV_FILEIRA: pvFileira(p); break;
    case PV_CARTOES: pvCartoes(); break;
    case PV_FOTO: pvFoto(p); break;
    case PV_FOTO2: pvFoto2(p); break;
    case PV_FITA: pvFita(p); break;
    case PV_LEGENDA: pvLegenda(p); break;
    case PV_TRES: pvTres(p); break;
    case PV_CORES: pvCores(p); break;
    case PV_PLACAR: pvPlacar(p); break;
    case PV_REMOVER: pvRemover(p); break;
    case PV_LATERAL: pvLateral(p); break;
    case PV_PERFIS: pvPerfis(p); break;
    case PV_VIDRO: pvVidro(p); break;
    case PV_GRANDE: pvGrande(p); break;
    case PV_PAGINA: pvPagina(p); break;
    case PV_NOTAS: pvNotas(p); break;
    case PV_AVISO: pvAviso(p); break;
    case PV_TRAVA: pvTrava(p); break;
    case PV_A_PAUSA: pvN1Player(0); break;
    case PV_A_LEGENDA: pvN1Player(1); break;
    case PV_A_ADDONS: pvN1Addons(); break;
    case PV_A_GUIA: pvN1Guia(); break;
    case PV_A_FILEIRAS: pvN1Fileiras(0); break;
    case PV_A_CORES: pvN1Cores(); break;
    case PV_A_NOTAS: pvN1Notas(); break;
    case PV_A_CARTAZ: pvN1Cartaz(); break;
    case PV_A_PERFIS: pvN1Perfis(e->op == -3); break;
    case PV_A_DIAGNOSTICO: pvN1Diagnostico(); break;
    case PV_A_SENSE: pvN1Sense(); break;
    case PV_A_MATERIAL: pvN1Material(e->liga); break;
    case PV_A_TELA: {   // as tres telas da vitrine de Reproducao
      const unsigned G[3][2] = { { PV_HEX(110, 42, 42, 1), PV_HEX(58, 20, 20, 1) }, { PV_HEX(75, 58, 138, 1), PV_HEX(34, 26, 72, 1) }, { PV_HEX(138, 116, 72, 1), PV_HEX(67, 54, 28, 1) } };
      int k = -10 - e->op; if (k < 0 || k > 2) k = 0;
      pvGrad2(PV_N1R, 0, 160, G[k][0], G[k][1]); break;
    }
    default: pvFundoNoite(0); break;
  }
  if ((e->pg == 0 || e->H > PV_H21) && !pvSemSelo && e->H >= PV_H21)
    pvN1Selo(i18n(e->tipo == PV_A_DIAGNOSTICO || (e->tipo == PV_A_ADDONS && addons_n() == 0) ? "Prévia · como funciona" : "Prévia · como está agora"));
}
static unsigned pvMistura(unsigned h, const char *s) {
  while (s && *s) h = (h ^ (unsigned char)*s++) * 16777619u;
  return (h ^ 255u) * 16777619u;
}
static unsigned pvChaveDe(const PvEst *e) {
  char b[160];
  float ar, ag, ab;
  ajustes_acento(&ar, &ag, &ab);
  snprintf(b, sizeof b, "%d.%d.%d.%d.%d.%d.%.0f.%d.%d.%u.%d%d%d", ajustes_fundo_acento(), e->pg, e->tipo, e->op, e->fora, e->liga, e->H, (int)ajustes_idioma(),
           ajVid(), gfx_ctx_geracao(), (int)(ar * 255), (int)(ag * 255), (int)(ab * 255));
  { unsigned h = pvMistura(pvMistura(pvMistura(2166136261u, b), e->val), e->rot) + (unsigned)(e->acab * 16 + e->forma) * 2654435761u;
    int i;
    if (e->peca) { snprintf(b, sizeof b, "%d.%d.%d", e->peca, e->menu, e->opFoco); return pvMistura(h, b) ^ pcChave(e); }
    if (e->tipo == PV_A_ADDONS) for (i = 0; i < addons_n() && i < 4; i++) h = pvMistura(h, addons_nome(i));
    if (e->tipo == PV_A_PERFIS) for (i = 0; i < perfis_n() && i < 4; i++) { const ContaPerfil *p = perfis_item(i); if (p) h = pvMistura(h, p->nome) + (p->indice == perfis_ativo()); }
    return h; }
}
// Refaz a miniatura se preciso. 1 = a cena tem o que mostrar.
static int pvPrepararEsc(PvCena *c, const PvEst *e, unsigned chave, float reduz) {
  float esc = gfx_px_por_unidade() * reduz;
  int w = (int)ceilf(PV_W * esc), h = (int)ceilf(e->H * esc);
  if (c->pronta && c->chave == chave && !(c->faltas && c->idade > 0.05f)) return 1;
  if (!gfx_mini_alvo(&c->mini, w, h)) return 0;
  { int f0 = ajCenaFaltas, tp = txt_pendentes;
    float g0 = gfx_opacidade_grupo;
    ajCenaFaltas = 0; gfx_opacidade_grupo = 1;
    c->nLin = c->onda = c->zoom = c->nCont = 0; c->peca = e->peca;
    pvAlvo = c;
    gfx_mini_comecar(&c->mini, 0, e->peca ? 0 : pvTopoN1(e), esc);
    pvPintar(e);
    gfx_mini_terminar();
    pvAlvo = NULL;
    c->oy = pvOy; c->H = e->H; c->tipo = e->peca ? 1000 + e->peca : e->tipo;
    c->faltas = ajCenaFaltas + (txt_pendentes - tp); c->idade = 0; c->chave = chave; c->pronta = 1;
    ajCenaFaltas = f0; gfx_opacidade_grupo = g0; }
  return 1;
}
static int pvPreparar(PvCena *c, const PvEst *e, unsigned chave) { return pvPrepararEsc(c, e, chave, pvEsc); }
static float pvSuave(float a, float b, float x) { x = triClamp((x - a) / (b - a), 0, 1); return x * x * (3 - 2 * x); }
// A cena em (x, y): o retangulo da miniatura e o que se move por cima.
static void pvMostrar(const PvCena *c, float x, float y, float H, float raio, float a) {
  int i, red = ajustes_animacoes_reduzidas();
  float fase = fmodf(pvRelogio, 7.0f) / 7.0f, s = pvEsc;
  if (!c->pronta || a <= 0.004f) return;
  gfx_mini_desenhar(&c->mini, (GfxRect){ x, y, PV_W * s, H * s }, raio * s, a);
  for (i = 0; i < c->nLin; i++) {
    const PvLinhaViva *l = &c->lin[i];
    GfxRect r = { x + l->r.x * s, y + (l->r.y + c->oy) * s, l->r.w * s, l->r.h * s };
    float f = red ? 0 : 2.0f * (fase - 0.08f) * 1.08f, k = red ? 0 : 1 - pvSuave(6.4f / 7, 1, fase);
    pvCor3(r, r.h * 0.5f, l->cor[0], l->cor[1], l->cor[2], 0.52f * a);
    if (f > 0.01f && k > 0) { r.w *= fminf(1, f); pvCor3(r, r.h * 0.5f, l->cor[0], l->cor[1], l->cor[2], a * k); }
  }
  if (c->nCont) {   // pulsa 50% a 100% em 2,4 s
    float p = red ? 1 : 0.75f + 0.25f * sinf(fmodf(pvRelogio, 2.4f) / 2.4f * 6.2831853f);
    for (i = 0; i < c->nCont; i++) {
      GfxRect r = { x + c->cont[i].r.x * s, y + c->cont[i].r.y * s, c->cont[i].r.w * s, c->cont[i].r.h * s };
      gfx_cor(r, fminf(c->cont[i].raio * s, fminf(r.w, r.h) * 0.5f) / r.h, GFX_TOK_RGB(NV_C_ACCENT), 0.18f * p * a);   // o trecho aceso, sem contorno
    }
  }
  if (c->onda && !red) gfx_cor((GfxRect){ x + 56 * s, y + (c->onda + c->oy) * s, 738 * s, 48 * s }, 0, GFX_TOK_RGB(NV_C_HOME21_C_121926FF), a * 0.18f * (1 - cosf(1.5f * pvRelogio)));
  if (c->zoom) {
    float t = fase * 7, z = (red ? 1 : 0.78f + 0.22f * pvSuave(1, 1.55f, t) * (1 - pvSuave(6.1f, 6.75f, t))) * s;
    pvImg("blade-runner-2049-poster", (GfxRect){ x + 412 * s - 68 * z, y + (235 + c->oy) * s - 130 * z, 136 * z, 260 * z }, 14 * z, a);
  }
}
static void pvLiberar(void) {
  gfx_mini_liberar(&pvGota);
  int i;
  for (i = 0; i < 2; i++) { gfx_mini_liberar(&pvCena[i].mini); memset(&pvCena[i], 0, sizeof pvCena[i]); }
}
