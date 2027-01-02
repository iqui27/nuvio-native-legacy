// AJUSTES · RODADA 2: AS PECAS DO INSPETOR.
//
// Cada menu tem um desenho proprio em 320 x 200 que reflete os valores dele; a
// parte que a funcao em foco muda ganha um contorno. As formas sao geradas do
// prototipo (ajustes_pecas_dados.inc); aqui moram os valores, os primitivos e o
// tracador de caminhos. A peca e pintada na miniatura da previa
// (ajustes_tri_previa.inc): parada, custa um retangulo por quadro.
#include <stdarg.h>
#define PC_ARTES "ajustes/%d.%s"
enum { PC_TRI_INFANTIL = AJ_N, PC_TRI_TRAVA, PC_TRI_PIN, PC_TRI_PIN_REM, PC_TRI_ALVO, PC_TRI_TEMPO, PC_TRI_CLASSE,
       PC_TRI_BUSCA, PC_TRI_COMPRAS, PC_TRI_FILMES, PC_TRI_USB, PC_TRI_GRAVACOES };
static float pcFase = 0.3f;              // o laco de 2,4 s das pecas vivas (0..1)
static float pcK, pcX0, pcY0;            // de 320 x 200 para a miniatura
static char *novo(void) { static char b[64][512]; static unsigned n; return b[n++ % 64]; }
static int pcAlvo(int op) { return uxEditor == 1 && uxOp == op ? uxPendente : uxValorAtual(op); }
static float pcV(int op) {
  int v;
  if (op >= AJ_N) {
    int alvo = ajPenParentProfile();
    switch (op) {
      case PC_TRI_INFANTIL: return perfil_infantil_ativo() ? 1.0f : 0.0f;
      case PC_TRI_TRAVA: return pfTravado() ? 1.0f : 0.0f;
      case PC_TRI_TEMPO: case PC_TRI_CLASSE: {   // a regra guarda minutos e idade; a peca quer a posicao na lista
        const int *l = op == PC_TRI_TEMPO ? AJ_PEN_TIME : AJ_PEN_AGE;
        int i, n = op == PC_TRI_TEMPO ? 7 : 6, r = perfil_regra(alvo, op == PC_TRI_TEMPO ? PR_TEMPO : PR_IDADE);
        for (i = n - 1; i > 0 && l[i] != r; i--) { }
        return (float)i; }
      case PC_TRI_BUSCA: return perfil_regra(alvo, PR_BUSCA_LIVRE) ? 1.0f : 0.0f;
      case PC_TRI_COMPRAS: return perfil_regra(alvo, PR_COMPRAS) ? 1.0f : 0.0f;
      default: return 0.0f;
    }
  }
  v = pcAlvo(op);
  if (ajTipo(op) == AJL_TOG) return v == 0 ? 1.0f : 0.0f;
  if (OPCOES[op].tipo == OP_NUMERO) return OPCOES[op].max > OPCOES[op].min ? triClamp((float)(v - OPCOES[op].min) / (float)(OPCOES[op].max - OPCOES[op].min), 0, 1) : 0.0f;
  return OPCOES[op].tipo == OP_ESCOLHA ? (float)v : 0.0f;
}
static const char *pcX(int op) {   // o texto do valor, no idioma da tela
  char *b = novo();
  b[0] = 0;
  if (op == PC_TRI_TEMPO) snprintf(b, 512, "%d min", perfil_regra(ajPenParentProfile(), PR_TEMPO));   // a peca tira o " min" e escreve por extenso
  else if (op == PC_TRI_ALVO) { const ContaPerfil *p = perfis_item(ajPenParentProfile()); snprintf(b, 512, "%s", p && p->nome[0] ? p->nome : i18n("Perfil em uso")); }
  else if (op >= AJ_N) { }
  else if (OPCOES[op].tipo == OP_ESCOLHA || OPCOES[op].tipo == OP_NUMERO) uxValorTexto(op, pcAlvo(op), b, 512);
  else pgValorDe(op, b, 512);
  return b;
}
static const char *pcR(int op) {   // o mesmo em portugues, para comparar
  int v = op < AJ_N ? pcAlvo(op) : -1;
  if (op == AJ_LEG1_FONTE || op == AJ_LEG2_FONTE) return pcX(op);   // nome de fonte nao se traduz
  return op < AJ_N && OPCOES[op].valores && v >= 0 && v < OPCOES[op].n ? OPCOES[op].valores[v] : pcX(op);
}
#ifndef NV_ANDROID
#define AJ_BAIXAR_REGISTRO (-2)   // so existe no Android; -2 nunca esta em foco
#endif
// "Fundo na cor de destaque": o rosa dos desenhos vira a cor da pessoa.
static unsigned pcAcento(void) {
  float r, g, b;
  if (!ajustes_fundo_acento()) return NV_C_ACCENT;
  ajustes_acento(&r, &g, &b);
  return ((unsigned)(r * 255.0f + 0.5f) << 24) | ((unsigned)(g * 255.0f + 0.5f) << 16) | ((unsigned)(b * 255.0f + 0.5f) << 8) | 255u;
}
#define PC_ACENTO(token) ((token) == NV_C_ACCENT ? pcAcento() : (token))
#define PC_TEXTO_CRU
#include "ajustes_pecas_base.inc"

