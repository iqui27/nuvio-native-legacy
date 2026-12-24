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

#include "detail_troca.inc"
#include "movfoco.h"

#define FC_TXT_X   576.0f     // coluna de texto ao lado do cartaz
#define FC_FILA_X 1280.0f     // fila / coluna da direita
#define FC_FIM    1800.0f     // margem direita (120 da borda)
#define FC_GR_COLS 6
#define FC_GR_PASSO_X 285.0f
#define FC_GR_W 256.0f
#define FC_GR_H 384.0f
#define FC_GR_Y 276.0f
#define FC_GR_PASSO_Y 541.0f

static int   fcZona = 1, fcCol, fcAcao, fcPapel, fcAtual = -1, fcAnt = -1;
static int   fcOrd[FM_MAX], fcNo;           // sequencia da Historia (por data)
static long  fcPessoa = -1;
static CbTroca fcTxt = CB_TROCA_PRONTA;     // o texto do titulo: fcAnt sai, fcAtual entra
static float fcAbaT = 10.0f;                // segundos desde a troca de aba/filtro
static float fcAbaDe = 1.0f;                // quanto a aba que sai ja aparecia
static int   fcSaindo;                      // desenhando a aba que sai: tudo ja entrou
static float fcBotX, fcBotV; static int fcBotPronto;     // bolinha da regua
static float fcFila, fcFilaV;               // a fila corre (M-14): soma um passo por toque
// M-14: o cartaz novo cresce por mola ($motion-glide-w); o fundo cruza por
// mola ($motion-veil-k) a partir de 120 ms. Cada um cruza do que ESTA na tela
// para o titulo em foco, e com a tecla presa os dois esperam ela parar.
static int   fcCz = -1, fcCzAnt = -1, fcFu = -1, fcFuAnt = -1, fcFuPronto = 1, fcSegura;
static float fcCartazK = 1.0f, fcCartazV, fcFundoK = 1.0f;
static float fcPasso = 10.0f;               // segundos desde o ultimo passo na Historia
// A grade de antes do filtro (ou da aba), enquanto some.
static int   fcGrAnt[FM_MAX], fcGrAntN, fcGrAntPapel;
static float fcGrAntRol;
#define FC_SAI_S    (CB_TROCA_SAI_MS / 1000.0f)   // o conteudo antigo some neste tempo
#define FC_CHEGA_S  0.05f                   // e o novo comeca aqui
static float fcTrilha, fcTrilhaV;           // Conquistas: a regua enche (M-15)
static int   fcColGr;                       // ultimo cartao antes de Outros papeis
static float fcRolar, fcRolarV;             // grade
// Conquistas: fila de cartazes navegavel (zona 7). fcCqCol e a posicao na
// fila mostrada; -1 = cair no proximo a ver ao entrar.
#define FC_CQ_FILA 24
static int   fcCqCol = -1;
static float fcCacK, fcCacV;              // Cacar abre o rotulo com foco
static AnimBorda fcBorda, fcBordaY;       // a seta alem da ponta: cede a barra de cima ou o conteudo, onde esta o foco
static int   fcBordaBarra, fcRepete;      // tecla em repeticao: o limite responde uma vez por toque
static MovFoco fcMovH, fcMovA;            // botoes soltos: Seguir e Cacar; as duas acoes da aba
static float fcDt;
static int fcColChip = 2, fcAbaAnt = -1;
static void fcRegua(const FdFicha *d, float a);
static float fcTabX[4], fcTabW[4];
// Atualizacao R (17/12/2026): Seguir e Cacar no cabecalho, nas quatro abas
// (zona 4); na Historia a regua tem foco proprio (zona 5).
static int   fcHdr;