static unsigned pcCor(const char *n, unsigned s) {
  int i;
  for (i = 0; i < (int)(sizeof TEMA_ACENTO / sizeof *TEMA_ACENTO) && i < (int)(sizeof V_TEMA / sizeof *V_TEMA); i++) if (V_TEMA[i] && !strcmp(V_TEMA[i], n) && TEMA_ACENTO[i].fill) return TEMA_ACENTO[i].fill;
  return s;
}
static unsigned pcCorLeg(const char *n, unsigned s) {
  int i;
  for (i = 0; i < VIDEO_LEG_NCORES; i++) if (!strcmp(VIDEO_LEG_CORES_PT[i], n)) return video_legenda_borda_rgb((i + 1) % VIDEO_LEG_NCORES);
  return s;
}

// --- FORMAS --------------------------------------------------------------------------
#define PC_RGB(c) (((c) >> 16) & 255u) / 255.0f, (((c) >> 8) & 255u) / 255.0f, ((c) & 255u) / 255.0f
static float pcGesto = -1;   // >= 0: segundos do gesto; cada forma balanca 30 ms depois da anterior
static int pcGestoN;
static GfxRect pcCaixa(float x, float y, float w, float h) {
  GfxRect r = { pcX0 + x * pcK, pcY0 + y * pcK, w * pcK, h * pcK };
  if (pcGesto >= 0) {
    float q = pcGesto - 0.05f - 0.03f * (float)pcGestoN++;
    if (q > 0) { float s = sinf(q * 13) * expf(-3.4f * q), dw = r.w * 0.10f * s, dh = r.h * 0.28f * s; r.x -= dw * 0.5f; r.w += dw; r.y -= dh * 0.5f; r.h += dh; }
  }
  return r;
}
// A peca e pintada duas vezes: a primeira so mede (pcMede), a segunda desenha. Com as
// medidas de verdade, na lingua da tela, o texto para antes do vizinho e o contorno
// abraca o que esta dentro dele, centralizado.
typedef struct { char k; float x0, y0, x1, y1; } PcEl;
static PcEl pcEl[240];
static struct { float x, y, w, h, r; } pcZs[PV_CONT_MAX];
static int pcNEl, pcNZs, pcMede;
static int pcAnota(char k, float x, float y, float w, float h, float o) {   // 1 = so medindo
  if (pcMede && o > 0.02f && pcNEl < (int)(sizeof pcEl / sizeof *pcEl)) pcEl[pcNEl++] = (PcEl){ k, x, y, x + w, y + h };
  return pcMede;
}
static float pcVizinho(float x, float y, float h, float lim) {   // onde comeca o proximo na mesma linha
  int i;
  for (i = 0; i < pcNEl; i++) {
    const PcEl *e = &pcEl[i];
    float cy = (e->y0 + e->y1) * 0.5f;
    if (e->k == 'r' || e->x0 < x + 6.0f || cy < y || cy > y + h) continue;
    if (e->x0 - 5.0f < lim) lim = e->x0 - 5.0f;
  }
  return lim;
}
static float pcRaio(GfxRect q, float r) { return fminf(r * pcK, fminf(q.w, q.h) * 0.5f) / q.h; }
static int pcDiscoAgora;
static void pcRet(float x, float y, float w, float h, float r, unsigned c, float o) {
  GfxRect q = pcCaixa(x, y, w, h);
  if (pcAnota(pcDiscoAgora ? 'c' : 'r', x, y, w, h, o)) return;
  if (o > 0.004f && q.w > 0.05f && q.h > 0.05f) gfx_cor(q, pcRaio(q, r), PC_RGB(c), fminf(o, 1));
}
static void pcBorda(float x, float y, float w, float h, float r, unsigned c, float e, float o) {
  GfxRect q = pcCaixa(x - e * 0.5f, y - e * 0.5f, w + e, h + e);
  if (pcAnota('r', x, y, w, h, o)) return;
  if (o > 0.004f) gfx_anel(q, pcRaio(q, r + e * 0.5f), e * pcK, PC_RGB(c), fminf(o, 1));
}
static void pcDisco(float x, float y, float r, unsigned c, float o) { pcDiscoAgora = 1; pcRet(x - r, y - r, 2 * r, 2 * r, r, c, o); pcDiscoAgora = 0; }
static void pcLuz(float x, float y, float r, unsigned c, float o) {   // mancha difusa num emblema (64 x 40)
  GfxRect q = pcCaixa(0, 0, 64, 40);
  if (pcAnota('c', x - r, y - r, 2 * r, 2 * r, o) || o <= 0.004f) return;
  gfx_luz_canto(q, 0, x * pcK, y * pcK, r * pcK, PC_RGB(c), o);
}
static void pcDegrade(float x, float y, float w, float h, float r, unsigned c) {   // da cor apagada a cheia
  if (pcAnota('r', x, y, w, h, 1)) return;
  gfx_degrade(pcCaixa(x, y, w, h), r * pcK, 1, 2, (const float[2]){ 0, 1 }, (const unsigned[2]){ (c << 8) | 0x14u, (c << 8) | 0xF0u });
}
static void pcLogo(float x, float y, float z, int logo, float o) {   // a marca de verdade
  if (!pcAnota('i', x, y, z, z, o) && o > 0.004f && !logoapp_miniatura(logo, pcCaixa(x, y, z, z), 1, o)) ajCenaFaltas++;   // sem a imagem, pinta outra vez
}
static void pcAnel(float x, float y, float r, unsigned c, float e, float o) { pcBorda(x - r, y - r, 2 * r, 2 * r, r, c, e, o); }
static void pcArte(float x, float y, float w, float h, float r, int n, float o, int cabe) {
  char rel[48], p[1100];
  GfxRect q = pcCaixa(x, y, w, h);
  if (pcAnota('i', x, y, w, h, o) || o <= 0.004f) return;
  snprintf(rel, sizeof rel, PC_ARTES, n, n >= 9 && n <= 11 ? "png" : "jpg");
  gfx_arte_caminho(rel, p, sizeof p);
  if (cabe) ajLogo(p, q.x, q.y, q.w, q.h, fminf(o, 1)); else ajImg(p, q, r * pcK, fminf(o, 1));
}
// Num emblema (pintado uma vez so) o icone nao pode sair apagado nem pela metade: sem a
// textura, o emblema espera e tenta de novo; com ela, sai direto, sem o acender gradual.
static int emPintando, emFalta;
static void pcIcone(const char *n, float x, float y, float z, unsigned c, float o) {
  if (pcAnota('g', x, y, z, z, o)) return;
  if (emPintando && strcmp(n, "aj_smartphone")) {
    char rel[96], p[1100];
    GLuint t;
    snprintf(rel, sizeof rel, "icones/%s.png", n);
    gfx_arte_caminho(rel, p, sizeof p);
    if (!(t = tex_obter_larg(p, z * pcK))) { emFalta = 1; return; }
    gfx_tex_aspect_atual = 0;
    gfx_rect((GfxRect){ pcX0 + x * pcK, pcY0 + y * pcK, z * pcK, z * pcK }, t, GFX_MARCA, 0, 0, 0, 0, PC_RGB(c), fminf(o, 1));
    return;
  }
  if (o > 0.004f) pvIc(n + 3, pcX0 + x * pcK, pcY0 + y * pcK, z * pcK, (int)((c >> 16) & 255u), (int)((c >> 8) & 255u), (int)(c & 255u), fminf(o, 1));
}
// O estilo de texto mais perto do corpo e do peso pedidos.
static TxtEstilo pcEstilo(float px, int peso) {
  static const struct { short px, peso, e; } E[] = {
    { 13, 500, TXT_PAPEL_MIN }, { 13, 700, TXT_PAPEL_MIN }, { 15, 500, TXT_VOD_15M }, { 15, 600, TXT_VOD_15S }, { 15, 700, TXT_VOD_15B },
    { 16, 500, TXT_VOD_16M }, { 16, 600, TXT_VOD_16S }, { 16, 700, TXT_VOD_16B }, { 18, 500, TXT_VOD_18M }, { 18, 600, TXT_VOD_18S }, { 18, 700, TXT_VOD_18B },
    { 20, 500, TXT_VOD_20M }, { 20, 600, TXT_VOD_20S }, { 21, 500, TXT_VOD_21M }, { 21, 600, TXT_VOD_21S }, { 21, 700, TXT_VOD_21B },
    { 22, 500, TXT_VOD_22M }, { 22, 600, TXT_VOD_22S }, { 22, 700, TXT_VOD_22B }, { 23, 500, TXT_VOD_23M }, { 24, 700, TXT_VOD_24B }, { 26, 700, TXT_VOD_26B },
    { 28, 700, TXT_VOD_28B }, { 31, 700, TXT_VOD_31B }, { 32, 700, TXT_VOD_32B }, { 34, 700, TXT_VOD_34B }, { 38, 700, TXT_VOD_38B }, { 40, 700, TXT_VOD_40B }, { 52, 700, TXT_VOD_52B },
    { 60, 700, TXT_VOD_60B }, { 68, 700, TXT_VOD_68B }, { 110, 700, TXT_AJ_NUM110 },
  };
  int i, m = 0;
  float d, melhor = 1e9f;
  for (i = 0; i < (int)(sizeof E / sizeof *E); i++) {
    d = fabsf(E[i].px - px) + fabsf((float)(E[i].peso - peso)) * 0.012f;
    if (d < melhor) { melhor = d; m = i; }
  }
  return (TxtEstilo)E[m].e;
}
static void pcTexto(float x, float y, float w, const char *s, float z, unsigned c, float o, int peso, int al, const char *fonte) {
  // A traducao pode passar da caixa do desenho: encolhe ate 3/4 e so entao corta.
  float maxW = al == 0 ? fminf(w + 4.0f, 314.0f - x) : al == 1 ? fminf(w + 8.0f, 2.0f * fminf(x + w * 0.5f, 320.0f - x - w * 0.5f) - 4.0f) : x + w - 6.0f, tx, px = z * pcK;
  int i, fam = -1;
  TxtEstilo e;
  TxtLinha l;
  if (!s || !s[0] || o <= 0.004f) return;
  e = pcEstilo(px, peso);
  for (i = 1; fonte && i < TXT_FAMILIA_N; i++) if (!strcmp(fonte, TXT_FAMILIAS_PT[i])) fam = i;
  if (al != 0 && maxW < w) maxW = w;
  { float larg = (float)txt_largura_familia(e, s, fam > 0 ? (TxtFamilia)fam : txt_fonte_interface());
    if (!pcMede && al == 0) maxW = fmaxf(14.0f, pcVizinho(x, y, z * 1.2f, x + maxW) - x);
    if (larg > maxW * pcK) e = pcEstilo(px * fmaxf(0.75f, maxW * pcK / larg), peso); }
  l = fam > 0 ? txt_linha_corta_familia(e, s, 255, 255, 255, 255, maxW * pcK, (TxtFamilia)fam) : txt_linha_corta_bruta(e, s, 255, 255, 255, 255, maxW * pcK);
  if (pcAnota('t', al == 0 ? x : al == 1 ? x + w * 0.5f - l.w / pcK * 0.5f : x + w - l.w / pcK, y + z * 0.12f, l.w / pcK, z * 0.97f, o)) return;
  tx = pcX0 + (al == 0 ? x * pcK : al == 1 ? (x + w * 0.5f) * pcK - l.w * 0.5f : (x + w) * pcK - l.w);
  txt_desenhar_tom(l, tx, pcY0 + (y + z * 0.605f) * pcK - l.h * 0.5f, PC_RGB(c), fminf(o, 1));
}
static void pcZ(float x, float y, float w, float h, float r) {   // desenhado vivo, fora da miniatura
  if (!pcMede || pcNZs >= PV_CONT_MAX) return;
  pcZs[pcNZs].x = x; pcZs[pcNZs].y = y; pcZs[pcNZs].w = w; pcZs[pcNZs].h = h; pcZs[pcNZs++].r = r;
}
static void pcContornos(void) {   // depois da segunda pintura
  PvCena *a = pvAlvo;
  int i, k;
  for (k = 0; a && k < pcNZs && a->nCont < PV_CONT_MAX; k++) {
    float x = pcZs[k].x, y = pcZs[k].y, w = pcZs[k].w, h = pcZs[k].h, x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f, r = pcZs[k].r;
    for (i = 0; i < pcNEl; i++) {
      const PcEl *e = &pcEl[i];
      float ew = e->x1 - e->x0, eh = e->y1 - e->y0, cx = e->k == 't' ? fmaxf(e->x0, fminf(e->x1, x + w * 0.5f)) : (e->x0 + e->x1) * 0.5f, cy = (e->y0 + e->y1) * 0.5f;
      if (cx < x - 2 || cx > x + w + 2 || cy < y - 1 || cy > y + h + 1 || eh > h * 1.25f || (e->k != 't' && ew > w * 1.15f)) continue;
      x0 = fminf(x0, e->x0); y0 = fminf(y0, e->y0); x1 = fmaxf(x1, e->x1); y1 = fmaxf(y1, e->y1);
    }
    if (x1 > x0 && (x1 - x0) * (y1 - y0) > 0.3f * w * h) { x = x0; y = y0; w = x1 - x0; h = y1 - y0; }
    x -= 5.0f; y -= 4.0f; w += 10.0f; h += 8.0f;
    if (x < 3) { w -= 3 - x; x = 3; }
    if (y < 3) { h -= 3 - y; y = 3; }
    if (x + w > 317) w = 317 - x;
    if (y + h > 197) h = 197 - y;
    a->cont[a->nCont].r = pcCaixa(x, y, w, h);
    a->cont[a->nCont++].raio = fminf(r + 4.0f, h * 0.5f) * pcK;
  }
}

// --- CAMINHOS ------------------------------------------------------------------------
// M L H V C Q A Z (e minusculas), achatados em segmentos. A cobertura de cada ponto
// e calculada na CPU, uma vez por pintura, e vira uma textura do tamanho do traco.
enum { PC_SEG = 420 };
typedef struct { float a[2], b[2]; } PcSeg;
static PcSeg pcSeg[PC_SEG]; static int pcNSeg;
static void pcLiga(float *p, float x, float y) {
  if (pcNSeg < PC_SEG) { pcSeg[pcNSeg].a[0] = p[0]; pcSeg[pcNSeg].a[1] = p[1]; pcSeg[pcNSeg].b[0] = x; pcSeg[pcNSeg++].b[1] = y; }
  p[0] = x; p[1] = y;
}
static void pcCurva(float *p, float x1, float y1, float x2, float y2, float x, float y) {
  float x0 = p[0], y0 = p[1], d = fabsf(x1 - x0) + fabsf(y1 - y0) + fabsf(x2 - x1) + fabsf(y2 - y1) + fabsf(x - x2) + fabsf(y - y2);
  int i, n = (int)triClamp(d * pcK / 7.0f, 4, 40);
  for (i = 1; i <= n; i++) {
    float t = (float)i / n, u = 1 - t, a = u * u * u, b = 3 * u * u * t, c = 3 * u * t * t, e = t * t * t;
    pcLiga(p, a * x0 + b * x1 + c * x2 + e * x, a * y0 + b * y1 + c * y2 + e * y);
  }
}
static void pcArco(float *p, float r, int grande, int sentido, float x, float y) {   // rx = ry, sem giro
  float dx = (p[0] - x) * 0.5f, dy = (p[1] - y) * 0.5f, d2 = dx * dx + dy * dy, k, cx, cy, a0, a1;
  int i, n;
  if (d2 < 1e-6f || r <= 0) return;
  if (r * r < d2) r = sqrtf(d2);
  k = sqrtf(fmaxf(0, (r * r - d2) / d2)) * (grande != sentido ? 1.0f : -1.0f);
  cx = (p[0] + x) * 0.5f + k * dy; cy = (p[1] + y) * 0.5f - k * dx;
  a0 = atan2f(p[1] - cy, p[0] - cx); a1 = atan2f(y - cy, x - cx);
  if (sentido && a1 < a0) a1 += 6.2831853f;
  if (!sentido && a1 > a0) a1 -= 6.2831853f;
  n = (int)triClamp(fabsf(a1 - a0) * r * pcK / 7.0f, 4, 64);
  for (i = 1; i <= n; i++) { float a = a0 + (a1 - a0) * i / n; pcLiga(p, cx + r * cosf(a), cy + r * sinf(a)); }
}
static float pcNum(const char **s) {
  char *f;
  float v;
  while (**s == ' ' || **s == ',') (*s)++;
  v = strtof(*s, &f);
  *s = f;
  return v;
}
static void pcLer(const char *s) {
  float p[2] = { 0, 0 }, ini[2] = { 0, 0 };
  char c = 0;
  pcNSeg = 0;
  while (*s) {
    int rel;
    float ox, oy;
    while (*s == ' ' || *s == ',') s++;
    if (!*s) break;
    if (isalpha((unsigned char)*s)) c = *s++;
    else if (c == 'M') c = 'L'; else if (c == 'm') c = 'l'; else if (!c || c == 'Z' || c == 'z') break;
    rel = c >= 'a'; ox = rel ? p[0] : 0; oy = rel ? p[1] : 0;
    switch (toupper((unsigned char)c)) {
      case 'M': p[0] = ini[0] = ox + pcNum(&s); p[1] = ini[1] = oy + pcNum(&s); break;
      case 'L': { float x = ox + pcNum(&s); pcLiga(p, x, oy + pcNum(&s)); break; }
      case 'H': pcLiga(p, ox + pcNum(&s), p[1]); break;
      case 'V': pcLiga(p, p[0], oy + pcNum(&s)); break;
      case 'C': { float q[6]; int i; for (i = 0; i < 6; i++) q[i] = (i & 1 ? oy : ox) + pcNum(&s); pcCurva(p, q[0], q[1], q[2], q[3], q[4], q[5]); break; }
      case 'Q': { float q[4]; int i; for (i = 0; i < 4; i++) q[i] = (i & 1 ? oy : ox) + pcNum(&s);
        pcCurva(p, p[0] + (q[0] - p[0]) * 2 / 3, p[1] + (q[1] - p[1]) * 2 / 3, q[2] + (q[0] - q[2]) * 2 / 3, q[3] + (q[1] - q[3]) * 2 / 3, q[2], q[3]); break; }
      case 'A': { float r = pcNum(&s), x; int g, t; pcNum(&s); pcNum(&s); g = pcNum(&s) != 0; t = pcNum(&s) != 0; x = ox + pcNum(&s); pcArco(p, r, g, t, x, oy + pcNum(&s)); break; }
      case 'Z': pcLiga(p, ini[0], ini[1]); break;
      default: return;
    }
  }
}
// Estampa a cobertura (0..255) de um retangulo de w x h unidades da miniatura.
static void pcEstampar(const unsigned char *cob, int w, int h, float x, float y, unsigned c, float o) {
  unsigned char *px = malloc((size_t)w * h * 4);
  GLuint t;
  int i;
  if (!px) return;
  for (i = 0; i < w * h; i++) { px[i * 4] = (c >> 16) & 255; px[i * 4 + 1] = (c >> 8) & 255; px[i * 4 + 2] = c & 255; px[i * 4 + 3] = (unsigned char)(cob[i] * fminf(o, 1) + 0.5f); }
  t = gfx_tex_rgba_criar(w, h, px);
  free(px);
  if (!t) return;
  gfx_rect((GfxRect){ x, y, (float)w, (float)h }, t, GFX_TEXTO, 0, 0, 0, 0, 1, 1, 1, 1);
  gfx_ambiente_descarregar();
  gfx_tex_rgba_destruir(t);
}
static int pcLimites(float folga, int *x0, int *y0, int *w, int *h) {   // em unidades da miniatura
  float a = 1e9f, b = 1e9f, c = -1e9f, d = -1e9f;
  int i, j;
  for (i = 0; i < pcNSeg; i++) for (j = 0; j < 2; j++) {
    float *q = j ? pcSeg[i].b : pcSeg[i].a;
    q[0] = pcX0 + q[0] * pcK; q[1] = pcY0 + q[1] * pcK;
    a = fminf(a, q[0]); b = fminf(b, q[1]); c = fmaxf(c, q[0]); d = fmaxf(d, q[1]);
  }
  if (!pcNSeg) return 0;
  *x0 = (int)floorf(a - folga); *y0 = (int)floorf(b - folga);
  *w = (int)ceilf(c + folga) - *x0; *h = (int)ceilf(d + folga) - *y0;
  return *w > 0 && *h > 0 && *w <= 1024 && *h <= 1024;
}
static void pcTraco(const char *d, unsigned c, float e, float o) {
  if (pcMede) return;
  float m = e * pcK * 0.5f;
  int x0, y0, w, h, i, x, y;
  unsigned char *cob;
  if (o <= 0.004f) return;
  pcLer(d);
  if (!pcLimites(m + 1.5f, &x0, &y0, &w, &h) || !(cob = calloc((size_t)w * h, 1))) return;
  for (i = 0; i < pcNSeg; i++) {
    float ax = pcSeg[i].a[0] - x0, ay = pcSeg[i].a[1] - y0, bx = pcSeg[i].b[0] - x0, by = pcSeg[i].b[1] - y0, vx = bx - ax, vy = by - ay, l2 = vx * vx + vy * vy;
    int xa = (int)fmaxf(0, fminf(ax, bx) - m - 1), xb = (int)fminf((float)w - 1, fmaxf(ax, bx) + m + 1), ya = (int)fmaxf(0, fminf(ay, by) - m - 1), yb = (int)fminf((float)h - 1, fmaxf(ay, by) + m + 1);
    for (y = ya; y <= yb; y++) for (x = xa; x <= xb; x++) {
      float px = x + 0.5f - ax, py = y + 0.5f - ay, t = l2 > 0 ? triClamp((px * vx + py * vy) / l2, 0, 1) : 0, dx = px - vx * t, dy = py - vy * t, k = m + 0.5f - sqrtf(dx * dx + dy * dy);
      unsigned char v = k >= 1 ? 255 : k <= 0 ? 0 : (unsigned char)(k * 255);
      if (v > cob[y * w + x]) cob[y * w + x] = v;
    }
  }
  pcEstampar(cob, w, h, (float)x0, (float)y0, c, o);
  free(cob);
}
static void pcArea(const char *d, unsigned c, float o) {   // preenchida: 4 linhas por ponto, borda exata em x
  if (pcMede) return;
  int x0, y0, w, h, i, j, k, y, n;
  float *lin;
  unsigned char *cob;
  if (o <= 0.004f) return;
  pcLer(d);
  if (!pcLimites(1, &x0, &y0, &w, &h)) return;
  cob = calloc((size_t)w * h, 1); lin = calloc((size_t)w, sizeof *lin);
  for (y = 0; cob && lin && y < h; y++) {
    memset(lin, 0, (size_t)w * sizeof *lin);
    for (k = 0; k < 4; k++) {
      float yy = y0 + y + (k + 0.5f) / 4, xs[48];
      signed char s[48];
      int volta = 0;
      for (n = i = 0; i < pcNSeg && n < 48; i++) {
        const float *a = pcSeg[i].a, *b = pcSeg[i].b;
        if ((a[1] <= yy) == (b[1] <= yy)) continue;
        { float x = a[0] + (b[0] - a[0]) * (yy - a[1]) / (b[1] - a[1]) - x0; signed char q = b[1] > a[1] ? 1 : -1;
          for (j = n++; j > 0 && xs[j - 1] > x; j--) { xs[j] = xs[j - 1]; s[j] = s[j - 1]; }
          xs[j] = x; s[j] = q; }
      }
      for (i = 0; i + 1 < n; i++) {
        volta += s[i];
        if (volta) for (j = (int)fmaxf(0, floorf(xs[i])); j < w && j < xs[i + 1]; j++) lin[j] += fmaxf(0, fminf(j + 1.0f, xs[i + 1]) - fmaxf((float)j, xs[i])) * 0.25f;
      }
    }
    for (j = 0; j < w; j++) cob[y * w + j] = (unsigned char)(fminf(lin[j], 1) * 255 + 0.5f);
  }
  if (cob && lin) pcEstampar(cob, w, h, (float)x0, (float)y0, c, o);
  free(cob); free(lin);
}
#include "ajustes_pecas_dados.inc"