// ---- pecas ------------------------------------------------------------------
static float fcTexto(TxtEstilo est, const char *s, unsigned cor, float x, float y, float a) {
  TxtLinha l;
  if (!s || !s[0]) return 0.0f;
  l = linhaTinta(est, s, cor, 0.0f);
  if (a > 0.002f) linhaPintar(l, cor, x, y, a);
  return (float)l.w;
}
static float fcTextoCorta(TxtEstilo est, const char *s, unsigned cor, float x, float y, float w, float a) {
  TxtLinha l;
  if (!s || !s[0]) return 0.0f;
  l = txt_linha_corta_bruta(est, s, GFX_TOK_BYTES(cor), 255, w);
  if (a > 0.002f) txt_desenhar_alpha(l, x, y, a * GFX_TOK_A(cor));
  return (float)l.w;
}
// Um trecho da meta escrito por desc_duracao_min, lido pelo mesmo molde do
// idioma ("1 時間 35 分", "1t 35min"). 0 = nao e uma duracao.
static int fcDuracaoLida(const char *s) {
  static const char *const MOLDE[3] = { "%dh %dmin", "%dh", "%dmin" };
  for (int k = 0; k < 3; k++) {
    char m[96];
    int a = 0, b = 0, fim = 0;
    snprintf(m, sizeof m, "%s%%n", i18n(MOLDE[k]));
    if (k ? sscanf(s, m, &a, &fim) != 1 : sscanf(s, m, &a, &b, &fim) != 2) continue;
    while (fim && s[fim] == ' ') fim++;
    if (fim && (!s[fim] || !strncmp(s + fim, "\xc2\xb7", 2))) return k == 0 ? a * 60 + b : k == 1 ? a * 60 : a;
  }
  return 0;
}
// Minutos do fim da meta do filme ("2015 · 1h 35min"); 0 = o catalogo nao tem.
static int fcMetaMin(const CatItem *it) {
  const char *s = it && !strcmp(it->tipo, "movie") ? strstr(it->meta, "\xc2\xb7") : NULL;
  int total = 0;
  for (const char *p = s; p; p = strstr(p + 2, "\xc2\xb7"))
    if ((total = fcDuracaoLida(p + 2)) > 0) return total;
  // Meta de outra origem ou gravada noutro idioma: "1h 35min", "95 min".
  for (s = s ? s + 2 : ""; *s;) {
    int v = 0;
    if (*s < '0' || *s > '9') { s++; continue; }
    while (*s >= '0' && *s <= '9') v = v * 10 + (*s++ - '0');
    while (*s == ' ') s++;
    if (*s == 'h' || *s == 'H') total += v * 60;
    else if (*s == 'm') total += v;
  }
  return total;
}
static float fcLarg(TxtEstilo est, const char *s) { return s && s[0] ? (float)txt_largura(est, s) : 0.0f; }
static void fcIcone(const char *nome, float x, float y, float t, unsigned cor, float a) {
  if (a > 0.002f) gfx_icone((GfxRect){ x, y, t, t }, nome, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
}
// "2011   ·   Direção   ·" / "Roteiro": em duas linhas de 27 quando nao cabe,
// quebrando no separador e com o respiro dele. Devolve a altura.
static float fcPapeis(char *s, float x, float y, float w, float a) {
  static const char SEP[] = "   ·";
  char *corte = NULL, g;
  if (fcLarg(TXT_CB_22M, s) <= w) { fcTexto(TXT_CB_22M, s, NV_C_GLASS_FG_88, x, y, a); return 27.0f; }
  for (char *p = strstr(s, SEP); p; p = strstr(p + 1, SEP)) {
    char *fim = p + sizeof SEP - 1;
    float l;
    g = *fim; *fim = 0; l = fcLarg(TXT_CB_22M, s); *fim = g;
    if (l <= w) corte = fim; else break;
  }
  if (!corte) { fcTextoCorta(TXT_CB_22M, s, NV_C_GLASS_FG_88, x, y, w, a); return 27.0f; }
  g = *corte; *corte = 0;
  fcTexto(TXT_CB_22M, s, NV_C_GLASS_FG_88, x, y, a);
  *corte = g;
  while (*corte == ' ') corte++;
  fcTextoCorta(TXT_CB_22M, corte, NV_C_GLASS_FG_88, x, y + 27.0f, w, a);
  return 54.0f;
}
static float fcSep(TxtEstilo est, float x, float y, float a) {
  return 16.0f + fcTexto(est, "·", NV_C_GLASS_FG_62, x + 16.0f, y, a) + 16.0f;
}
static void fcCapsula(GfxRect r, unsigned cor, float a) {
  if (a <= 0.002f || r.w <= 0) return;
  // Em foco ($glass-seg-on) leva a cor de destaque, como no resto do Cinema B
  // (CF-07: o chip Papel em foco sai na cor da arte).
  if (cor == NV_C_GLASS_SEG_ON) { float ar, ag, ab; ajustes_acento(&ar, &ag, &ab); gfx_cor(r, 0.5f, ar, ag, ab, a); return; }
  if (ajustes_vidro()) gfx_vidro_chip(r, 0.5f, 0.0f, a);
  gfx_cor(r, 0.5f, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
}
// Foco da ficha: cada peca acende e apaga no lugar, e tudo nela sai do mesmo f.
static const char fcFocoDono;
static float fcFoco(int chave, int foco) { return foco_vivo(&fcFocoDono, chave, foco && !camada); }
// Botao em foco: `f` e a luz, `p` a pose (tamanho, e nos botoes soltos a chegada do lado
// da seta) e `k` o chute do icone. Chip, filtro e botao sozinho so crescem no lugar.
typedef struct { float f; MovPose p; float k; } FcPe;
static FcPe fcPe(int chave, int foco) {
  return (FcPe){ fcFoco(chave, foco), { foco_vivo_escala(&fcFocoDono, chave, foco && !camada, NV_FOCUS_SCALE), 0.0f, 0.0f }, 0.0f };
}
static FcPe fcPeMov(const MovFoco *m, int i, int chave, int foco) {
  return (FcPe){ fcFoco(chave, foco), movfoco_pose(m, i, MOVF_BOTAO), m->k[i] };
}
static void fcIconeK(const char *nome, float x, float y, float t, unsigned cor, float a, float k) {
  if (a > 0.002f) movfoco_icone((GfxRect){ x, y, t, t }, nome, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a, k, movfoco_giro(nome));
}
static void fcCapsulaF(GfxRect r, float f, float a) {
  if (f < 0.996f) fcCapsula(r, NV_C_GLASS_CHIP, a);
  if (f > 0.004f) fcCapsula(r, NV_C_GLASS_SEG_ON, a * f);
}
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
// Acao em capsula de vidro, 64 de altura (CS-01, 20/12): 26 | icone 28 |
// $sp-buttons | rotulo 22/600 | 32; o numero depois de "   ·   ".
static float fcAcaoW(const char *rot) { return 26.0f + 28.0f + NV_SP_BUTTONS + fcLarg(TXT_CB_22B, rot) + 32.0f; }
static float fcAcaoBotao(int qual, float x, float y, const char *ico, const char *rot, const char *extra, FcPe pe, float a) {
  static CbTxt tr[3], te[3];
  static FcLarg lw[3];
  float w = fcLargViva(&lw[qual], fcAcaoW(rot) + (extra ? 32.0f + fcLarg(TXT_CB_22B, "·") + fcLarg(TXT_CB_22B, extra) : 0.0f));
  GfxRect b = { x, y, w, 64.0f };
  float f = pe.f;
  unsigned tinta = tintaviva(NV_C_GLASS_FG, NV_C_GLASS_FG, f);
  if (a <= 0.002f) return w;
  GfxTransforma mt = movfoco_ini(b, pe.p);
  fcCapsulaF(b, f, a);
  fcIconeK(ico, x + 26.0f, y + 18.0f, 28.0f, tinta, a, pe.k);
  x += 26.0f + 28.0f + NV_SP_BUTTONS;
  x += cbTextoVivo(&tr[qual], TXT_CB_22B, rot, tinta, x, y + 18.0f, 0.0f, 0, a);
  if (extra) {
    x += 16.0f + fcTexto(TXT_CB_22B, "·", tintaviva(NV_C_GLASS_FG_62, NV_C_GLASS_FG, f), x + 16.0f, y + 18.0f, a) + 16.0f;
    cbTextoVivo(&te[qual], TXT_CB_22B, extra, tinta, x, y + 18.0f, 0.0f, 0, a);
  }
  movfoco_fim(mt);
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
  // O cartaz que chega acende sobre a placa em vez de aparecer num quadro.
  float f = c->poster[0] ? arteChega(c->poster, t != 0) : 0.0f;
  if (!t || f < 0.998f) {
    gfx_cor(r, raio, GFX_TOK_RGB(NV_C_GLASS_CHIP), GFX_TOK_A(NV_C_GLASS_CHIP) * a);
    txt_bloco_centro_bruto(TXT_CB_22B, c->titulo, GFX_TOK_BYTES(NV_C_GLASS_FG_88), r.x + 20.0f,
                           r.y + r.h * 0.39f, r.w - 40.0f, 26.0f, a * anim_clamp(1.0f - 2.5f * f, 0.0f, 1.0f), 3);   // sai antes de o cartaz se ler
  }
  // Na cor do arquivo: o GFX_CARD sem foco escurece 20% (CS-01, CF-07).
  if (t) gfx_arte_cover(r, t, tex_aspecto(u), ajustes_raio_poster_px(), 0, a * f);
}
// Visto no cartaz (CF-06, CF-07): a arte apagada, o disco com o check no meio,
// VISTO em 22/700 e a barra cheia no pe. O mesmo desenho da fila de Conquistas.
static void fcVistoCartaz(GfxRect r, float a) {
  float cx = r.x + r.w * 0.5f, y = r.y + (r.h - 119.0f) * 0.5f, raio = ajustes_raio_poster_px() / r.h;
  float pos[2] = { 0.0f, 1.0f };
  unsigned cor[2] = { NV_C_FLOW00_TRANSPARENT, NV_C_FLOW00_TRANSPARENT | (unsigned)(179.0f * a) };
  const char *v = i18n("VISTO");
  if (a <= 0.002f) return;
  gfx_cor(r, raio, GFX_TOK_RGB(NV_C_GLASS_BG), 0.65f * a);
  gfx_degrade((GfxRect){ r.x, r.y + r.h - 80.0f, r.w, 80.0f }, ajustes_raio_poster_px(), 0, 2, pos, cor);
  gfx_anel((GfxRect){ cx - 40.0f, y, 80.0f, 80.0f }, 0.5f, 2.0f, 1, 1, 1, 0.40f * a);
  gfx_cor((GfxRect){ cx - 31.5f, y + 9.0f, 63.0f, 63.0f }, 0.5f, 1, 1, 1, a);
  fcIcone("aj_check", cx - 20.0f, y + 20.0f, 40.0f, NV_C_GLASS_BG, a);
  { float w = txt_tracking(TXT_CB_22X, v, 255, 255, 255, -1.0f, 0, 0, 3.0f);
    txt_tracking(TXT_CB_22X, v, 255, 255, 255, cx - w * 0.5f, y + 92.0f, a, 3.0f); }
  gfx_cor((GfxRect){ r.x + 16.0f, r.y + r.h - 24.0f, r.w - 32.0f, 6.0f }, 0.5f, 1, 1, 1, a);
}
// " · " vira "   ·   ": o respiro dos separadores das pranchas.
static void fcEspacar(char *s, size_t n) {
  char b[400];
  size_t o = 0;
  const char *p = s;
  while (*p && o + 9 < sizeof b) {
    if (!strncmp(p, " · ", 4) && (o == 0 || b[o - 1] != ' ')) { memcpy(b + o, "   ·   ", 8); o += 8; p += 4; }
    else b[o++] = *p++;
  }
  b[o] = 0;
  snprintf(s, n, "%s", b);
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
    case FM_P_ATUA: return (c->papeis & FM_ATUA) != 0;   // com voz, como o filtro da grade e a contagem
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
    // CS-01: "Parou em T2 E4 · 12 de 19 episódios".
    if (it && it->temporada > 0 && c->eps > 0) snprintf(a2, n2, i18n("%d de %d episódios"), s->epsVistos, c->eps);
    else if (falta == 1) snprintf(a2, n2, "%s", i18n("falta 1 episódio"));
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
  fcAnt = fcCzAnt = fcFuAnt = -1; fcCz = fcFu = fcAtual; fcTxt = (CbTroca)CB_TROCA_PRONTA; fcPasso = 10.0f; fcSegura = 0;
  fcBotPronto = 0; fcFila = 0; fcFilaV = 0; fcCartazK = fcFundoK = 1.0f; fcCartazV = 0.0f;
}
static void fcAbrirFicha(void) {
  if (fcPessoa != pessoa_id()) {
    fcPessoa = pessoa_id();
    fcPapel = 0; fcAtual = -1; fcAcao = 0; fcCol = 0;
  }
  fcZona = 1; fcAbaT = 0.0f; fcAbaAnt = -1; fcGrAntN = 0; fcBotPronto = 0; fcCqCol = -1;
  fcRolar = fcRolarV = 0;
  memset(&fcBorda, 0, sizeof fcBorda); memset(&fcBordaY, 0, sizeof fcBordaY);
  fcMovH.nasceu = fcMovA.nasceu = 0;
}
static void fcTrocarTitulo(int novo, int dir) {
  if (novo == fcAtual) return;
  if (cbTrocaVai(&fcTxt)) fcAnt = fcAtual;
  fcSegura = fcPasso < 0.2f;
  fcAtual = novo; fcPasso = 0.0f;
  if (!anim_politica_reduzida) fcFila = anim_clamp(fcFila + (float)dir * 264.0f, -528.0f, 528.0f);
}
// Do titulo que esta na tela para o que tem o foco. `passa`: a troca em curso
// ja mostra quase so o novo, e outra pode comecar dali.
static void fcArteVai(int *na, int *ant, float *k, float passa) {
  if (*na == fcAtual) return;
  if (*na < 0) { *na = fcAtual; *ant = -1; *k = 1.0f; return; }
  if (*k < passa || (fcSegura && fcPasso < CB_TROCA_CORRE_S)) return;
  *ant = *na; *na = fcAtual; *k = 0.0f;
}
static void fcBaterEm(AnimBorda *b, int dir) {
  if (fcRepete) return;
  fcBordaBarra = fcZona == 0 || fcZona == 4;
  anim_borda_bater(b, (float)dir);
}
static void fcBater(int dir) { fcBaterEm(&fcBorda, dir); }
static void fcBaterY(int dir) { fcBaterEm(&fcBordaY, dir); }   // topo e fundo da pagina
static void fcGradeGuardar(void) {
  memcpy(fcGrAnt, indices, sizeof(int) * (size_t)ni);
  fcGrAntN = ni; fcGrAntPapel = filtro.papel; fcGrAntRol = fcRolar;
}
static float fcCascata(int k);
static void fcTrocarAba(int nova) {
  if (nova == aba) return;
  fcAbaDe = fcCascata(0);
  if (aba == 1) fcGradeGuardar();
  if (nova == 1) { fcRolar = fcRolarV = 0; fcGrAntN = 0; }
  aba = nova; fcAbaT = 0.0f; topo = 0; filtro.ano = 0;
  if (aba == 2) fd_sobre();
  fcTrilha = 0.0f; fcTrilhaV = 0.0f;
}
static void fcAtualizar(float dt) {
  const FdFicha *d = fd_ficha();
  fcDt = dt; fcPasso += dt; fcAbaT += dt;
  cbTrocaPasso(&fcTxt, dt);
  if (d->pronto && (fcAtual < 0 || fcAtual >= d->n)) fcEntrar(d);
  fcFila = anim_mola2(&fcFilaV, fcFila, 0.0f, dt, NV_MOTION_GLIDE_W);
  { float antes = fcCartazK;
    fcArteVai(&fcCz, &fcCzAnt, &fcCartazK, 0.85f);
    if (fcCartazK < antes) fcCartazV = 0.0f;
    fcArteVai(&fcFu, &fcFuAnt, &fcFundoK, 0.9f); }
  fcCartazK = anim_politica_reduzida ? cbRampa(fcCartazK, 1.0f, dt, 1.0f) : anim_mola2(&fcCartazV, fcCartazK, 1.0f, dt, NV_MOTION_GLIDE_W);
  if (fcFundoK > 0.0f || (fcPasso >= 0.12f && fcFuPronto)) fcFundoK = cbFunde(fcFundoK, 1.0f, dt, NV_MOTION_VEIL_K);
  if (fcFundoK > 0.98f) fcFundoK = 1.0f;
  anim_borda_passo(&fcBorda, dt, anim_politica_reduzida);
  anim_borda_passo(&fcBordaY, dt, anim_politica_reduzida);
  fcCacK = mov_mola_assenta(&fcCacV, fcCacK, fcZona == 4 && fcHdr == 1 && !camada ? 1.0f : 0.0f, dt, MOV_ROTULO);
  movfoco_passo(&fcMovH, fcZona == 4 && !camada ? fcHdr : -1, focoApertado(&fcFocoDono, 400 + fcHdr), dt);
  movfoco_passo(&fcMovA, fcZona == 1 && !camada && (aba == 0 || aba == 3) ? fcAcao : -1,
                focoApertado(&fcFocoDono, (aba == 0 ? 100 : 130) + fcAcao), dt);
  { int linha = aba == 1 && fcZona == 2 ? fcCol / FC_GR_COLS : aba == 1 && fcZona == 6 ? fcColGr / FC_GR_COLS : 0;
    if (aba == 1) fcRolar = anim_mola2(&fcRolarV, fcRolar, (float)linha * FC_GR_PASSO_Y, dt, NV_MOTION_GLIDE_W); }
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
// Seguir (CS-01, 20/12): capsula de vidro 64 de altura em y 28, 26 | icone 28
// | 12 | rotulo 22/600 | 32; em foco, a cor de destaque.
static float fcHdrW(const char *rot) { return 26.0f + 28.0f + NV_SP_BUTTONS + fcLarg(TXT_CB_22B, rot) + 32.0f; }
static void fcHdrBotao(float x, float w, const char *ico, const char *rot, FcPe pe, float a) {
  static CbTxt tx;
  GfxRect r = { x, 28.0f, w, 64.0f };
  float f = pe.f;
  unsigned tinta = tintaviva(NV_C_GLASS_FG, NV_C_GLASS_FG, f);
  GfxTransforma mt = movfoco_ini(r, pe.p);
  fcCapsulaF(r, f, a);
  fcIconeK(ico, x + 26.0f, 46.0f, 28.0f, tinta, a, pe.k);
  cbTextoVivo(&tx, TXT_CB_22B, rot, tinta, x + 26.0f + 28.0f + NV_SP_BUTTONS,
              60.0f - (float)txt_linha_bruta(TXT_CB_22B, rot, GFX_TOK_BYTES(NV_C_GLASS_FG), 255).h * 0.5f, 0.0f, 0, a);
  movfoco_fim(mt);
}
// Cacar (CS-01): utilitario. Em repouso so o icone num circulo de 64 com aro
// fino; com foco abre o rotulo (20 | icone 28 | 12 | rotulo | 28) na cor de
// destaque. fcCacK vai de 0 (repouso) a 1 (aberto) na mola de rotulo, a direita fixa; o
// texto so aparece com 45% da largura, inteiro e recortado pela pilula.
static float fcCacW(const char *rot) { return 64.0f + (20.0f + 28.0f + 12.0f + fcLarg(TXT_CB_22B, rot) + 28.0f - 64.0f) * anim_clamp(fcCacK, 0, 1.2f); }
static void fcCacBotao(float x, const char *rot, FcPe pe, float a) {
  float w = fcCacW(rot), k = anim_clamp(fcCacK, 0, 1), f = pe.f, kt = anim_clamp((k - 0.45f) / 0.55f, 0, 1);
  GfxRect r = { x, 28.0f, w, 64.0f };
  if (a <= 0.002f) return;
  GfxTransforma mt = movfoco_ini(r, pe.p);
  gfx_anel(r, 0.5f, 1.5f, GFX_TOK_RGB(NV_C_SURFACE_ACTIVE), GFX_TOK_A(NV_C_SURFACE_ACTIVE) * a * (1.0f - f));
  if (f > 0.002f) { float ar, ag, ab; ajustes_acento(&ar, &ag, &ab); gfx_cor(r, 0.5f, ar, ag, ab, a * f); }
  fcIconeK("aj_crosshair", x + 18.0f + 2.0f * k, 46.0f, 28.0f, tintaviva(NV_C_GLASS_FG_88, NV_C_GLASS_FG, f), a, pe.k);
  if (kt * f > 0.002f) {
    unsigned tinta = tintafoco(NV_C_GLASS_FG);
    TxtLinha l = linhaTinta(TXT_CB_22B, rot, tinta, 0.0f);
    GfxRecorteAnt q = gfx_recorte_dentro(x + 58.0f, 28.0f, w - 68.0f, 64.0f);
    linhaPintar(l, tinta, x + 60.0f, 60.0f - (float)l.h * 0.5f, a * kt * f);
    gfx_recorte_voltar(q);
  }
  movfoco_fim(mt);
}
static void fcBarra(float a) {
  const FdFicha *d = fd_ficha();
  const char *f = pessoa_foto();
  GfxRect av = { 120.0f, 34.0f, 56.0f, 56.0f };
  GLuint t = f[0] ? tex_obter_larg(f, 56) : 0;
  static const char abaVivo;
  static FcLarg larSeg;
  float total = 12.0f, x, tabX, wS, wC, xS, xC, cw[4], sel[4];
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
  wS = fcLargViva(&larSeg, fcHdrW(seg)); wC = fcCacW(cac);
  xC = 1727.0f - wC;
  // A ilha do relogio cresce com o avatar do perfil ou a enquete: Cacar
  // termina 16 antes dela (a prancha: x 1727 com a ilha em x 1743). Mede o
  // relogio em repouso, nao a pilula: um aviso da ilha passa por cima sem
  // mexer no cabecalho.
  if (ajustes_relogio_ligado()) {
    float esq = (NV_LAYOUT_REAL_W - REL_MARGEM_D - ilha_relogio_largura()) * NV_TELA_W / NV_LAYOUT_REAL_W;
    if (esq - 16.0f < 1727.0f) xC = esq - 16.0f - wC;
  }
  xS = xC - 16.0f - wS;
  // Abas (CS-01, 20/12): sem capsula por fora; 6 | aba | 4 | aba ... | 6, cada
  // aba 22 | rotulo 22 | 10 | contagem | 22. So a selecionada tem a pilula, e o
  // rotulo dela e mais pesado: a largura vai junto, sem empurrar as vizinhas.
  for (int i = 0; i < 4; i++) {
    cw[i] = cont[i][0] ? 10.0f + fcLarg(TXT_CB_22M, cont[i]) : 0.0f;
    sel[i] = foco_vivo(&abaVivo, i, i == aba);
    fcTabW[i] = anim_mistura(fcLarg(TXT_CB_22B, i18n(abas[i])), fcLarg(TXT_CB_22X, i18n(abas[i])), sel[i]) + cw[i] + 44.0f; total += fcTabW[i] + (i ? 4.0f : 0.0f);
  }
  // As abas ficam no centro; se Seguindo / Na caçada (ou texto ampliado)
  // encostariam, as abas recuam e o nome corta antes delas.
  tabX = (NV_TELA_W - total) * 0.5f;
  if (tabX + total > xS - 24.0f) tabX = xS - 24.0f - total;
  if (t) {
    gfx_arte_cover(av, t, tex_aspecto(f), av.h * 0.5f, 0, a);
  } else gfx_cor(av, 0.5f, GFX_TOK_RGB(NV_C_GLASS_CHIP), GFX_TOK_A(NV_C_GLASS_CHIP) * a);
  { float nw = tabX - 24.0f - 192.0f;
    if (nw > 40.0f) {
      fcTextoCorta(TXT_CB_24B, pessoa_nome(), NV_C_GLASS_FG, 192.0f, sub[0] ? 32.0f : 46.0f, nw, a);
      if (sub[0]) {
        float sx = 192.0f + fcTextoCorta(TXT_CB_22B, sub, NV_C_GLASS_FG_62, 192.0f, 66.0f, nw, a);
        if (anos[0] && sx + 48.0f + fcLarg(TXT_CB_22B, anos) <= 192.0f + nw) {
          sx += fcSep(TXT_CB_22B, sx, 66.0f, a);
          fcTexto(TXT_CB_22B, anos, NV_C_GLASS_FG_62, sx, 66.0f, a);
        }
      }
    } }
  x = tabX + 6.0f;
  for (int i = 0; i < 4; i++) { fcTabX[i] = x; x += fcTabW[i] + 4.0f; }
  // M-15: a pilula acende na aba nova enquanto a antiga apaga; com o foco nas
  // abas, a selecionada enche com a cor de destaque, ou ganha o contorno dela
  // (CF-11) quando o dono liga o contorno nos Ajustes.
  { float f0 = fcFoco(0, fcZona == 0), ar, ag, ab;
    const int aro = ajustes_vidro_contorno();
    ajustes_acento(&ar, &ag, &ab);
    for (int i = 0; i < 4; i++) {
      GfxRect m = { fcTabX[i], 34.0f, fcTabW[i], 56.0f };
      float s = sel[i], w = fcTabW[i] - cw[i] - 44.0f, cheia = aro ? 0.0f : s * f0;
      if (s > 0.004f) {
        gfx_cor(m, 0.5f, GFX_TOK_RGB(NV_C_GLASS_SEG_ON), GFX_TOK_A(NV_C_GLASS_SEG_ON) * a * s);
        if (cheia > 0.004f) gfx_cor(m, 0.5f, ar, ag, ab, a * cheia);
        else if (f0 > 0.004f) gfx_anel(m, 0.5f, NV_FOCUS_RING_W, ar, ag, ab, a * s * f0);
      }
      if (s < 0.996f) fcTexto(TXT_CB_22B, i18n(abas[i]), NV_C_GLASS_FG_62, fcTabX[i] + 22.0f, 48.0f, a * (1.0f - s));
      if (s > 0.004f) fcTexto(TXT_CB_22X, i18n(abas[i]), tintaviva(NV_C_GLASS_FG, NV_C_GLASS_FG, cheia), fcTabX[i] + 22.0f, 48.0f, a * s);
      if (cont[i][0]) fcTexto(TXT_CB_22M, cont[i], tintaviva(NV_C_GLASS_FG_62, NV_C_GLASS_FG, cheia), fcTabX[i] + 32.0f + w, 48.0f, a);
    } }
  fcHdrBotao(xS, wS, d->seguindo ? "visto" : "mais", seg, fcPeMov(&fcMovH, 0, 400, fcZona == 4 && fcHdr == 0), a);
  fcCacBotao(xC, cac, fcPeMov(&fcMovH, 1, 401, fcZona == 4 && fcHdr == 1), a);
}

// ---- Historia (CF-06, CS-01) ------------------------------------------------
// `unico` >= 0: a arte do titulo unico do filtro (CF-08), sem troca.
static void fcFundo(const FdFicha *d, int unico, float a) {
  float k = unico >= 0 ? 1.0f : fcFundoK;
  int lado[2] = { fcFuAnt, unico >= 0 ? unico : fcFu };
  const FmCredito *c1 = lado[1] >= 0 && lado[1] < d->n ? &d->c[lado[1]] : NULL;
  GLuint novo = c1 && c1->fundo[0] ? tex_obter_larg(c1->fundo, 1280) : 0;
  // Sob um veu de 90% a arte que entra com a mesma opacidade dele passa clara
  // demais no meio do caminho: ela sobe so ate onde o veu a deixaria.
  float art = a * 0.1f / (1.0f - 0.9f * a);
  if (a <= 0.002f) return;
  // O fundo antigo fica inteiro por baixo ate o novo cobrir; sem arte nova, ele apaga.
  if (unico < 0) fcFuPronto = novo || !c1 || !c1->fundo[0] || fcPasso > 1.5f;
  if (k < 1.0f && lado[0] >= 0 && lado[0] < d->n && d->c[lado[0]].fundo[0]) {
    const char *u = d->c[lado[0]].fundo;
    GLuint t = tex_obter_larg(u, 1280);
    if (t) gfx_arte_cover((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, t, tex_aspecto(u), 0.0f, 0, art * (novo ? 1.0f : 1.0f - k));
  }
  if (novo && k > 0.002f) gfx_arte_cover((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, novo, tex_aspecto(c1->fundo), 0.0f, 0, art * k);
  // CS-01 (20/12): a arte inteira sob o veu $flow00-hero-scrim-90 ate a
  // metade, fechando em $bg-neutral a partir de 90%.
  { float pos[4] = { 0, 0.5f, 0.9f, 1 };
    unsigned cor[4] = { NV_C_FLOW00_HERO_SCRIM_90, NV_C_FLOW00_HERO_SCRIM_90, NV_C_BG_NEUTRAL, NV_C_BG_NEUTRAL };
    for (int i = 0; i < 4; i++) cor[i] = (cor[i] & 0xFFFFFF00u) | (unsigned)((float)(cor[i] & 255u) * a);
    gfx_degrade((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, 0, 4, pos, cor); }
}
// Marca do TMDB antes da nota (CS-01): o arquivo da marca em 34 de altura;
// sem ele ainda, a pilula com o nome. Devolve a largura ocupada.
static float fcSeloTmdb(float x, float y, float h, float a) {
  const char *arq = extras_caminho_marca(EX_TMDB);
  GLuint tex = arq && arq[0] && !tex_falhou(arq) ? tex_obter(arq) : 0;
  GfxRect selo;
  if (tex) {
    float asp = tex_aspecto(arq), w = h * (asp > 0.0f ? asp : 1.0f);
    gfx_tex_aspect_atual = 0.0f;
    if (a > 0.002f) gfx_rect((GfxRect){ x, y, w, h }, tex, GFX_ARTE, 0, 0, 0, 0.0f, 1, 1, 1, a);
    return w;
  }
  selo = (GfxRect){ x, y, 16.0f + fcLarg(TXT_G16B, "TMDB"), h };
  fcCapsula(selo, NV_C_GLASS_CHIP, a);
  fcTexto(TXT_G16B, "TMDB", NV_C_GLASS_FG_88, x + 8.0f, y + (h - 20.0f) * 0.5f, a);
  return selo.w;
}
// Titulo em foco (CS-01, 20/12): bloco em x 576 a partir de y 415, gap 12.
// Linha de 72: ano (icone 32 | 10 | 22/600), 24 + papel (24 | icone 32 | 12 |
// 22/600 | 28), 24 + marca do TMDB 34 | 10 | nota. Titulo 52/700 em 499,
// "como" 32/300 em 568, estado (icone 32 | 10 | 22/600) em 621.
// `ent`: o texto que chega, uma linha atras da outra; NULL: o que sai, no lugar.
static void fcTituloTexto(const FdFicha *d, int idx, float aBloco, const CbTroca *ent) {
  const FmCredito *c = &d->c[idx];
  const FmEstado *s = &d->st[idx];
  char b[160], p[200], a1[80], a2[80];
  float e = ent ? cbTrocaLinha(ent, 0) : 1.0f, dy = cbTrocaDy(e), a = aBloco * e;
  float x = FC_TXT_X, y = 437.0f + dy, ic = 435.0f + dy;
  if (aBloco <= 0.002f) return;
  if (c->ano > 0) {
    snprintf(b, sizeof b, "%d", c->ano);
    fcIcone("aj_calendar", x, ic, 32.0f, NV_C_GLASS_FG_88, a);
    x += 42.0f + fcTexto(TXT_CB_22B, b, NV_C_GLASS_FG_88, x + 42.0f, y, a) + 24.0f;
  }
  fm_rotulo(c, p, sizeof p, i18n);
  x += 24.0f;
  fcIcone("aj_star", x, ic, 32.0f, NV_C_GLASS_FG_88, a);
  x += 44.0f + fcTexto(TXT_CB_22B, p, NV_C_GLASS_FG_88, x + 44.0f, y, a) + 28.0f + 24.0f;
  if (c->nota > 0) {
    badge_nota_texto(b, sizeof b, c->nota);
    x += fcSeloTmdb(x, 434.0f + dy, 34.0f, a) + 10.0f;
    fcTexto(TXT_CB_22B, b, NV_C_GLASS_FG, x, y, a);
  }
  // CF-06: caixa de 55 (entrelinha 1,05) em y 499; a linha do SDL_ttf tem 63.
  if (ent) { e = cbTrocaLinha(ent, 1); dy = cbTrocaDy(e); a = aBloco * e; }
  txt_cabe_bruta(TXT_CB_52B, c->titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), FC_TXT_X, 495.0f + dy, FC_FILA_X - FC_TXT_X - 40.0f, 0.6f, a);
  if (c->personagem[0] && (c->papeis & FM_ATUA)) {
    char per[FM_PAP];
    fm_personagem(c, per, sizeof per);
    snprintf(b, sizeof b, i18n("como %s"), per[0] ? per : c->personagem);
  } else snprintf(b, sizeof b, "%s", p);
  if (ent) { e = cbTrocaLinha(ent, 2); dy = cbTrocaDy(e); a = aBloco * e; }
  // 32/300 da prancha na Inter de texto; o Light do app e a Display, mais junta.
  if (txt_glifos_largura(TXT_CB_32L, b) + 1.25f * (float)strlen(b) <= FC_FILA_X - FC_TXT_X - 40.0f)
    txt_tracking(TXT_CB_32L, b, GFX_TOK_BYTES(NV_C_GLASS_FG), FC_TXT_X, 568.0f + dy, a, 1.25f);
  else fcTextoCorta(TXT_CB_32L, b, NV_C_GLASS_FG, FC_TXT_X, 568.0f + dy, FC_FILA_X - FC_TXT_X - 40.0f, a);
  if (ent) { e = cbTrocaLinha(ent, 3); dy = cbTrocaDy(e); a = aBloco * e; }
  x = FC_TXT_X; y = 623.0f + dy; ic = 621.0f + dy;
  if (fcAndamento(c, s, a1, sizeof a1, a2, sizeof a2)) {
    fcIcone("aj_clock", x, ic, 32.0f, NV_C_GLASS_FG_88, a);
    x += 42.0f + fcTexto(TXT_CB_22B, a1, NV_C_GLASS_FG_88, x + 42.0f, y, a);
    if (a2[0]) { x += fcSep(TXT_CB_22B, x, y, a); fcTexto(TXT_CB_22B, a2, NV_C_GLASS_FG_88, x, y, a); }
  } else if (s->estado == FM_EM_BREVE || c->proximo) {
    fcIcone("aj_calendar", x, ic, 32.0f, NV_C_GLASS_FG_62, a);
    fcTexto(TXT_CB_22B, i18n("Em breve"), NV_C_GLASS_FG_62, x + 42.0f, y, a);
  } else if (s->estado == FM_VISTO) {
    fcIcone("aj_circle-check", x, ic, 32.0f, NV_C_GLASS_FG_88, a);
    fcTexto(TXT_CB_22B, i18n("Visto"), NV_C_GLASS_FG_88, x + 42.0f, y, a);
  }
}
static const char *fcRotuloAcao(const FmEstado *s) {
  return s->estado == FM_ANDA ? "Continuar" : s->estado == FM_VISTO ? "Ver de novo" : "Assistir";
}
static void fcHistoria(const FdFicha *d, float a) {
  static const char *const PAPEL[5] = { "Todas", "Atuação", "Direção", "Roteiro", "Voz" };
  static FcLarg larPapel;
  static CbTxt txPapel, txVistos;
  float ar, ag, ab, kCartaz;
  int pos;
  if (fcAtual < 0 || fcAtual >= d->n) return;
  if (fcPos(fcAtual) < 0) fcMontar(d);
  pos = fcPos(fcAtual);
  ajustes_acento(&ar, &ag, &ab);
  kCartaz = anim_clamp(fcCartazK, 0.0f, 1.0f);
  // Cartaz grande, 400x600, e o andamento embaixo.
  { GfxRect r = { 120.0f, 140.0f, 400.0f, 600.0f };
    int na = fcCz >= 0 && fcCz < d->n ? fcCz : fcAtual, ant = fcCzAnt >= 0 && fcCzAnt < d->n && kCartaz < 0.998f ? fcCzAnt : -1;
    float v[2] = { 0, 0 }, tem[2] = { 0, 0 };
    // O antigo fica inteiro por baixo ate o novo cobrir: sem buraco no meio.
    if (ant >= 0) fcCartaz(&d->c[ant], r, "w500", a);
    { float e = anim_politica_reduzida ? 1.0f : 0.94f + 0.06f * kCartaz;
      GfxRect g = { r.x + r.w * (1 - e) * 0.5f, r.y + r.h * (1 - e) * 0.5f, r.w * e, r.h * e };
      fcCartaz(&d->c[na], g, "w500", ant >= 0 ? a * kCartaz : a); }
    for (int i = 0; i < 2; i++) {
      int q = i ? na : ant;
      const FmEstado *s = q >= 0 ? &d->st[q] : NULL;
      if (!s || (s->estado != FM_ANDA && s->estado != FM_VISTO)) continue;
      tem[i] = 1.0f;
      v[i] = s->estado == FM_VISTO ? 1.0f : d->c[q].tv && d->c[q].eps ? (float)s->epsVistos / (float)d->c[q].eps : (float)s->pct / 100.0f;
    }
    if (ant < 0) { v[0] = v[1]; tem[0] = tem[1]; }
    { float at = a * anim_mistura(tem[0], tem[1], kCartaz);
      float vv = tem[0] == 0.0f ? v[1] : tem[1] == 0.0f ? v[0] : anim_mistura(v[0], v[1], kCartaz);
      GfxRect tr = { 120.0f, 756.0f, 400.0f, 8.0f };
      if (at > 0.002f) {
        gfx_cor(tr, 0.5f, GFX_TOK_RGB(NV_C_SURFACE_ACTIVE), GFX_TOK_A(NV_C_SURFACE_ACTIVE) * at);
        tr.w = 400.0f * anim_clamp(vv, 0, 1);
        if (tr.w > 0.5f) gfx_cor(tr, 0.5f, ar, ag, ab, at);
      } }
  }
  // Texto: o antigo sai, o novo entra subindo (M-14).
  if (fcAnt >= 0 && fcAnt < d->n && fcTxt.sai > 0.002f) fcTituloTexto(d, fcAnt, a * fcTxt.sai, NULL);
  fcTituloTexto(d, fcAtual, a, &fcTxt);
  // Acoes.
  { const FmEstado *s = &d->st[fcAtual];
    char n[16];
    float x = FC_TXT_X;
    int vv, tt;
    fcVistoPapel(d, fcPapel, &vv, &tt);   // sem os lancamentos futuros, como o "Você viu"
    snprintf(n, sizeof n, "%d", tt);
    x += fcAcaoBotao(0, x, 690.0f, "aj_play", i18n(fcRotuloAcao(s)), NULL, fcPeMov(&fcMovA, 0, 100, aba == 0 && fcZona == 1 && fcAcao == 0), a) + 24.0f;
    fcAcaoBotao(1, x, 690.0f, "aj_layout-grid", i18n("Ver todos"), n, fcPeMov(&fcMovA, 1, 101, aba == 0 && fcZona == 1 && fcAcao == 1), a); }
  // Fila: os seguintes na ordem, 240x360; corre um passo por toque, e o que
  // passa da ponta some ali.
  for (int k = -1 - (int)(fmaxf(fcFila, 0.0f) / 264.0f); k < 6 && pos + 1 + k < fcNo; k++) {
    if (pos + 1 + k < 0) continue;
    int idx = fcOrd[pos + 1 + k];
    const FmCredito *c = &d->c[idx];
    float x = FC_FILA_X + 264.0f * (float)k + fcFila;
    GfxRect r = { x, 380.0f, 240.0f, 360.0f };
    char b[200], p[120];
    float al = a * anim_clamp(1.0f + (x - FC_FILA_X) / 190.0f, 0, 1), alC, alT;
    // CF-06 e CS-01: o segundo a 85%, os outros a 60%; o texto, 85%.
    { float p2 = anim_clamp((x - FC_FILA_X) / 264.0f, 0.0f, 2.0f);
      alC = al * (p2 < 1.0f ? 1.0f - 0.15f * p2 : 0.85f - 0.25f * (p2 - 1.0f));
      alT = al * (1.0f - 0.15f * fminf(p2, 1.0f)); }
    if (x > NV_TELA_W) break;
    if (al <= 0.002f) continue;
    fcCartaz(c, r, "w342", alC);
    if (d->st[idx].estado == FM_VISTO) fcVistoCartaz(r, alC);
    else if (d->st[idx].estado == FM_ANDA) {
      float v = c->tv && c->eps ? (float)d->st[idx].epsVistos / (float)c->eps : (float)d->st[idx].pct / 100.0f;
      GfxRect tr = { r.x + 12.0f, r.y + r.h - 16.0f, r.w - 24.0f, 5.0f };
      gfx_cor(tr, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG_32), GFX_TOK_A(NV_C_GLASS_FG_32) * al);
      tr.w *= anim_clamp(v, 0, 1); if (tr.w > 0.5f) gfx_cor(tr, 0.5f, ar, ag, ab, al);
    }
    // CS-01 (20/12): o nome primeiro (24/600, ate 2 linhas), "2022   ·   Elenco" embaixo (CF-06).
    fm_rotulo(c, p, sizeof p, i18n);
    if (c->ano > 0) snprintf(b, sizeof b, "%d · %s", c->ano, p); else snprintf(b, sizeof b, "%s", p);
    fcEspacar(b, sizeof b);
    { float h = txt_bloco_corta_bruto(TXT_CB_24B, c->titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), x, 756.0f, 240.0f, 29.0f, alT, 2);
      fcTextoCorta(TXT_CB_22M, b, NV_C_GLASS_FG_62, x, 756.0f + h + 2.0f, 240.0f, alT); }
  }
  // Pe (CS-01, 20/12): um botao so, "Papel  Todas   ·   5 de 84 vistos", em
  // x 120, y 854, como o filtro da Filmografia; OK (ou ← →) troca o papel.
  { float x = 120.0f, y = 854.0f, w;
    int v, t;
    char b[64];
    FcPe pe = fcPe(200, aba == 0 && fcZona == 2);
    float f = pe.f;
    unsigned tinta = tintaviva(NV_C_GLASS_FG_62, NV_C_GLASS_FG_88, f), forte = tintaviva(NV_C_GLASS_FG, NV_C_GLASS_FG, f);
    const char *rp = i18n("Papel"), *rv = i18n(PAPEL[fcPapel]);
    fcVistoPapel(d, fcPapel, &v, &t);
    snprintf(b, sizeof b, i18n("%d de %d vistos"), v, t);
    w = 26.0f + 28.0f + NV_SP_BUTTONS + fcLarg(TXT_CB_22B, rp) + 10.0f + fcLarg(TXT_CB_22B, rv) + 32.0f + fcLarg(TXT_CB_22M, "·") + fcLarg(TXT_CB_22M, b) + 32.0f;
    GfxRect rb = { x, y, fcLargViva(&larPapel, w), 64.0f };
    GfxTransforma mt = movfoco_ini(rb, pe.p);
    fcCapsulaF(rb, f, a);
    fcIcone("aj_drama", x + 26.0f, y + 18.0f, 28.0f, forte, a);
    x += 26.0f + 28.0f + NV_SP_BUTTONS;
    x += fcTexto(TXT_CB_22B, rp, tinta, x, y + 18.0f, a) + 10.0f;
    x += cbTextoVivo(&txPapel, TXT_CB_22B, rv, forte, x, y + 18.0f, 0.0f, 0, a);
    x += 16.0f + fcTexto(TXT_CB_22M, "·", tinta, x + 16.0f, y + 18.0f, a) + 16.0f;
    cbTextoVivo(&txVistos, TXT_CB_22M, b, tinta, x, y + 18.0f, 0.0f, 0, a);
    movfoco_fim(mt);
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
  static const char capVivo;
  static CbTxt txCap;
  float foco = fcFoco(500, aba == 0 && fcZona == 5);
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
    for (int k = 0; k < fcNo; k++) {
      const FmCredito *c = &d->c[fcOrd[k]];
      if (c->ano < caps[ci].de || c->ano > caps[ci].ate) continue;
      t++; v += d->st[fcOrd[k]].estado == FM_VISTO;
    }
    snprintf(b, sizeof b, i18n("%s · você viu %d de %d"), i18n(fm_capitulo_nome(caps[ci].tipo)), v, t);
    fcEspacar(b, sizeof b);
  } else b[0] = 0;
  cbTextoVivo(&txCap, TXT_CB_22B, b, NV_C_GLASS_FG, FC_FIM, FC_RG_Y + 9.0f, 700.0f, 1, a);
  // Trechos.
  for (int i = 0; i < nc; i++) {
    float x0 = fcReguaX((float)caps[i].de, y0, y1) + (i ? 3.0f : 0.0f);
    float x1 = fcReguaX((float)caps[i].ate + 1.0f, y0, y1) - (i < nc - 1 ? 3.0f : 0.0f);
    unsigned cor = fcTinta(NV_C_GLASS_FG_32, fcTinta(NV_C_GLASS_FG_88, NV_C_GLASS_FG, foco), foco_vivo(&capVivo, i, i == ci));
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
      gfx_cor((GfxRect){ x - 3.0f, FC_RG_Y + 78.0f, 6.0f, 10.0f }, 0.3f, GFX_TOK_RGB(NV_C_GLASS_FG_32), GFX_TOK_A(NV_C_GLASS_FG_32) * a);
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
    // Com o foco na regua a bolinha cresce: e ela que ← → movem.
    float raio = 12.0f * foco_vivo_escala(&fcFocoDono, 500, aba == 0 && fcZona == 5 && !camada, NV_MOTION_FOCUS_CIRCLE);
    gfx_cor((GfxRect){ fcBotX - raio, FC_RG_Y + 98.0f - raio, 2.0f * raio, 2.0f * raio }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), a); }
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
      fcTexto(TXT_CB_22B, b, fcTinta(NV_C_GLASS_FG_62, NV_C_GLASS_FG, foco * foco_vivo(&capVivo, i, i == ci)), x, ly, a);
      prev = x + w;
    }
    if (temUlt && fimAno >= prev + 16.0f) fcTexto(TXT_CB_22B, ult, NV_C_GLASS_FG_62, fimAno, ly, a);
  }
}