// --- QUAL PECA, E QUANDO REPINTAR ------------------------------------------------------
static int pcAchar(const char *nome) {
  int i;
  for (i = 0; nome && nome[0] && i < (int)(sizeof PECAS / sizeof *PECAS); i++) if (!strcmp(PECAS[i].nome, nome)) return i + 1;
  return 0;
}
static int pcParental(int pin) {
  int i;
  for (i = 0; i < (int)(sizeof PECAS / sizeof *PECAS); i++) if (PECAS[i].pintar == (pin ? pc_pin : pc_limites)) return i + 1;
  return 0;
}
// A peca do menu a que o item pertence; num submenu de grupos, a do primeiro grupo que aparece.
static int pcDoItem(int item, int *menu) {
  int i = item;
  if (item < 0 || item >= AJ_N_TELA) return 0;
  if (TELA[i].tipo == IT_SUB) { for (i++; i < AJ_N_TELA && paiDoItem[i] == item && !(TELA[i].tipo == IT_ROT && visivel(i)); i++) { } if (i >= AJ_N_TELA || paiDoItem[i] != item) return 0; }
  else while (i > 0 && TELA[i].tipo == IT_OPC) i--;
  if (TELA[i].tipo != IT_ROT) return 0;
  *menu = i;
  return pcAchar(TELA[i].peca);
}
static unsigned pcChave(const PvEst *e) {   // muda quando algo que a peca mostra muda
  unsigned h = 2166136261u;
  int i;
  for (i = e->menu + 1; i < AJ_N_TELA && TELA[i].tipo == IT_OPC; i++) {
    char b[32];
    snprintf(b, sizeof b, "%d.%d", TELA[i].op, pcAlvo(TELA[i].op));
    h = pvMistura(h, b);
    if (OPCOES[TELA[i].op].tipo != OP_ESCOLHA) h = pvMistura(h, pcX(TELA[i].op));
  }
  if (e->menu < 0) { float s = 0; for (i = PC_TRI_INFANTIL; i <= PC_TRI_COMPRAS; i++) s = s * 7 + pcV(i); h ^= (unsigned)s * 2654435761u; }
  return h;
}
static void pcPintar(const PvEst *e) {
  float H = e->H;
  pcK = fminf(PV_W / 320.0f, H / 200.0f);
  pcX0 = (PV_W - 320.0f * pcK) * 0.5f; pcY0 = (H - 200.0f * pcK) * 0.5f;
  pvOy = 0;
  gfx_degrade((GfxRect){ 0, 0, PV_W, H }, 0, 0, 2, (const float[2]){ 0, 1 }, (const unsigned[2]){ NV_C_AJ_PECA_FUNDO_1, NV_C_AJ_PECA_FUNDO_2 });
  pcFocoOp = e->opFoco;
  pcNEl = pcNZs = 0; pcMede = 1; PECAS[e->peca - 1].pintar();
  pcMede = 0; PECAS[e->peca - 1].pintar();
  pcContornos();
}