// ---- Filmografia (CF-07..09, CS-02..04) -------------------------------------
static float fcCascata(int k) {
  if (fcSaindo) return 1.0f;
  if (anim_politica_reduzida) return fcRampa(fcAbaT, 0.0f, NV_MOTION_FADE_REDUCED_MS / 1000.0f);
  return anim_chegar_item(fcAbaT - FC_CHEGA_S, k);
}
static float fcCqBotao(float x, float y, const char *ico, const char *rot, FcPe pe, float a);
static float fcLinha(const char *const *p, int np, unsigned cor, float x, float y, float wmax, float a);
// "como Ken" / "voz de Blue Penguin" / "narração" (voz sem personagem).
static void fcPersonagem(const FmCredito *c, char *dst, size_t n) {
  char per[FM_PAP];
  fm_personagem(c, per, sizeof per);
  dst[0] = 0;
  if (!(c->papeis & FM_ATUA)) return;
  if (c->voz && !strncmp(per, "narra", 5)) snprintf(dst, n, "%s", per);   // "narração": nao e nome
  else if (c->voz) { if (per[0]) snprintf(dst, n, i18n("voz de %s"), per); else snprintf(dst, n, "%s", i18n("narração")); }
  else if (per[0]) snprintf(dst, n, i18n("como %s"), per);
}
// Linhas do personagem sob o cartaz: duas quando cabem antes da fileira de
// baixo, uma quando o titulo e os papeis ja tomaram duas cada. `h` = do titulo
// ao fim dos papeis.
static int fcPersonagemLinhas(float h) { return FC_GR_H + 2.0f + h + 2.0f * 28.0f > FC_GR_PASSO_Y ? 1 : 2; }
// Quantos titulos do nucleo tem o papel (os chips de Outros papeis).
static int fcPapelN(const FdFicha *d, int papel) {
  int n = 0;
  for (int i = 0; i < d->n; i++) n += !d->c[i].ruido && !d->c[i].proximo && fcPassa(&d->c[i], papel);
  return n;
}
static const char *const FC_PAP_ICO[FM_P_N] = { "aj_drama", "aj_drama", "aj_clapperboard", "aj_file-text", "aj_mic" };
static const char *const FC_PAP_NOME[FM_P_N] = { "Todas", "Atuação", "Direção", "Roteiro", "Voz" };
// Os papeis que a pessoa tem fora do filtro atual, na ordem do chip Papel.
static int fcOutrosLista(const FdFicha *d, int *out) {
  int n = 0;
  for (int p = FM_P_ATUA; p < FM_P_N; p++) if (p != filtro.papel && fcPapelN(d, p) > 0) out[n++] = p;
  return n;
}
// CF-08 / CF-09: "Outros papéis" e um chip por papel; OK troca o filtro.
static void fcOutrosPapeis(const FdFicha *d, float y, float a) {
  int l[FM_P_N], n = fcOutrosLista(d, l);
  float x = 312.0f;
  char c[16];
  if (!n || a <= 0.002f || y > NV_TELA_H) return;
  fcTexto(TXT_CB_22B, i18n("Outros papéis"), NV_C_GLASS_FG_62, 120.0f, y + 19.0f, a);
  for (int i = 0; i < n; i++) {
    const char *nm = i18n(FC_PAP_NOME[l[i]]);
    FcPe pe = fcPe(600 + l[i], fcZona == 6 && fcCol == i);
    float w, f = pe.f;
    snprintf(c, sizeof c, "%d", fcPapelN(d, l[i]));
    w = 66.0f + fcLarg(TXT_CB_22B, nm) + 12.0f + fcLarg(TXT_CB_22B, c) + 32.0f;
    GfxTransforma mt = movfoco_ini((GfxRect){ x, y, w, 64.0f }, pe.p);
    fcCapsulaF((GfxRect){ x, y, w, 64.0f }, f, a);
    unsigned tinta = tintaviva(NV_C_GLASS_FG, NV_C_GLASS_FG, f);
    fcIcone(FC_PAP_ICO[l[i]], x + 26.0f, y + 18.0f, 28.0f, tinta, a);
    x += 66.0f + fcTexto(TXT_CB_22B, nm, tinta, x + 66.0f, y + 19.0f, a) + 12.0f;
    x += fcTexto(TXT_CB_22B, c, tintaviva(NV_C_GLASS_FG_62, NV_C_GLASS_FG, f), x, y + 19.0f, a) + 32.0f + 12.0f;
    movfoco_fim(mt);
  }
}
// CF-08: filtro com um titulo so. Cartaz 320 x 480 e o detalhe ao lado.
static void fcUnico(const FdFicha *d, int idx, float a) {
  const FmCredito *c = &d->c[idx];
  const FmEstado *s = &d->st[idx];
  float e0 = fcCascata(0), e1 = fcCascata(1), dy = NV_MOTION_ENTER_DY, x = 536.0f, y, aa;
  int ci = c->imdb[0] ? cat_indice_por_imdb(c->imdb) : -1, vis = 0, tot = 0;
  const CatItem *it = ci >= 0 ? cat_item(ci) : NULL;
  char b[240], p[120];
  aa = a * e0;
  fcCartaz(c, (GfxRect){ 120.0f, 276.0f + (1.0f - e0) * dy, 320.0f, 480.0f }, "w500", aa);
  if (s->estado == FM_VISTO) fcVistoCartaz((GfxRect){ 120.0f, 276.0f + (1.0f - e0) * dy, 320.0f, 480.0f }, aa);
  aa = a * e1; y = 320.0f + (1.0f - e1) * dy;
  switch (filtro.papel) {
  case FM_P_DIR: snprintf(b, sizeof b, i18n("Única direção de %s"), pessoa_nome()); break;
  case FM_P_ROT: snprintf(b, sizeof b, i18n("Único roteiro de %s"), pessoa_nome()); break;
  case FM_P_VOZ: snprintf(b, sizeof b, i18n("Única voz de %s"), pessoa_nome()); break;
  case FM_P_ATUA: snprintf(b, sizeof b, i18n("Único papel de %s"), pessoa_nome()); break;
  default: b[0] = 0; break;
  }
  // CF-08: "Única direção de Ryan Gosling   ·   1 h 35 min".
  { char d[24]; size_t o = strlen(b); int min = fcMetaMin(it);
    if (min > 0) { fcMin(min, d, sizeof d); snprintf(b + o, sizeof b - o, "%s%s", o ? "   \xc2\xb7   " : "", d); } }
  fcTexto(TXT_CB_22B, b, NV_C_GLASS_FG_62, x, y, aa);
  txt_cabe_bruta(TXT_CB_52B, c->titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), x, y + 41.0f, 1264.0f, 0.6f, aa);
  y += 138.0f;
  if (c->ano > 0) {
    fcIcone("aj_calendar", x, y, 32.0f, NV_C_GLASS_FG_88, aa);
    snprintf(b, sizeof b, "%d", c->ano);
    x += 42.0f + fcTexto(TXT_CB_22B, b, NV_C_GLASS_FG_88, x + 42.0f, y + 3.0f, aa) + 48.0f;
  }
  // "Direção e roteiro": os papeis da pessoa no titulo, por extenso.
  { const char *ps[3]; int np = 0;
    if (c->papeis & FM_DIR) ps[np++] = "Direção";
    if (c->papeis & FM_ROT) ps[np++] = "roteiro";
    if (c->papeis & FM_ATUA) ps[np++] = c->voz ? "voz" : "atuação";
    if (np == 1) snprintf(p, sizeof p, "%s", i18n(FC_PAP_NOME[filtro.papel]));
    else if (np == 2) snprintf(p, sizeof p, i18n("%s e %s"), i18n(ps[0]), i18n(ps[1]));
    else snprintf(p, sizeof p, i18n("%s, %s e %s"), i18n(ps[0]), i18n(ps[1]), i18n(ps[2]));
    if (np == 2 || np == 3) p[0] = (char)toupper((unsigned char)p[0]); }
  fcIcone(FC_PAP_ICO[filtro.papel], x, y, 32.0f, NV_C_GLASS_FG_88, aa);
  fcTexto(TXT_CB_22B, p, NV_C_GLASS_FG_88, x + 44.0f, y + 3.0f, aa);
  x = 536.0f; y += 66.0f;
  if (it && it->sinopse[0])
    y += txt_bloco_corta_bruto(TXT_CB_22M, it->sinopse, GFX_TOK_BYTES(NV_C_GLASS_FG_62), x, y, 720.0f, 31.0f,
                               aa * GFX_TOK_A(NV_C_GLASS_FG_62), 3) + 20.0f;
  else y += 10.0f;   // sem sinopse, o estado sobe para junto da linha de dados
  fcVistoPapel(d, filtro.papel, &vis, &tot);
  gfx_anel((GfxRect){ x, y + 7.0f, 14.0f, 14.0f }, 0.5f, 2.0f, 1, 1, 1, 0.55f * aa);
  if (s->estado == FM_VISTO) gfx_cor((GfxRect){ x, y + 7.0f, 14.0f, 14.0f }, 0.5f, 1, 1, 1, aa);
  snprintf(b, sizeof b, i18n("%s %d de %d"), i18n(FC_PAP_NOME[filtro.papel]), vis, tot);
  { const char *pp[2] = { i18n(s->estado == FM_VISTO ? "Visto" : s->estado == FM_ANDA ? "Em andamento" : "Não visto"), b };
    fcLinha(pp, 2, NV_C_GLASS_FG_88, x + 26.0f, y, 1000.0f, aa); }
  fcCqBotao(x, y + 57.0f, "aj_info", i18n("Ver título"), fcPe(202, aba == 1 && fcZona == 2), aa);
}
static void fcGradeLista(const FdFicha *d, const int *lista, int n, float rolar, float a) {
  float ar, ag, ab;
  char b[200];
  ajustes_acento(&ar, &ag, &ab);
  if (!n) {
    fcTexto(TXT_CB_24M, i18n("Nenhum título com esses filtros. Mude um filtro acima."), NV_C_GLASS_FG_62, 120.0f, 300.0f, a);
    return;
  }
  if (n == 1 && filtro.papel != FM_P_TODOS) { fcUnico(d, lista[0], a); fcOutrosPapeis(d, 812.0f, a); return; }
  gfx_recorte(0, 262.0f, NV_TELA_W, NV_TELA_H - 262.0f);
  for (int i = 0; i < n; i++) {
    int idx = lista[i], lin = i / FC_GR_COLS, cl = i % FC_GR_COLS;
    const FmCredito *c = &d->c[idx];
    const FmEstado *s = &d->st[idx];
    // A grade que sai nao pede foco: as chaves sao da que entra.
    const int focado = !fcSaindo && aba == 1 && fcZona == 2 && i == fcCol && !camada;
    float y = FC_GR_Y + (float)lin * FC_GR_PASSO_Y - rolar, e, f, sc, h;
    GfxRect rr, g;
    char p[120];
    if (y > NV_TELA_H) break;
    if (y + FC_GR_PASSO_Y < 262.0f) continue;
    e = fcCascata(lin * FC_GR_COLS + cl - (int)(rolar / FC_GR_PASSO_Y) * FC_GR_COLS);
    if (e <= 0.002f) continue;
    rr = (GfxRect){ 120.0f + FC_GR_PASSO_X * (float)cl, y + (1.0f - e) * NV_MOTION_ENTER_DY, FC_GR_W, FC_GR_H };
    f = fcSaindo ? 0.0f : fcFoco(1000 + idx, focado);
    sc = fcSaindo ? 1.0f : foco_vivo_escala(&fcFocoDono, 1000 + idx, focado, NV_FOCUS_SCALE);
    g = (GfxRect){ rr.x - rr.w * (sc - 1) * 0.5f, rr.y - rr.h * (sc - 1) * 0.5f, rr.w * sc, rr.h * sc };
    if (f > 0.01f) gfx_vidro_elevacao(g, f, a * e);
    fcCartaz(c, g, "w342", a * e);
    if (c->proximo || s->estado == FM_EM_BREVE) {
      const char *eb = i18n("Em breve");
      GfxRect pl = { g.x + 12.0f, g.y + 12.0f, fcLarg(TXT_CB_22B, eb) + 32.0f, 40.0f };
      fcCapsula(pl, NV_C_GLASS_MODAL, a * e);
      fcTexto(TXT_CB_22B, eb, NV_C_GLASS_FG, pl.x + 16.0f, pl.y + 7.0f, a * e);
    }
    if (s->estado == FM_VISTO) fcVistoCartaz(g, a * e);
    else if (s->estado == FM_ANDA) {
      float v = c->tv && c->eps ? (float)s->epsVistos / (float)c->eps : (float)s->pct / 100.0f;
      GfxRect tr = { g.x + 12.0f, g.y + g.h - 16.0f, g.w - 24.0f, 5.0f };
      gfx_cor(tr, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG_32), GFX_TOK_A(NV_C_GLASS_FG_32) * a * e);
      tr.w *= anim_clamp(v, 0, 1); if (tr.w > 0.5f) gfx_cor(tr, 0.5f, ar, ag, ab, a * e);
    }
    // CF-07 (20/12): titulo 24/600, "2028   ·   Protagonista", "como Johnny Blaze".
    h = txt_bloco_corta_bruto(TXT_CB_24B, c->titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), rr.x, rr.y + FC_GR_H + 12.0f,
                              FC_GR_W, 29.0f, a * e, 2);
    fm_rotulo(c, p, sizeof p, i18n);
    if (c->ano > 0) snprintf(b, sizeof b, "%d · %s", c->ano, p); else snprintf(b, sizeof b, "%s · %s", i18n("Sem data"), p);
    fcEspacar(b, sizeof b);
    // CS-03: mais de um papel quebra em duas linhas, sem cortar.
    h += 14.0f + fcPapeis(b, rr.x, rr.y + FC_GR_H + 14.0f + h, FC_GR_W, a * e);
    fcPersonagem(c, b, sizeof b);
    txt_bloco_corta_bruto(TXT_CB_22M, b, GFX_TOK_BYTES(NV_C_GLASS_FG_62), rr.x, rr.y + FC_GR_H + 2.0f + h,
                          FC_GR_W, 28.0f, a * e * GFX_TOK_A(NV_C_GLASS_FG_62), fcPersonagemLinhas(h));
  }
  // Outros papeis: depois da ultima linha, com papel filtrado (CF-09).
  if (filtro.papel != FM_P_TODOS) {
    int lin = (n + FC_GR_COLS - 1) / FC_GR_COLS;
    fcOutrosPapeis(d, FC_GR_Y + (float)(lin - 1) * FC_GR_PASSO_Y + FC_GR_H + 173.0f - rolar, a);
  }
  // CF-07 e CS-02: a grade que continua abaixo apaga no fim da tela.
  { float resta = FC_GR_Y + (float)((n - 1) / FC_GR_COLS) * FC_GR_PASSO_Y + FC_GR_H - rolar - NV_TELA_H;
    if (resta > 0.0f) {
    float pos[2] = { 0.0f, 1.0f };
    unsigned cor[2] = { NV_C_BG_NEUTRAL & 0xFFFFFF00u, (NV_C_BG_NEUTRAL & 0xFFFFFF00u) | (unsigned)(255.0f * a * fminf(resta / 160.0f, 1.0f)) };
    gfx_degrade((GfxRect){ 0, 900.0f, NV_TELA_W, 180.0f }, 0.0f, 0, 2, pos, cor);
  } }
  gfx_sem_recorte();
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
  float x = 120.0f;
  const char *val[5];
  FmResumo r;
  for (int i = 0; i < d->n; i++) {
    if (d->c[i].ruido) { nr++; continue; }
    core++; breve += d->c[i].proximo != 0;
  }
  snprintf(par, sizeof par, i18n(ruido ? "Visíveis · %d" : "Ocultas · %d"), nr);
  val[0] = i18n(ORD[filtro.ordem]); val[1] = i18n(TIPO[filtro.tipo]); val[2] = i18n(PAP[filtro.papel]);
  val[3] = i18n(ST[filtro.status]); val[4] = par;
  for (int i = 0; i < 5; i++) {
    static FcLarg lar[5];
    static CbTxt tx[5];
    const char *rot = i18n(ROT[i]);
    float lw = fcLarg(TXT_CB_22B, rot), w = fcLargViva(&lar[i], 66.0f + lw + 12.0f + fcLarg(TXT_CB_22B, val[i]) + 32.0f);
    FcPe pe = fcPe(110 + i, fcZona == 1 && fcCol == i && aba == 1);
    float f = pe.f;
    GfxTransforma mt = movfoco_ini((GfxRect){ x, 136.0f, w, 64.0f }, pe.p);
    fcCapsulaF((GfxRect){ x, 136.0f, w, 64.0f }, f, a);
    fcIcone(ICO[i], x + 26.0f, 154.0f, 28.0f, tintaviva(NV_C_GLASS_FG_88, NV_C_GLASS_FG, f), a);
    fcTexto(TXT_CB_22B, rot, tintaviva(NV_C_GLASS_FG_62, NV_C_GLASS_FG, f), x + 66.0f, 155.0f, a);
    cbTextoVivo(&tx[i], TXT_CB_22B, val[i], tintaviva(NV_C_GLASS_FG, NV_C_GLASS_FG, f), x + 78.0f + lw, 155.0f, 0.0f, 0, a);
    movfoco_fim(mt);
    x += w + 16.0f;
  }
  fm_resumo(d->c, d->st, d->n, &r);
  { static const char *const PR[3] = { "Atuação", "Direção", "Roteiro" };
    x = 120.0f;
    snprintf(b, sizeof b, i18n("Você já viu %d de %d"), r.visto, r.total);
    x += fcTexto(TXT_CB_22M, b, NV_C_GLASS_FG_62, x, 216.0f, a);
    for (int i = 0; i < 3; i++) {
      if (!r.papelTotal[i]) continue;
      x += fcSep(TXT_CB_22M, x, 216.0f, a);
      snprintf(b, sizeof b, "%s %d/%d", i18n(PR[i]), r.papelVisto[i], r.papelTotal[i]);
      x += fcTexto(TXT_CB_22M, b, NV_C_GLASS_FG_62, x, 216.0f, a);
    }
    if (filtro.papel != FM_P_TODOS || filtro.tipo != FM_T_TODOS || filtro.status != FM_S_TODOS)
      { snprintf(b, sizeof b, i18n(ni == 1 ? "%d título" : "%d títulos"), ni);
        breve = 0; for (int i = 0; i < ni; i++) breve += d->c[indices[i]].proximo != 0; }   // CS-04: so os da lista
    else snprintf(b, sizeof b, i18n("%d títulos"), core);
    if (breve) { char t[48]; snprintf(t, sizeof t, i18n("%d em breve"), breve);
      snprintf(b + strlen(b), sizeof b - strlen(b), "   ·   %s", t); }
    { static CbTxt tx; cbTextoVivo(&tx, TXT_CB_22B, b, NV_C_GLASS_FG_88, FC_FIM, 216.0f, 0.0f, 1, a); } }
  // Filtro novo: a grade de antes some enquanto a nova entra em cascata.
  if (!fcSaindo && fcGrAntN && fcAbaT < FC_SAI_S) {
    int papel = filtro.papel;
    fcSaindo = 1; filtro.papel = fcGrAntPapel;
    fcGradeLista(d, fcGrAnt, fcGrAntN, fcGrAntRol, a * (1.0f - fcAbaT / FC_SAI_S));
    fcSaindo = 0; filtro.papel = papel;
  }
  if (fcSaindo) fcGradeLista(d, fcGrAnt, fcGrAntN, fcGrAntRol, a);
  else fcGradeLista(d, indices, ni, fcRolar, a);
}

// ---- Sobre (CF-10, CS-05) ---------------------------------------------------
// Linhas de dados (CF-10, CS-05 · 20/12, o dono confirmou em 21/12 que a
// prancha vale): icone 32 e «Rotulo: valor» 22/600 em FG_88, 12 entre o
// icone e o texto, linha de 32 e 14 entre as linhas. A naturalidade vai sem
// rotulo. Substitui as duas colunas de 17/12.
static const char *const FC_FATO_ROT[] = { "Nascimento", "Naturalidade", "Outros nomes", "Mais votados" };
static float fcLinhaIcone(const char *ico, int rot, const char *s, float y, float a) {
  char b[400];
  float h;
  if (!s || !s[0]) return y;
  if (rot == 1) snprintf(b, sizeof b, "%s", s);
  else snprintf(b, sizeof b, "%s: %s", i18n(FC_FATO_ROT[rot]), s);
  // CF-10: em duas linhas (de 27, sem os 3 do topo) o icone fica no meio.
  h = txt_bloco_corta_bruto(TXT_CB_22B, b, GFX_TOK_BYTES(NV_C_GLASS_FG_88), 620.0f, y, 620.0f, 27.0f, 0.0f, 2);
  txt_bloco_corta_bruto(TXT_CB_22B, b, GFX_TOK_BYTES(NV_C_GLASS_FG_88), 620.0f, y + (h > 32.0f ? 0.0f : 3.0f), 620.0f, 27.0f, a, 2);
  fcIcone(ico, 576.0f, y + (h > 32.0f ? (h - 32.0f) * 0.5f : 0.0f), 32.0f, NV_C_GLASS_FG_88, a);
  return y + (h > 32.0f ? h : 32.0f) + 14.0f;
}
// Rotulo de bloco (CS-05): 22/600 em FG_62; o conteudo comeca 41 abaixo.
static float fcKicker(const char *s1, const char *s2, float x, float y, float a) {
  x += fcTexto(TXT_CB_22B, s1, NV_C_GLASS_FG_62, x, y, a);
  if (s2) { x += fcSep(TXT_CB_22B, x, y, a); fcTexto(TXT_CB_22B, s2, NV_C_GLASS_FG_62, x, y, a); }
  return y + 41.0f;
}
static void fcSobre(const FdFicha *d, float a) {
  float e0 = fcCascata(0), e1 = fcCascata(1), e2 = fcCascata(2), y, dy = NV_MOTION_ENTER_DY;
  char s[320], t[160];
  // Retrato 400x600.
  { const char *f = pessoa_foto();
    GfxRect r = { 120.0f, 140.0f + (1.0f - e0) * dy, 400.0f, 600.0f };
    GLuint tx = f[0] ? tex_obter_larg(fcUrlTam(f, "h632"), 400) : 0;
    if (tx) {
      gfx_sombra_caixa(r, ajustes_raio_poster_px(), 0, 24.0f, 48.0f, (NV_C_FLOW00_SHADOW & 0xFFFFFF00u) | (unsigned)(GFX_TOK_A(NV_C_FLOW00_SHADOW) * 255.0f * a * e0));
      gfx_arte_cover(r, tx, tex_aspecto(fcUrlTam(f, "h632")), ajustes_raio_poster_px(), 0, a * e0);
    } else gfx_cor(r, ajustes_raio_poster_px() / r.h, GFX_TOK_RGB(NV_C_GLASS_SOLID), a * e0);
  }
  // Biografia, o botao e as linhas.
  { float aa = a * e1;
    char *bio = pessoa_bio();
    const char *txt = bio && bio[0] ? bio : i18n("O TMDB ainda não tem biografia.");
    y = fcKicker(i18n("Biografia"), "TMDB", FC_TXT_X, 140.0f + (1.0f - e1) * dy, aa);
    // CS-05: biografia 24/500 ($txt-body-l-weight) com entrelinha 1,4 em 664 de largura; o resto
    // fica para «Ler biografia completa».
    y += txt_bloco_corta_bruto(TXT_CB_24M, txt, GFX_TOK_BYTES(NV_C_GLASS_FG), FC_TXT_X, y, 664.0f, 34.0f, aa, 7);
    free(bio);
    if (pessoa_bio_ingles())
      y += 8.0f + txt_bloco(TXT_CB_22M, "Sem biografia em português no TMDB; esta é a versão em inglês.",
                            GFX_TOK_BYTES(NV_C_GLASS_FG_62), FC_TXT_X, y + 8.0f, 660.0f, 30.0f,
                            aa * GFX_TOK_A(NV_C_GLASS_FG_62), 2);
    y += 26.0f;
    fcAcaoBotao(2, FC_TXT_X, y, "aj_book-open", i18n("Ler biografia completa"), NULL, fcPe(120, fcZona == 1 && aba == 2), aa);
    y += 64.0f + 34.0f;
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
        fcTexto(TXT_CB_22M, t, NV_C_GLASS_FG_62, FC_FIM - fcLarg(TXT_CB_22M, t), y + 1.0f, aa);
        fcTextoCorta(TXT_CB_24B, par[i].nome, NV_C_GLASS_FG, FC_FILA_X, y, 380.0f, aa);
        y += 43.0f;
      }
      blocos++;
    }
    if (d->np) {
      if (blocos) { y += 28.0f; gfx_cor((GfxRect){ FC_FILA_X, y, FC_FIM - FC_FILA_X, 1.0f }, 0, GFX_TOK_RGB(NV_C_EO_PROGRESS_TRACK), GFX_TOK_A(NV_C_EO_PROGRESS_TRACK) * aa); y += 35.0f; }
      y = fcKicker(i18n("Prêmios"), "Wikidata", FC_FILA_X, y, aa);
      for (int i = 0; i < d->np && y < 840.0f; i++) {
        float x = FC_FILA_X;
        y += txt_bloco_corta_bruto(TXT_CB_24B, d->premios[i].nome, GFX_TOK_BYTES(NV_C_GLASS_FG), FC_FILA_X, y, FC_FIM - FC_FILA_X, 30.0f, aa, 2) + 4.0f;
        if (d->premios[i].ano) { snprintf(t, sizeof t, "%d", d->premios[i].ano); x += fcTexto(TXT_CB_22M, t, NV_C_GLASS_FG_62, x, y, aa); }
        if (d->premios[i].rel[0]) { if (x > FC_FILA_X) x += fcSep(TXT_CB_22M, x, y, aa);
          fcTextoCorta(TXT_CB_22M, d->premios[i].rel, NV_C_GLASS_FG_62, x, y, FC_FIM - x, aa); }
        y += 27.0f + 14.0f;
      }
      blocos++;
    }
    if (d->nf && y < 900.0f) {
      if (blocos) { y += 28.0f; gfx_cor((GfxRect){ FC_FILA_X, y, FC_FIM - FC_FILA_X, 1.0f }, 0, GFX_TOK_RGB(NV_C_EO_PROGRESS_TRACK), GFX_TOK_A(NV_C_EO_PROGRESS_TRACK) * aa); y += 35.0f; }
      y = fcKicker(i18n("Família"), "Wikidata", FC_FILA_X, y, aa);
      for (int i = 0; i < d->nf && y < 1000.0f; i++) {
        fcTexto(TXT_CB_22M, d->familia[i].rel, NV_C_GLASS_FG_62, FC_FIM - fcLarg(TXT_CB_22M, d->familia[i].rel), y + 1.0f, aa);
        fcTextoCorta(TXT_CB_24B, d->familia[i].nome, NV_C_GLASS_FG, FC_FILA_X, y, 330.0f, aa);
        y += 43.0f;
      }
    }
  }
}