// --- EMBLEMAS ----------------------------------------------------------------------------
// O desenho pequeno de cada menu (64 x 40). Sao 5 a 15 formas: cada um e pintado uma vez
// numa miniatura, no preparo do quadro, e depois custa um retangulo.
#define EM_N 72
static struct { GfxMini m; int id; short w; unsigned ger, uso; float a; } emCache[EM_N];
static struct { int id; short w; } emPede[8];
static int emNPede;
static unsigned emRelogio;
static int rpEmblema(int op, int i);
static int emDoItem(int i) {
  const char *p = TELA[i].peca;
  int k;
  if (TELA[i].tipo == IT_SUB) for (k = i + 1; k < AJ_N_TELA && paiDoItem[k] == i; k++) if (TELA[k].tipo == IT_ROT && TELA[k].peca && TELA[k].peca[0]) { p = TELA[k].peca; break; }
  // Reaproveita o desenho da escolha para mostrar o lado atual no menu fechado.
  if (p && !strcmp(p, "revela")) {
    static int ic[2];
    int lado = pcAlvo(AJ_PLR_BOTOES_LADO) == 1;
    if (!ic[lado]) ic[lado] = rpEmblema(AJ_PLR_BOTOES_LADO, lado);
    return ic[lado];
  }
  for (k = 0; p && p[0] && k < (int)(sizeof EMBLEMAS / sizeof *EMBLEMAS); k++) if (!strcmp(EMBLEMAS[k].nome, p)) return k + 1;
  return 0;
}
static void emPreparar(void) {   // fora da tela, antes do primeiro retangulo do quadro
  int i, k, v;
  float g0 = gfx_opacidade_grupo, esc = gfx_px_por_unidade();
  emRelogio++;
  { static unsigned cor; unsigned c = pcAcento();   // a cor mudou: os guardados nao servem mais
    if (c != cor) { cor = c; for (k = 0; k < EM_N; k++) emCache[k].id = 0; } }
  for (i = 0; i < emNPede; i++) {
    float w = (float)emPede[i].w, h = w * 0.625f;
    for (v = 0, k = 1; k < EM_N; k++) if (!emCache[k].id || (emCache[v].id && emCache[k].uso < emCache[v].uso)) v = k;
    if (!gfx_mini_alvo(&emCache[v].m, (int)ceilf(w * esc), (int)ceilf(h * esc))) break;
    gfx_opacidade_grupo = 1;
    gfx_mini_comecar(&emCache[v].m, 0, 0, esc);
    pcK = w / 64.0f; pcX0 = pcY0 = 0; pvAlvo = NULL;
    gfx_degrade((GfxRect){ 0, 0, w, h }, 0, 0, 2, (const float[2]){ 0, 1 }, (const unsigned[2]){ NV_C_AJ_EMBLEMA_1, NV_C_AJ_EMBLEMA_2 });
    pcNEl = 0; emPintando = 1; emFalta = 0; EMBLEMAS[emPede[i].id - 1].pintar(); emPintando = 0;
    gfx_mini_terminar();
    if (emFalta) { emCache[v].id = 0; continue; }   // quem o mostra pede outra vez no proximo quadro
    emCache[v].id = emPede[i].id; emCache[v].w = emPede[i].w; emCache[v].ger = gfx_ctx_geracao(); emCache[v].uso = emRelogio; emCache[v].a = 0;
  }
  gfx_opacidade_grupo = g0;
  emNPede = 0;
}
static void emDesenhar(int id, GfxRect r, float raio, float a) {
  short w = r.w > 70.0f ? 96 : r.w == 64.0f ? 64 : 48;   // 64: os valores de uma escolha aberta. Multiplos de 8: a altura (5/8) da pixel inteiro
  int k;
  if (a <= 0.004f || r.w < 4.0f) return;
  for (k = 0; k < EM_N; k++) if (id && emCache[k].id == id && emCache[k].w == w && emCache[k].ger == gfx_ctx_geracao()) break;
  if (k < EM_N) {
    emCache[k].uso = emRelogio;
    emCache[k].a = ajustes_animacoes_reduzidas() ? 1.0f : fminf(1.0f, emCache[k].a + 0.2f);
    if (emCache[k].a < 1.0f) ajNeutro(r, raio, 0.07f, AJ_CHIP_SOL, a);
    gfx_mini_desenhar(&emCache[k].m, r, raio, a * emCache[k].a);
    return;
  }
  ajNeutro(r, raio, 0.07f, AJ_CHIP_SOL, a);
  if (!id) return;
  for (k = 0; k < emNPede; k++) if (emPede[k].id == id && emPede[k].w == w) return;
  if (emNPede < 8) { emPede[emNPede].id = id; emPede[emNPede++].w = w; }
}
// DAR UM GESTO: ao ganhar o foco a miniatura balanca uma vez, por 1,5 s, desenhada viva.
// 0 = parada: quem chama desenha a guardada.
static int emGesto(int id, GfxRect r, float raio, float a, int dono) {
  static int de = -1;
  static Uint32 em;
  Uint32 ja = SDL_GetTicks();
  float t, k0 = pcK, x0 = pcX0, y0 = pcY0, g0 = gfx_opacidade_grupo;
  if (de != dono) { de = dono; em = ja; }
  t = (float)(ja - em) / 1000.0f;
  if (!id || t > 1.5f || ajustes_animacoes_reduzidas() || gfx_efeitos_leves()) return 0;
  gfx_degrade(r, raio, 0, 2, (const float[2]){ 0, 1 }, (const unsigned[2]){ (NV_C_AJ_EMBLEMA_1 & ~255u) | (unsigned)(255 * a), (NV_C_AJ_EMBLEMA_2 & ~255u) | (unsigned)(255 * a) });
  gfx_opacidade_grupo = g0 * a;
  pcK = r.w / 64.0f; pcX0 = r.x; pcY0 = r.y; pvAlvo = NULL; pcNEl = 0;
  pcGesto = t; pcGestoN = 0; emPintando = 1;
  EMBLEMAS[id - 1].pintar();
  emPintando = 0; pcGesto = -1;
  pcK = k0; pcX0 = x0; pcY0 = y0; gfx_opacidade_grupo = g0;
  return 1;
}
static void emLiberar(void) {
  int k;
  for (k = 0; k < EM_N; k++) { gfx_mini_liberar(&emCache[k].m); memset(&emCache[k], 0, sizeof emCache[k]); }
  emNPede = 0;
}