// ---- Conquistas (CF-11, CS-06) ----------------------------------------------
// Trilha e proximo a ver, a mesma conta do desenho e das teclas.
static int fcTrilhaPapel(const FmConquista *cq, int n, int *tr) {
  int papel = FM_ATUA;
  *tr = -1;
  for (int i = 0; i < n; i++) if (cq[i].trilha && (*tr < 0 || cq[i].total > cq[*tr].total)) *tr = i;
  if (*tr >= 0 && strstr(cq[*tr].nome, "Direção") && !strstr(cq[*tr].nome, "Atuação")) papel = FM_DIR;
  return papel;
}
static int fcNaTrilha(const FmCredito *c, int papel) { return !c->ruido && !c->proximo && (c->papeis & papel); }
// Botao das Conquistas (CF-11): 64 de alto, icone 28, rotulo 22/600; em foco na cor de destaque.
static float fcCqBotao(float x, float y, const char *ico, const char *rot, FcPe pe, float a) {
  float w = 66.0f + fcLarg(TXT_CB_22B, rot) + 32.0f, f = pe.f;
  GfxRect b = { x, y, w, 64.0f };
  if (a <= 0.002f) return w;
  GfxTransforma mt = movfoco_ini(b, pe.p);
  fcCapsulaF(b, f, a);
  gfx_anel(b, 0.5f, 1.0f, 1, 1, 1, 0.14f * a * (1.0f - f));
  { unsigned tinta = tintaviva(NV_C_GLASS_FG, NV_C_GLASS_FG, f);
    fcIconeK(ico, x + 26.0f, y + 18.0f, 28.0f, tinta, a, pe.k);
    fcTexto(TXT_CB_22B, rot, tinta, x + 66.0f, y + 19.0f, a); }
  movfoco_fim(mt);
  return w;
}
// Linha de pecas separadas por "   ·   " (22/500), devolve a largura.
static float fcLinha(const char *const *p, int np, unsigned cor, float x, float y, float wmax, float a) {
  char b[400] = "";
  size_t o = 0;
  for (int i = 0; i < np; i++) {
    if (!p[i] || !p[i][0]) continue;
    o += (size_t)snprintf(b + o, sizeof b - o, "%s%s", o ? "   ·   " : "", p[i]);
    if (o >= sizeof b) break;
  }
  return fcTextoCorta(TXT_CB_22M, b, cor, x, y, wmax, a);
}
// Fila das Conquistas na ordem da tela: os vistos que cabem (104 x 156, passo
// 116), o proximo (160 x 240) e ate dois a ver. A mesma conta serve ao desenho
// e as teclas (zona 7). tipo: 0 visto, 1 proximo, 2 a ver.
typedef struct { int idx[FC_CQ_FILA], tipo[FC_CQ_FILA]; float x[FC_CQ_FILA]; int n, resto, foco0; float xResto; } FcCqFila;
static void fcCqFila(const FdFicha *d, int papel, int nx, FcCqFila *f) {
  int ord[FM_MAX], no = 0, vistos[FM_MAX], nvis = 0, aver[FM_MAX], nav = 0, mostra, mostraAv;
  float x = 120.0f;
  memset(f, 0, sizeof *f);
  f->foco0 = -1;
  // Ordem de data, como a Historia, mas com o papel da trilha.
  for (int i = 0; i < d->n; i++) if (fcNaTrilha(&d->c[i], papel)) ord[no++] = i;
  for (int i = 1; i < no; i++) {
    int v = ord[i], j = i; float dv = fcDataNum(&d->c[v]); if (dv <= 0) dv = 99999.0f;
    while (j > 0) { float du = fcDataNum(&d->c[ord[j - 1]]); if (du <= 0) du = 99999.0f; if (du <= dv) break; ord[j] = ord[j - 1]; j--; }
    ord[j] = v;
  }
  for (int i = 0; i < no; i++) {
    if (ord[i] == nx) continue;
    if (fm_conta(&d->st[ord[i]])) vistos[nvis++] = ord[i]; else aver[nav++] = ord[i];
  }
  mostraAv = nav < 2 ? nav : 2;
  // CF-11: os dois a ver sao os mais perto do proximo na carreira.
  if (nx >= 0 && nav > 2) {
    float alvo = fcDataNum(&d->c[nx]);
    int m = -1, m1 = -1, u = -1;
    float dm = 0.0f;
    // Pares seguidos por data; os so de voz ficam para o fim da escolha (CS-06).
    for (int i = 0; i < nav; i++) {
      float d0;
      if (d->c[aver[i]].voz) continue;
      if (u >= 0) {
        d0 = fabsf(fcDataNum(&d->c[aver[u]]) - alvo) + fabsf(fcDataNum(&d->c[aver[i]]) - alvo);
        if (m < 0 || d0 < dm) { m = u; m1 = i; dm = d0; }
      }
      u = i;
    }
    if (m >= 0) { int a0 = aver[m], a1 = aver[m1]; aver[0] = a0; aver[1] = a1; }
  }
  f->resto = nav - mostraAv;
  // Cabe ate x 1660: vistos + 20 + destaque + 20 + a ver + "+N".
  { float livre = 1660.0f - 120.0f - (nx >= 0 ? 200.0f : 0.0f) - 116.0f * (float)mostraAv - (f->resto > 0 ? 64.0f : 0.0f);
    int cabe = (int)((livre + 12.0f) / 116.0f);
    mostra = nvis < cabe ? nvis : cabe; if (mostra < 0) mostra = 0; }
  for (int i = nvis - mostra; i < nvis && f->n < FC_CQ_FILA; i++) {
    f->idx[f->n] = vistos[i]; f->tipo[f->n] = 0; f->x[f->n++] = x; x += 116.0f;
  }
  if (mostra) x += 8.0f;   // 20 de vao ate o destaque (116 - 104 = 12, mais 8)
  if (nx >= 0 && f->n < FC_CQ_FILA) { f->foco0 = f->n; f->idx[f->n] = nx; f->tipo[f->n] = 1; f->x[f->n++] = x; x += 180.0f; }
  for (int i = 0; i < mostraAv && f->n < FC_CQ_FILA; i++) {
    f->idx[f->n] = aver[i]; f->tipo[f->n] = 2; f->x[f->n++] = x; x += 116.0f;
  }
  f->xResto = x;
  if (f->foco0 < 0) f->foco0 = f->n ? f->n - 1 : -1;
}
// Retrato da pessoa ao fundo das Conquistas (CF-11, CS-06): 920 x 560 em
// x 1000, a 38%, aberto na esquerda e fechando para a direita (80% em 60%),
// 70% no topo, aberto em 30% e fechado embaixo. Vai atras da barra de cima.
static void fcCqFundo(float a) {
  const char *f = pessoa_foto(), *u = f && f[0] ? fcUrlTam(f, "h632") : "";
  GLuint t = u[0] && a > 0.002f ? tex_obter_larg(u, 920) : 0;
  GfxRect r = { 1000.0f, 0.0f, 920.0f, 560.0f };
  float ph[3] = { 0.0f, 0.6f, 1.0f }, pv[3] = { 0.0f, 0.3f, 1.0f };
  unsigned ch[3] = { 0u, 204u, 255u }, cv[3] = { 179u, 0u, 255u };
  if (!t) return;
  gfx_arte_cover(r, t, tex_aspecto(u), 0.0f, 0, a * 0.38f);
  for (int i = 0; i < 3; i++) {
    ch[i] = (NV_C_BG_NEUTRAL & 0xFFFFFF00u) | (unsigned)((float)ch[i] * a);
    cv[i] = (NV_C_BG_NEUTRAL & 0xFFFFFF00u) | (unsigned)((float)cv[i] * a);
  }
  gfx_degrade(r, 0.0f, 1, 3, ph, ch);
  gfx_degrade(r, 0.0f, 0, 3, pv, cv);
}
// CONQUISTAS (CF-11, CS-06 · pranchas de 20/12): numero grande da trilha,
// fila de cartazes (vistos, o proximo em destaque, os que faltam), regua dos
// niveis com a medalha do objetivo e tres colunas: Em foco, Outras conquistas
// e Como conta.
static void fcConquistas(const FdFicha *d, float a) {
  FmConquista cq[FM_CQ_MAX];
  int n = fm_conquistas(d->pessoa, pessoa_nome(), d->c, d->st, d->n, cq), tr, papel;
  float e0 = fcCascata(0), e1 = fcCascata(1), e2 = fcCascata(2), e3 = fcCascata(3), dy = NV_MOTION_ENTER_DY;
  float ar, ag, ab;
  char b[240], t[160];
  int gen = pessoa_genero();
  ajustes_acento(&ar, &ag, &ab);
  papel = fcTrilhaPapel(cq, n, &tr);
  if (tr < 0) {
    txt_bloco(TXT_CB_24M, "Ainda não há uma trilha para esta pessoa.", GFX_TOK_BYTES(NV_C_GLASS_FG_88),
              120.0f, 160.0f, 900.0f, 35.0f, a * GFX_TOK_A(NV_C_GLASS_FG_88), 2);
    return;
  }
  const FmConquista *q = &cq[tr];
  int nv = q->nivel, motivo, nivel, nx = fm_proximo(d->c, d->st, d->n, papel, cq, n, &motivo, &nivel);
  float frac = q->total ? (float)q->visto / (float)q->total : 0.0f;
  // CF-11 / CS-06: a regra das series entra quando o titulo em foco e serie.
  int temTv = 0;
  if (nx >= 0) temTv = d->c[nx].tv;
  else for (int i = 0; i < d->n; i++) if (fcNaTrilha(&d->c[i], papel) && d->c[i].tv) { temTv = 1; break; }
  // Cabecalho: kicker, "9 de 39 vistos", nivel.
  { float aa = a * e0, y = 136.0f + (1.0f - e0) * dy, x = 120.0f;
    x += fcTexto(TXT_CB_22B, i18n("Trilha"), NV_C_GLASS_FG_62, x, y, aa);
    x += fcSep(TXT_CB_22B, x, y, aa);
    fcTexto(TXT_CB_22B, i18n(q->nome), NV_C_GLASS_FG_62, x, y, aa);
    snprintf(b, sizeof b, i18n("%d de %d vistos"), q->visto, q->total);
    fcTexto(TXT_CB_52B, b, NV_C_GLASS_FG, 120.0f, y + 26.0f, aa);
    x = 120.0f; y += 96.0f;
    if (nv > 0) { snprintf(b, sizeof b, i18n("Nível %d"), nv); x += fcTexto(TXT_CB_24B, b, NV_C_GLASS_FG_88, x, y, aa); x += fcSep(TXT_CB_24B, x, y, aa); }
    x += fcTexto(TXT_CB_24B, i18n(fm_nivel_nome(nv)), NV_C_GLASS_FG_88, x, y, aa);
    if (nv < 4) {
      int falta = fm_precisa(nv + 1, q->total) - q->visto;
      if (falta == 1) snprintf(b, sizeof b, i18n("falta 1 título para %s"), i18n(fm_nivel_nome(nv + 1)));
      else snprintf(b, sizeof b, i18n("faltam %d títulos para %s"), falta, i18n(fm_nivel_nome(nv + 1)));
      x += fcSep(TXT_CB_24B, x, y, aa);
      fcTexto(TXT_CB_24B, b, NV_C_GLASS_FG_88, x, y, aa);
    } }
  // Fila de cartazes: vistos (104 x 156, passo 116), o proximo (160 x 240) e ate dois a ver.
  // Com foco (zona 7) o cartaz cresce em $focus-scale com a elevacao do vidro
  // e o nome aparece embaixo, como na grade da Filmografia.
  { float aa = a * e1, oy = (1.0f - e1) * dy;
    FcCqFila fl;
    fcCqFila(d, papel, nx, &fl);
    for (int i = 0; i < fl.n; i++) {
      const FmCredito *c = &d->c[fl.idx[i]];
      const FmEstado *s = &d->st[fl.idx[i]];
      const int focado = aba == 3 && fcZona == 7 && i == fcCqCol && !camada;
      float x = fl.x[i], f = fcFoco(700 + i, focado), sc = foco_vivo_escala(&fcFocoDono, 700 + i, focado, NV_FOCUS_SCALE);
      GfxRect r = fl.tipo[i] == 1 ? (GfxRect){ x, 296.0f + oy, 160.0f, 240.0f } : (GfxRect){ x, 380.0f + oy, 104.0f, 156.0f };
      if (f > 0.01f) {
        GfxRect g = { r.x - r.w * (sc - 1) * 0.5f, r.y - r.h * (sc - 1) * 0.5f, r.w * sc, r.h * sc };
        gfx_vidro_elevacao(g, f, aa);
      }
      GfxTransforma mt = gfx_item_ini(r, sc);
      if (fl.tipo[i] == 0) {
        float rr = 12.0f / r.h;
        fcCartaz(c, r, "w185", aa);
        gfx_cor(r, rr, GFX_TOK_RGB(NV_C_GLASS_BG), 0.65f * (1.0f - 0.5f * f) * aa);
        gfx_anel(r, rr, 1.0f, 1, 1, 1, 0.10f * aa);
        gfx_anel((GfxRect){ x + 24.0f, r.y + 30.0f, 56.0f, 56.0f }, 0.5f, 2.0f, 1, 1, 1, 0.40f * aa);
        gfx_cor((GfxRect){ x + 30.0f, r.y + 36.0f, 44.0f, 44.0f }, 0.5f, 1, 1, 1, aa);
        fcIcone("aj_check", x + 38.0f, r.y + 44.0f, 28.0f, NV_C_GLASS_BG, aa);
        { const char *v = i18n("VISTO"); float w = txt_tracking(TXT_CB_14B, v, 255, 255, 255, -1.0f, 0, 0, 2.0f);
          txt_tracking(TXT_CB_14B, v, 255, 255, 255, x + (104.0f - w) * 0.5f, r.y + 96.0f, aa, 2.0f); }
        gfx_cor((GfxRect){ x + 8.0f, r.y + 142.0f, 88.0f, 4.0f }, 0.5f, 1, 1, 1, aa);
      } else if (fl.tipo[i] == 1) {
        float pos[2] = { 0.0f, 1.0f };
        unsigned cor[2] = { NV_C_FLOW00_TRANSPARENT, NV_C_BIBLIO_CONTACT };
        fcCartaz(c, r, "w342", aa);
        if (s->estado == FM_ANDA) {
          float v = c->tv && c->eps ? (float)s->epsVistos / (float)c->eps : (float)s->pct / 100.0f;
          cor[1] = (cor[1] & 0xFFFFFF00u) | (unsigned)(217.0f * aa);
          gfx_degrade((GfxRect){ r.x, r.y + 150.0f, 160.0f, 90.0f }, 16.0f, 0, 2, pos, cor);
          gfx_cor((GfxRect){ r.x + 12.0f, r.y + 222.0f, 136.0f, 6.0f }, 0.5f, 1, 1, 1, 0.25f * aa);
          gfx_cor((GfxRect){ r.x + 12.0f, r.y + 222.0f, 136.0f * anim_clamp(v, 0, 1), 6.0f }, 0.5f, ar, ag, ab, aa);
        }
      } else {
        fcCartaz(c, r, "w185", aa * (0.3f + 0.7f * f));   // CF-11: a ver, apagado
        gfx_anel(r, 12.0f / r.h, 1.0f, 1, 1, 1, 0.20f * aa);
      }
      gfx_transforma_por(mt);
      // Nome do cartaz em foco, sob a fila (o proximo ja tem o nome em Em foco).
      if (f > 0.01f && fl.tipo[i] != 1) {
        float w = fcLarg(TXT_CB_22B, c->titulo), tx = fminf(x, 1640.0f - fminf(w, 520.0f));
        fcTextoCorta(TXT_CB_22B, c->titulo, NV_C_GLASS_FG, fmaxf(120.0f, tx), 552.0f + oy, 520.0f, aa * f);
      }
    }
    if (fl.resto > 0) {
      snprintf(b, sizeof b, "+%d", fl.resto);
      fcTexto(TXT_CB_24B, b, NV_C_GLASS_FG, fl.xResto, 429.0f + oy, aa);
      fcTexto(TXT_CB_22M, i18n("a ver"), NV_C_GLASS_FG_62, fl.xResto, 460.0f + oy, aa);
    } }
  // Regua dos niveis 1 a 3 (a 4a e a medalha), enche ate os vistos (M-15).
  { float aa = a * e1, w = 1488.0f, y = 604.0f + (1.0f - e1) * dy, fimRot = 0.0f;
    float alvo = anim_politica_reduzida || fcAbaT > 0.24f ? frac : 0.0f;
    fcTrilha = anim_politica_reduzida ? alvo : anim_mola2(&fcTrilhaV, fcTrilha, alvo, fcDt, NV_MOTION_GLIDE_W);
    gfx_cor((GfxRect){ 120.0f, y, w, 4.0f }, 0.5f, 1, 1, 1, 0.14f * aa);
    if (fcTrilha > 0.001f) gfx_cor((GfxRect){ 120.0f, y, w * fcTrilha, 4.0f }, 0.5f, 1, 1, 1, aa);
    for (int lv = 1; lv <= 3; lv++) {
      int prec = fm_precisa(lv, q->total);
      float cx = 120.0f + w * (q->total ? (float)prec / (float)q->total : 0.0f), lx, sx, wn, ws;
      GfxRect dot = { cx - 10.0f, y - 8.0f, 20.0f, 20.0f };
      if (nv >= lv) gfx_cor(dot, 0.5f, 1, 1, 1, aa);
      else { gfx_cor(dot, 0.5f, GFX_TOK_RGB(NV_C_GLASS_BG), aa); gfx_anel(dot, 0.5f, 2.0f, 1, 1, 1, 0.40f * aa); }
      snprintf(b, sizeof b, i18n(prec == 1 ? "%d título" : "%d títulos"), prec);
      if (nv >= lv) snprintf(b + strlen(b), sizeof b - strlen(b), "   ·   %s", i18n("alcançado"));
      else if (lv == nv + 1) { snprintf(t, sizeof t, i18n("faltam %d"), prec - q->visto); snprintf(b + strlen(b), sizeof b - strlen(b), "   ·   %s", t); }
      wn = fcLarg(TXT_CB_22B, i18n(fm_nivel_nome(lv))); ws = fcLarg(TXT_CB_22M, b);
      lx = fmaxf(120.0f, cx - wn * 0.5f); sx = fmaxf(120.0f, cx - ws * 0.5f);
      if (fminf(lx, sx) < fimRot + 24.0f || fmaxf(lx + wn, sx + ws) > 1560.0f) continue;   // regua curta: nao sobrepor
      fcTexto(TXT_CB_22B, i18n(fm_nivel_nome(lv)), NV_C_GLASS_FG, lx, y + 28.0f, aa);
      fcTexto(TXT_CB_22M, b, NV_C_GLASS_FG_62, sx, y + 57.0f, aa);
      fimRot = fmaxf(lx + wn, sx + ws);
    }
    gfx_cor((GfxRect){ 120.0f + w * fcTrilha - 14.0f, y - 12.0f, 28.0f, 28.0f }, 0.5f, 1, 1, 1, aa); }
  // Medalha do objetivo (Filmografia completa): anel com o avanco e o retrato.
  { float aa = a * e1, oy = (1.0f - e1) * dy;
    GfxRect g = { 1592.0f, 506.0f + oy, 200.0f, 200.0f }, an = { 1608.0f, 522.0f + oy, 168.0f, 168.0f };
    GfxRect m = { 1624.0f, 538.0f + oy, 136.0f, 136.0f };
    float gp[2] = { 0.0f, 1.0f }, mp[2] = { 0.0f, 1.0f };
    unsigned gc[2] = { 0xFFFFFF00u | (unsigned)(31.0f * aa), 0xFFFFFF00u };
    unsigned mc[2] = { 0x2A2E3500u | (unsigned)(179.0f * aa), 0x0C0E1200u | (unsigned)(242.0f * aa) };
    const char *foto = pessoa_foto();
    GLuint ft = foto && foto[0] ? tex_obter_larg(foto, 136) : 0;
    gfx_degrade_radial(g, 0.5f, 0.5f, 0.5f, 0.5f, 2, gp, gc);
    gfx_anel(an, 0.5f, 6.7f, 1, 1, 1, 0.12f * aa);
    if (fcTrilha > 0.001f) gfx_arco(an, 6.7f, 0.0f, fcTrilha, 1, 1, 1, aa);
    if (ft) gfx_arte_cover(m, ft, tex_aspecto(foto), m.h * 0.5f, 0, 0.35f * aa);
    gfx_degrade(m, 68.0f, 0, 2, mp, mc);
    gfx_anel(m, 0.5f, 1.0f, 1, 1, 1, 0.20f * aa);
    gfx_anel((GfxRect){ 1634.0f, 548.0f + oy, 116.0f, 116.0f }, 0.5f, 1.0f, 1, 1, 1, 0.10f * aa);
    snprintf(b, sizeof b, "%d", q->total);
    fcTexto(TXT_CB_32B, b, NV_C_GLASS_FG, 1692.0f - fcLarg(TXT_CB_32B, b) * 0.5f, 578.0f + oy, aa);
    { const char *u = i18n("TÍTULOS"); float w = txt_tracking(TXT_CB_14B, u, GFX_TOK_BYTES(NV_C_GLASS_FG_62), -1.0f, 0, 0, 2.0f);
      txt_tracking(TXT_CB_14B, u, GFX_TOK_BYTES(NV_C_GLASS_FG_62), 1692.0f - w * 0.5f, 617.0f + oy, aa * GFX_TOK_A(NV_C_GLASS_FG_62), 2.0f); }
    { const char *nm = i18n(fm_nivel_nome(4));
      fcTexto(TXT_CB_22B, nm, NV_C_GLASS_FG, 1692.0f - fcLarg(TXT_CB_22B, nm) * 0.5f, 700.0f + oy, aa);
      if (nv >= 4) snprintf(b, sizeof b, "%s", i18n("concluída"));
      else { snprintf(t, sizeof t, i18n("faltam %d"), q->total - q->visto); snprintf(b, sizeof b, "%s   ·   %s", i18n("objetivo"), t); }
      fcTexto(TXT_CB_22M, b, NV_C_GLASS_FG_62, fminf(1692.0f - fcLarg(TXT_CB_22M, b) * 0.5f, 1800.0f - fcLarg(TXT_CB_22M, b)), 729.0f + oy, aa); } }
  // Fios das colunas.
  { float aa = a * e2;
    gfx_cor((GfxRect){ 120.0f, 770.0f, 1680.0f, 1.0f }, 0, 1, 1, 1, 0.12f * aa);
    gfx_cor((GfxRect){ 776.0f, 792.0f, 1.0f, 216.0f }, 0, 1, 1, 1, 0.08f * aa);
    gfx_cor((GfxRect){ 1248.0f, 792.0f, 1.0f, 216.0f }, 0, 1, 1, 1, 0.08f * aa); }
  // Em foco: o proximo a ver, Continuar e Ja vi.
  { float aa = a * e2, y = 792.0f + (1.0f - e2) * dy;
    const char *p2[2] = { i18n("Em foco"), i18n("próximo a ver") };
    fcLinha(p2, 2, NV_C_GLASS_FG_62, 120.0f, y, 640.0f, aa);
    if (nx >= 0) {
      const FmCredito *c = &d->c[nx];
      const FmEstado *s = &d->st[nx];
      char ano[16] = "", rot[120], per[FM_PAP], como[160] = "", a1[80], a2[80], conta[120] = "";
      const char *p3[3];
      txt_cabe_bruta(TXT_CB_32B, c->titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 120.0f, y + 35.0f, 640.0f, 0.75f, aa);
      if (c->tv) snprintf(ano, sizeof ano, "%s", i18n("Série")); else if (c->ano > 0) snprintf(ano, sizeof ano, "%d", c->ano);
      fm_rotulo(c, rot, sizeof rot, i18n);
      fm_personagem(c, per, sizeof per);
      if (per[0] && (c->papeis & FM_ATUA)) snprintf(como, sizeof como, i18n("como %s"), per);
      p3[0] = ano; p3[1] = rot; p3[2] = como;
      fcLinha(p3, 3, NV_C_GLASS_FG_88, 120.0f, y + 82.0f, 640.0f, aa);
      fcAndamento(c, s, a1, sizeof a1, a2, sizeof a2);
      if (c->tv && c->eps > s->epsVistos && s->estado == FM_ANDA) snprintf(conta, sizeof conta, i18n("ao ver os %d que faltam: %d de %d"), c->eps - s->epsVistos, q->visto + 1, q->total);
      else snprintf(conta, sizeof conta, i18n("ao terminar: %d de %d"), q->visto + 1, q->total);
      p3[0] = a1; p3[1] = conta;
      fcLinha(p3, 2, NV_C_GLASS_FG_62, 120.0f, y + 117.0f, 640.0f, aa);
      { float bx = 120.0f;
        bx += fcCqBotao(bx, y + 164.0f, "aj_play", i18n(fcRotuloAcao(s)), fcPeMov(&fcMovA, 0, 130, fcZona == 1 && fcAcao == 0 && aba == 3), aa) + 12.0f;
        fcCqBotao(bx, y + 164.0f, "aj_check", i18n("Já vi"), fcPeMov(&fcMovA, 1, 131, fcZona == 1 && fcAcao == 1 && aba == 3), aa); }
    } else
      txt_bloco(TXT_CB_22M, "Você já viu todos os títulos desta trilha.", GFX_TOK_BYTES(NV_C_GLASS_FG_88),
                120.0f, y + 35.0f, 640.0f, 27.0f, aa * GFX_TOK_A(NV_C_GLASS_FG_88), 3); }
  // Outras conquistas com ele/ela.
  { float aa = a * e2, y = 792.0f + (1.0f - e2) * dy;
    int outras = 0;
    for (int i = 0; i < n; i++) outras += !cq[i].trilha;
    if (outras) {
      fcTexto(TXT_CB_22B, i18n(gen == 1 ? "Outras conquistas com ela" : gen == 2 ? "Outras conquistas com ele" : "Outras conquistas"),
              NV_C_GLASS_FG_62, 800.0f, y, aa);
      y += 43.0f;
      for (int i = 0; i < n && y < 1010.0f; i++) {
        const FmConquista *o = &cq[i];
        if (o->trilha) continue;
        fcIcone(o->nivel ? "aj_circle-check" : o->visto ? "aj_contrast" : "aj_circle", 800.0f, y, 28.0f, o->nivel ? NV_C_GLASS_FG : NV_C_GLASS_FG_62, aa);
        fcTextoCorta(TXT_CB_22B, o->nome, NV_C_GLASS_FG, 844.0f, y, 380.0f, aa);
        snprintf(b, sizeof b, i18n("%d de %d"), o->visto, o->total);
        t[0] = 0;
        if (o->nivel) snprintf(t, sizeof t, "%s", i18n("concluída"));
        else if (strstr(o->chave, "/ponta")) {
          int pa = -1, pz = -1;
          for (int k = 0; k < d->n; k++) {
            const FmCredito *c = &d->c[k];
            if (c->ruido || c->proximo || c->ano <= 0) continue;
            if (pa < 0 || c->ano < d->c[pa].ano) pa = k;
            if (pz < 0 || c->ano >= d->c[pz].ano) pz = k;
          }
          if (pa >= 0 && pz >= 0) {
            int va = fm_conta(&d->st[pa]), vz = fm_conta(&d->st[pz]);
            if (!va && !vz) snprintf(t, sizeof t, i18n("falta a estreia (%d)"), d->c[pa].ano);
            else if (!va) snprintf(t, sizeof t, i18n("falta %s (%d)"), d->c[pa].titulo, d->c[pa].ano);
            else if (!vz) snprintf(t, sizeof t, i18n("falta %s (%d)"), d->c[pz].titulo, d->c[pz].ano);
          }
        }
        { const char *p2b[2] = { b, t }; fcLinha(p2b, 2, NV_C_GLASS_FG_62, 844.0f, y + 29.0f, 380.0f, aa); }
        y += 72.0f;
      }
    } }
  // Como conta.
  { float aa = a * e3, y = 792.0f + (1.0f - e3) * dy;
    const char *p[4];
    char ult[200];
    int np = 0;
    snprintf(ult, sizeof ult, i18n("Depois da completa vem Em ordem: os %d na ordem de lançamento."), q->total);
    p[np++] = i18n("Vale o histórico do Nuvio, do Trakt e do Simkl.");
    if (temTv) p[np++] = i18n(gen == 1 ? "Série conta com todos os episódios em que ela aparece."
                              : gen == 2 ? "Série conta com todos os episódios em que ele aparece."
                                         : "Série conta com todos os episódios em que a pessoa aparece.");
    p[np++] = i18n("Já vi conta depois das perguntas.");
    if (!temTv) p[np++] = i18n("Participações e estreias futuras ficam fora.");
    p[np++] = ult;
    fcTexto(TXT_CB_22B, i18n("Como conta"), NV_C_GLASS_FG_62, 1272.0f, y, aa);
    y += 37.0f;
    for (int i = 0; i < np; i++)
      y += txt_bloco_bruto(TXT_CB_22M, p[i], GFX_TOK_BYTES(NV_C_GLASS_FG_88), 1272.0f, y, 528.0f, 27.0f,
                           aa * GFX_TOK_A(NV_C_GLASS_FG_88), 3) + 10.0f; }
}

// ---- teclas -------------------------------------------------------------------
// Conquistas: abas ↓ fila de cartazes (zona 7) ↓ Continuar / Ja vi (zona 1).
// Na fila, ← → andam entre os cartazes e OK abre as opcoes do titulo (o
// proximo a ver abre direto, como Continuar). Sem proximo a ver, ↓ para na
// fila; sem trilha, nada recebe foco e o foco fica nas abas. Devolve 1 quando
// tratou a tecla. k == 0 so acerta a zona.
static int fcCqTecla(const FdFicha *d, SDL_Keycode k, int ok) {
  FmConquista cq[FM_CQ_MAX];
  int n = fm_conquistas(d->pessoa, pessoa_nome(), d->c, d->st, d->n, cq), tr, papel, motivo, nivel, nx = -1;
  FcCqFila fl;
  papel = fcTrilhaPapel(cq, n, &tr);
  memset(&fl, 0, sizeof fl);
  if (tr >= 0) { nx = fm_proximo(d->c, d->st, d->n, papel, cq, n, &motivo, &nivel); fcCqFila(d, papel, nx, &fl); }
  if (fcZona == 7 && !fl.n) fcZona = nx >= 0 ? 1 : 0;
  if (fcZona == 1 && nx < 0) fcZona = fl.n ? 7 : 0;
  if (fcZona == 7 && (fcCqCol < 0 || fcCqCol >= fl.n)) fcCqCol = fl.foco0;
  if (!k) return 1;
  if (fcZona == 0) { if (k == SDLK_DOWN || ok) fcBaterY(1); return 1; }
  if (fcZona == 7) {
    if (k == SDLK_UP) fcZona = 0;
    else if (k == SDLK_DOWN) { if (nx >= 0) { fcZona = 1; fcAcao = 0; } else fcBaterY(1); }
    else if (k == SDLK_LEFT) { if (fcCqCol > 0) fcCqCol--; else fcBater(-1); }
    else if (k == SDLK_RIGHT) { if (fcCqCol + 1 < fl.n) fcCqCol++; else fcBater(1); }
    else if (ok) { if (fl.idx[fcCqCol] == nx) pedido = nx; else folha(fl.idx[fcCqCol]); }
    return 1;
  }
  if (fcZona == 1 && k == SDLK_UP) { fcZona = fl.n ? 7 : 0; fcCqCol = fl.foco0; return 1; }
  if (fcZona == 1 && k == SDLK_DOWN) { fcBaterY(1); return 1; }
  return 0;
}
static int fcEvento(const SDL_Event *e) {
  const FdFicha *d = fd_ficha();
  SDL_Keycode k;
  int ok, pos;
  if (e->type != SDL_KEYDOWN) return 0;
  if (conquistas_aviso_evento(e)) return 0;
  k = e->key.keysym.sym;
  fcRepete = e->key.repeat;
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
    else if (k == SDLK_UP) fcBaterY(-1);
    else if (ok) { if (fcHdr == 0) fd_seguir(); else fcCacar(d); }
    return 0;
  }
  if (fcZona == 0) {
    if (k == SDLK_UP) { fcZona = 4; fcHdr = 0; return 0; }
    if (k == SDLK_LEFT || k == SDLK_RIGHT) {
      int nova = aba + (k == SDLK_RIGHT ? 1 : -1);
      if (nova < 0 || nova > 3) fcBater(k == SDLK_RIGHT ? 1 : -1);
      else { fcAbaAnt = aba; fcTrocarAba(nova); }
    } else if (k == SDLK_DOWN || ok) {
      fcZona = aba == 3 ? 7 : 1; fcCol = aba == 1 ? fcColChip : 0; fcAcao = 0; fcCqCol = -1;
      if (aba == 3) fcCqTecla(d, 0, 0);   // acerta o foco: cartaz, botoes ou nada
    }
    return 0;
  }
  if (aba == 3 && fcCqTecla(d, k, ok)) return 0;
  // Sobre e Conquistas: um foco so; ← → trocam de aba.
  if (aba >= 2) {
    if (k == SDLK_UP) fcZona = 0;
    else if (aba == 3 && k == SDLK_RIGHT && fcAcao == 0) fcAcao = 1;   // CF-11: Continuar -> Ja vi
    else if (aba == 3 && k == SDLK_LEFT && fcAcao == 1) fcAcao = 0;
    else if (k == SDLK_LEFT || k == SDLK_RIGHT) {
      int nova = aba + (k == SDLK_RIGHT ? 1 : -1);
      if (nova > 3) fcBater(1); else { fcAbaAnt = aba; fcTrocarAba(nova); }
    } else if (k == SDLK_DOWN) fcBaterY(1);
    else if (ok && aba == 2) { camada = 5; bioPagina = 0; }
    else if (ok && aba == 3) {
      FmConquista cq[FM_CQ_MAX];
      int motivo, nivel, n = fm_conquistas(d->pessoa, pessoa_nome(), d->c, d->st, d->n, cq), tr, papel, nx;
      papel = fcTrilhaPapel(cq, n, &tr);
      nx = fm_proximo(d->c, d->st, d->n, papel, cq, n, &motivo, &nivel);
      if (nx >= 0 && fcAcao == 1) { folha(nx); { int o[5], no = opcoes(o); for (int i = 0; i < no; i++) if (o[i] == 1) op = i; } }
      else if (nx >= 0) pedido = nx;
    }
    return 0;
  }
  if (aba == 1) {
    if (fcZona == 1) {
      if (k == SDLK_UP) fcZona = 0;
      else if (k == SDLK_LEFT) { if (fcCol > 0) fcCol--; else fcBater(-1); fcColChip = fcCol; }
      else if (k == SDLK_RIGHT) { if (fcCol < 4) fcCol++; else fcBater(1); fcColChip = fcCol; }
      else if (k == SDLK_DOWN) { if (ni) { fcColChip = fcCol; fcZona = 2; fcCol = 0; } else fcBaterY(1); }
      else if (ok) {
        fcGradeGuardar();
        if (fcCol < 4) fm_girar(&filtro, fcCol); else ruido = !ruido;
        fcAbaT = 0.0f; fcRolar = fcRolarV = 0;
      }
    } else if (fcZona == 6) {
      // Outros papeis (CF-08/09): OK troca o filtro de papel.
      int l[FM_P_N], n = fcOutrosLista(fd_ficha(), l);
      if (fcCol >= n) fcCol = n ? n - 1 : 0;
      if (k == SDLK_UP) { fcZona = 2; fcCol = fcColGr; }
      else if (k == SDLK_LEFT) { if (fcCol > 0) fcCol--; else fcBater(-1); }
      else if (k == SDLK_RIGHT) { if (fcCol + 1 < n) fcCol++; else fcBater(1); }
      else if (k == SDLK_DOWN) fcBaterY(1);
      else if (ok && n) {
        fcGradeGuardar();
        filtro.papel = l[fcCol];
        fcAbaT = 0.0f; fcRolar = fcRolarV = 0;
        fcZona = 1; fcCol = fcColChip = 2;
      }
    } else {
      int c = fcCol % FC_GR_COLS, l[FM_P_N];
      if (k == SDLK_UP) { if (fcCol >= FC_GR_COLS) fcCol -= FC_GR_COLS; else { fcZona = 1; fcCol = fcColChip; } }
      else if (k == SDLK_DOWN) {
        if (fcCol + FC_GR_COLS < ni) fcCol += FC_GR_COLS;
        else if ((fcCol / FC_GR_COLS + 1) * FC_GR_COLS < ni) fcCol = ni - 1;
        else if (filtro.papel != FM_P_TODOS && fcOutrosLista(fd_ficha(), l) > 0) { fcColGr = fcCol; fcZona = 6; fcCol = 0; }
        else fcBaterY(1);
      }
      else if (ok && fcCol < ni && ni == 1 && filtro.papel != FM_P_TODOS) pedido = indices[0];  // "Ver título"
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
    else if (k == SDLK_DOWN) fcBaterY(1);
    else if (k == SDLK_LEFT || k == SDLK_RIGHT) { int dir = k == SDLK_RIGHT ? 1 : -1; if (!fcCapPasso(d, dir)) fcBater(dir); }
  } else {
    if (k == SDLK_UP) fcZona = 1;
    else if (k == SDLK_DOWN) fcZona = 5;
    else if (k == SDLK_LEFT || k == SDLK_RIGHT || ok) {
      // Botao Papel (CS-01): OK gira para o proximo papel com titulos (volta
      // a Todas depois do ultimo); ← → andam um papel, sem dar a volta.
      int dir = k == SDLK_LEFT ? -1 : 1, novo = fcPapel, vv, tt;
      do {
        novo += dir;
        if (ok && novo > 4) novo = 0;
        if (novo < 0 || novo > 4) break;
        fcVistoPapel(d, novo, &vv, &tt);
      } while (novo != fcPapel && novo != 0 && tt == 0);
      if (novo < 0 || novo > 4 || novo == fcPapel) { fcBater(dir); return 0; }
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
        fcTrocarTitulo(achou, dir);
      } else if (!fcNo) fcBater(dir);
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
  const int cede = fcBorda.x != 0.0f || fcBordaY.x != 0.0f;
  // O chao e a arte cobrem a pagina do titulo antes de o texto entrar: os dois
  // nomes nunca se leem um por cima do outro. Na volta, o contrario.
  float cont = anim_clamp((a - 0.5f) / 0.5f, 0.0f, 1.0f);
  a = anim_clamp(1.6f * a, 0.0f, 1.0f);
  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, GFX_TOK_RGB(NV_C_BG_NEUTRAL), a);
  if (d->pronto && aba == 0 && fcAtual >= 0) fcFundo(d, -1, a);
  if (d->pronto && aba == 1 && ni == 1 && filtro.papel != FM_P_TODOS && d->c[indices[0]].fundo[0]) fcFundo(d, indices[0], a * fcCascata(0));
  if (d->pronto && aba == 3) fcCqFundo(a * fcCascata(0));   // atras da barra de cima
  a = cont;
  if (cede && fcBordaBarra) gfx_transformar(0, 0, 1, fcBorda.x, fcBordaY.x);
  fcBarra(a);
  if (cede && fcBordaBarra) gfx_sem_transformar();
  if (!d->pronto) {
    t21_estado((GfxRect){ 120.0f, 300.0f, 1680.0f, 430.0f }, pessoa_falhou() ? T21_ERROR : T21_LOADING, "aj_user",
               i18n(pessoa_falhou() ? "Serviço indisponível" : "Carregando…"), NULL, NULL, tempo, a);
    return;
  }
  if (cede && !fcBordaBarra) gfx_transformar(0, 0, 1, fcBorda.x, fcBordaY.x);
  // A aba que sai some da pose em que estava enquanto a nova entra em cascata (M-15).
  { float dur = anim_politica_reduzida ? NV_MOTION_FADE_REDUCED_MS / 1000.0f : FC_SAI_S;
    if (fcAbaAnt >= 0 && fcAbaAnt != aba && fcAbaT < dur) {
      fcSaindo = 1;
      fcAba(d, fcAbaAnt, a * fcAbaDe * (1.0f - fcAbaT / dur));
      fcSaindo = 0;
    } }
  fcAba(d, aba, a);
  if (cede && !fcBordaBarra) gfx_sem_transformar();
}
