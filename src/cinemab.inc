// CINEMA B (Fluxo 02 · cinema-b.md, direcao aprovada em 16/12/2026).
//
// O estilo de pagina Vitrine passa a ser o layout Cinema B: UMA SECAO POR
// TELA, um foco por secao, acoes em vidro. O hero e a "Visao geral" (CB-01,
// desenhado por dethero com d.vitrine); Baixo no hero abre a primeira secao e
// o menu de secoes no topo. Cima/Baixo trocam de secao um toque por vez, pulam
// as que nao tem dado e batem no limite em Detalhes; na primeira, Cima volta
// ao hero. Voltar em qualquer secao volta ao hero.
//
// Incluido por detail.c (le os estaticos da pagina): nada aqui e publico.
// Lotes de cinema-b/LOTES.md: CB-1 (estrutura e menu) neste arquivo; o
// conteudo de cada secao entra nos lotes CB-2 a CB-6.
#include "cbartes.h"

// Tokens novos do Fluxo02.pen (pendencia 3, 16/12/2026) ainda sem o cabecalho
// gerado: a curadoria leva para componentes2.lib.pen e o gerador escreve
// NV_MOTION_*_MS. Ate la, os mesmos valores.
#ifndef NV_MOTION_DWELL_MS
#define NV_MOTION_DWELL_MS 500
#endif
#ifndef NV_MOTION_PREVIEW_WAIT_MS
#define NV_MOTION_PREVIEW_WAIT_MS 1500
#endif
#ifndef NV_MOTION_MENU_REST_MS
#define NV_MOTION_MENU_REST_MS 2000
#endif
#ifndef NV_MOTION_OSD_MS
#define NV_MOTION_OSD_MS 2500
#endif

enum { CB_EPI, CB_PROG, CB_AVAL, CB_SOBRE, CB_ELENCO, CB_TRAIL, CB_MUSICA, CB_RESEN, CB_CIT,
       CB_DET, CB_NSEC };
static const char *const CB_NOME[CB_NSEC] = {
  "Episódios", "Progresso", "Avaliações", "Sobre", "Elenco", "Trailers", "Música",
  "Resenhas", "Citações", "Detalhes" };

// ---- medidas das pranchas (CB-02 a7mk1, CB-18 I8mxJ) ----------------------
#define CB_MARGEM      120.0f
#define CB_MENU_Y      28.0f    // a pilula do menu: 67 de altura, 6 de respiro
#define CB_MENU_H      67.0f
#define CB_MENU_PAD    6.0f
#define CB_ITEM_H      55.0f
#define CB_ITEM_PAD    24.0f
#define CB_ITEM_VAO    4.0f
#define CB_SETA_W      42.0f    // zona da seta de "mais secoes"
#define CB_SETA        26.0f
#define CB_JANELA      5        // secoes visiveis no menu aberto
#define CB_LOGO_X      120.0f
#define CB_LOGO_Y      44.0f
#define CB_LOGO_H      36.0f
#define CB_LOGO_WMAX   356.0f
#define CB_DICA_Y      972.0f   // "⌄ Citações": rotulo 26/600 em y 972
#define CB_DICA_ICONE  26.0f
#define CB_DICA_VAO    8.0f
#define CB_IMAGENS     6        // secoes de arte escolhida (Avaliacoes..Detalhes)

// ---- estado ----------------------------------------------------------------
static int   cbLista[CB_NSEC + 1], cbN;   // [0] = Visao geral (-1); 1..cbN secoes
static int   cbAt, cbDe = -1;             // posicao atual e a que esta saindo
static float cbVis;                       // 0 hero .. 1 secoes
static float cbSaida;                     // o conteudo que sai (1 -> 0)
static float cbRelogio;                   // segundos desde que o conteudo novo entrou
static Uint32 cbUltTecla, cbQuadroEm;
static float cbMenuW = 1.0f, cbMenuRot = 1.0f;   // anim_expande do menu
static float cbMarcaX, cbMarcaV, cbMarcaW, cbMarcaWV;
static int   cbMarcaPronta;
static int   cbFoco[CB_NSEC];
static AnimBorda cbBorda;
static char  cbIdTitulo[64];
// A arte em cena e a que esta saindo (a troca so comeca com a nova pronta).
static char  cbArte[512], cbArteAnt[512];
static float cbArteT = 1.0f;

static int cbAtivo(void) {
#ifdef NV_TOUCH_UI
  return 0;
#else
  if (!heroSpecAtivo() || !estiloVitrine()) return 0;
#ifdef NV_DESKTOP_UI
  if (layout_desktop_ativo()) return 0;
#endif
  return 1;
#endif
}
static int cbSecao(void) { return cbAt > 0 && cbAt <= cbN ? cbLista[cbAt] : -1; }

// Quais secoes tem dado. Pular as vazias e regra do contrato de navegacao.
static int cbTem(int s) {
  const CatItem *ci = cat_item(idx);
  if (!ci) return 0;
  switch (s) {
    case CB_EPI:    return ehSerie() && secaoN(SEC_EPISODIOS) > 0;
    case CB_PROG: {
      if (ehSerie()) { int v = 0, t = 0; extras_progresso_serie(&v, &t); return t > 0 && v > 0; }
      return ci->progresso > 0;
    }
    case CB_AVAL:   return 1;
    case CB_SOBRE:  { const char *s0 = sinopseDe(idx); return s0 && s0[0]; }
    case CB_ELENCO: return ci->nElenco > 0;
    case CB_TRAIL:  return extras_n_trailers() > 0;
    case CB_MUSICA: return secaoN(SEC_MUSICAS) > 0;
    case CB_RESEN:  return extras_n_comentarios() > 0;
    case CB_CIT:    return secaoN(SEC_FRASES) > 0;
    case CB_DET:    return 1;
  }
  return 0;
}
// A lista muda quando um dado chega: o foco fica na MESMA secao.
static void cbMontar(void) {
  int cur = cbSecao(), s, k = 0;
  cbLista[k++] = -1;
  for (s = 0; s < CB_NSEC; s++) if (cbTem(s)) cbLista[k++] = s;
  cbN = k - 1;
  if (cur >= 0) {
    int achou = 0;
    for (s = 1; s <= cbN; s++) if (cbLista[s] == cur) { cbAt = s; achou = 1; break; }
    if (!achou && cbAt > cbN) cbAt = cbN;
  }
  if (cbAt > cbN) cbAt = cbN;
}
static void cbReiniciar(void) {
  const CatItem *ci = cat_item(idx);
  memset(cbFoco, 0, sizeof cbFoco);
  cbAt = 0; cbDe = -1; cbVis = 0.0f; cbSaida = 0.0f; cbRelogio = 0.0f;
  cbMenuW = cbMenuRot = 1.0f; cbMarcaPronta = 0;
  cbArte[0] = cbArteAnt[0] = 0; cbArteT = 1.0f;
  memset(&cbBorda, 0, sizeof cbBorda);
  if (ci) cbartes_pedir(ci, arteDe(idx));
}
static void cbConferirTitulo(void) {
  const CatItem *ci = cat_item(idx);
  const char *id = ci ? ci->imdb : "";
  if (strcmp(id, cbIdTitulo)) {
    snprintf(cbIdTitulo, sizeof cbIdTitulo, "%s", id);
    cbReiniciar();
  }
}

// ---- arte por secao (cinema-b.md · Artes, regra de 16/12/2026) -------------
// Hero e Progresso: a arte do titulo. Episodios: a foto do episodio em foco.
// Trailers: a miniatura do video em foco. Musica: fundo escuro (CB-11). As
// outras seis: os fundos sem texto do TMDB, na ordem, sem repetir o do hero;
// sem fundos bastantes, repete a do hero.
static const char *cbArteEpisodio(void);
static const char *cbArteTrailer(void);
static const char *cbArteUrl(int s) {
  const char *hero = arteDe(idx);
  int ordem = -1, k, i, n;
  switch (s) {
    case CB_PROG:   return hero;
    case CB_EPI:    { const char *u = cbArteEpisodio(); return u ? u : hero; }
    case CB_TRAIL:  { const char *u = cbArteTrailer(); return u ? u : hero; }
    case CB_MUSICA: return NULL;
    case CB_AVAL:   ordem = 0; break;
    case CB_SOBRE:  ordem = 1; break;
    case CB_ELENCO: ordem = 2; break;
    case CB_RESEN:  ordem = 3; break;
    case CB_CIT:    ordem = 4; break;
    case CB_DET:    ordem = 5; break;
  }
  if (ordem < 0) return hero;
  n = cbartes_n();
  for (i = 0, k = 0; i < n; i++) {
    const char *u = cbartes_url(i);
    if (!u || (hero && artehero_mesma_foto(u, hero))) continue;
    if (k++ == ordem) return u;
  }
  return hero;
}

// Os veus de cada prancha. Rotacao do Pencil: 180 = de cima para baixo, 0 =
// de baixo para cima, 270 = da esquerda para a direita. Paradas em
// $flow00-hero-scrim-65 (A6), -90 (E6), aberto (00) e $bg-neutral (FF).
#define CB_S65  0x080809A6u
#define CB_S90  0x080809E6u
#define CB_S00  0x08080900u
#define CB_SBG  0x080809FFu
typedef struct { int n; float p[7]; unsigned c[7]; } CbDeg;
static const CbDeg CB_V_EPI   = { 7, { 0, .14f, .26f, .35f, .44f, .79f, .89f },
                                  { CB_S65, CB_S00, CB_S00, CB_S65, CB_S90, CB_SBG, CB_SBG } };
static const CbDeg CB_V_AVAL  = { 7, { 0, .2f, .46f, .66f, .8f, .94f, 1 },
                                  { CB_S65, CB_S00, CB_S00, CB_S65, CB_S90, CB_SBG, CB_SBG } };
static const CbDeg CB_V_RESEN = { 7, { 0, .2f, .34f, .5f, .68f, .94f, 1 },
                                  { CB_S65, CB_S00, CB_S00, CB_S65, CB_S90, CB_SBG, CB_SBG } };
static const CbDeg CB_V_SOBRE = { 5, { 0, .2f, .7f, .9f, 1 }, { CB_S65, CB_S00, CB_S00, CB_S90, CB_SBG } };
static const CbDeg CB_V_DET   = { 5, { 0, .2f, .72f, .92f, 1 }, { CB_S65, CB_S00, CB_S00, CB_S90, CB_SBG } };
static const CbDeg CB_V_ELENCO= { 4, { 0, .5f, .9f, 1 }, { CB_S90, CB_S90, CB_SBG, CB_SBG } };
static const CbDeg CB_V_PROG  = { 2, { 0, 1 }, { CB_S65, CB_S65 } };
// Horizontais (da esquerda) e de base (de baixo para cima, ja virados).
static const CbDeg CB_H_SOBRE = { 5, { 0, .3f, .46f, .66f, 1 }, { CB_S90, CB_S90, CB_S65, CB_S00, CB_S00 } };
static const CbDeg CB_H_CIT   = { 4, { 0, .26f, .44f, 1 }, { CB_S90, CB_S65, CB_S00, CB_S00 } };
static const CbDeg CB_H_DET   = { 4, { 0, .3f, .42f, .6f }, { CB_S90, CB_S90, CB_S65, CB_S00 } };
static const CbDeg CB_B_EPI   = { 2, { 0, 1 }, { CB_S00, CB_S65 } };
static const CbDeg CB_B_AVAL  = { 3, { 0, .5f, 1 }, { CB_S00, CB_S65, CB_S90 } };

static unsigned cbAlfa(unsigned c, float a) {
  unsigned al = (unsigned)((float)(c & 255u) * anim_clamp(a, 0, 1) + 0.5f);
  return (c & 0xFFFFFF00u) | al;
}
// gfx_degrade leva ate 4 paradas: as mais longas vao em faixas que dividem a
// parada da emenda, no mesmo pixel.
static void cbDegrade(const CbDeg *d, int horizontal, float a) {
  GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  int i0 = 0;
  if (!d || d->n < 2 || a <= 0.002f) return;
  while (i0 < d->n - 1) {
    int i1 = i0 + 3 < d->n - 1 ? i0 + 3 : d->n - 1, k, m = i1 - i0 + 1;
    float p0 = d->p[i0], p1 = d->p[i1], pos[4];
    unsigned cor[4];
    GfxRect r = tela;
    if (p1 - p0 > 0.0005f) {
      if (horizontal) { r.x = tela.w * p0; r.w = tela.w * (p1 - p0); }
      else { r.y = tela.h * p0; r.h = tela.h * (p1 - p0); }
      for (k = 0; k < m; k++) {
        pos[k] = (d->p[i0 + k] - p0) / (p1 - p0);
        cor[k] = cbAlfa(d->c[i0 + k], a);
      }
      gfx_degrade(r, 0.0f, horizontal, m, pos, cor);
    }
    i0 = i1;
  }
  // Depois da ultima parada vale a cor dela (Elenco: $bg-neutral ate o pe).
  { float pf = d->p[d->n - 1];
    unsigned cf = cbAlfa(d->c[d->n - 1], a);
    if (pf < 0.9995f && (cf & 255u)) {
      GfxRect r = tela;
      if (horizontal) { r.x = tela.w * pf; r.w = tela.w * (1 - pf); }
      else { r.y = tela.h * pf; r.h = tela.h * (1 - pf); }
      gfx_cor(r, 0, ((cf >> 24) & 255) / 255.0f, ((cf >> 16) & 255) / 255.0f,
              ((cf >> 8) & 255) / 255.0f, (cf & 255) / 255.0f);
    } }
}
// De baixo para cima: as paradas viradas para o degrade de cima para baixo.
static void cbDegradeBase(const CbDeg *d, float a) {
  CbDeg v;
  int i;
  if (!d) return;
  v.n = d->n;
  for (i = 0; i < d->n; i++) { v.p[i] = 1.0f - d->p[d->n - 1 - i]; v.c[i] = d->c[d->n - 1 - i]; }
  cbDegrade(&v, 0, a);
}
static void cbVeus(int s, float a) {
  switch (s) {
    case CB_EPI:    cbDegrade(&CB_V_EPI, 0, a); cbDegradeBase(&CB_B_EPI, a); break;
    case CB_PROG:   cbDegrade(&CB_V_PROG, 0, a); break;
    case CB_AVAL: case CB_TRAIL:
                    cbDegrade(&CB_V_AVAL, 0, a); cbDegradeBase(&CB_B_AVAL, a); break;
    case CB_RESEN:  cbDegrade(&CB_V_RESEN, 0, a); cbDegradeBase(&CB_B_AVAL, a); break;
    case CB_SOBRE:  cbDegrade(&CB_V_SOBRE, 0, a); cbDegrade(&CB_H_SOBRE, 1, a); break;
    case CB_ELENCO: cbDegrade(&CB_V_ELENCO, 0, a); break;
    case CB_CIT:    cbDegrade(&CB_V_AVAL, 0, a); cbDegrade(&CB_H_CIT, 1, a); break;
    case CB_DET:    cbDegrade(&CB_V_DET, 0, a); cbDegrade(&CB_H_DET, 1, a); break;
    default: break;
  }
}

// Fundo da secao: $bg-neutral, a arte que sai e a que entra por opacidade
// ($motion-veil-k). A troca so comeca com a textura nova pronta; ate la fica
// a anterior (cinema-b.md · Artes, carga e memoria).
static void cbFundo(int s, float a, float dt) {
  GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  const char *alvo = cbArteUrl(s);
  GLuint tn = 0, ta = 0;
  gfx_cor(tela, 0, GFX_TOK_RGB(NV_C_BG_NEUTRAL), a);
  if (!alvo) alvo = "";
  if (strcmp(alvo, cbArte)) {
    GLuint pronta = alvo[0] ? tex_obter_hero(alvo) : 1;
    if (pronta || (alvo[0] && tex_falhou(alvo))) {
      snprintf(cbArteAnt, sizeof cbArteAnt, "%s", cbArte);
      snprintf(cbArte, sizeof cbArte, "%s", alvo);
      cbArteT = anim_politica_reduzida ? 1.0f : 0.0f;
    }
  }
  cbArteT = anim_politica_reduzida ? anim_rampa(cbArteT, 1, dt, NV_MOTION_FADE_REDUCED_MS)
                                   : anim_mola(cbArteT, 1.0f, dt, NV_MOTION_VEIL_K);
  if (cbArteT > 0.995f) { cbArteT = 1.0f; cbArteAnt[0] = 0; }
  if (cbArteAnt[0] && cbArteT < 1.0f) ta = tex_obter_hero(cbArteAnt);
  if (cbArte[0]) tn = tex_obter_hero(cbArte);
  if (ta) dethero_fundo(ta, tex_aspecto(cbArteAnt), a);
  if (tn) dethero_fundo(tn, tex_aspecto(cbArte), a * (ta ? cbArteT : 1.0f));
}

// A arte da secao vizinha ja pedida: a troca de secao nao espera o download
// (a regra de manter a anterior ate a nova ficar pronta continua valendo).
static void cbPreCarregar(void) {
  int d;
  for (d = -1; d <= 1; d += 2) {
    int pos = cbAt + d;
    const char *u;
    if (pos < 1 || pos > cbN) continue;
    u = cbArteUrl(cbLista[pos]);
    if (u && u[0] && !tex_falhou(u)) tex_obter_hero(u);
  }
}

// ---- cabecalho: logo pequeno e menu de secoes ------------------------------
static void cbLogo(float a) {
  const char *arq = logoDe(idx);
  GLuint tex = 0;
  if (a <= 0.002f) return;
  if (arq && !tex_falhou(arq)) tex = tex_obter_logo_larg(arq, CB_LOGO_WMAX);
  if (tex) {
    float asp = tex_aspecto(arq), w = CB_LOGO_H * asp, h = CB_LOGO_H;
    if (w > CB_LOGO_WMAX) { w = CB_LOGO_WMAX; h = w / asp; }
    gfx_tex_aspect_atual = 0.0f;
    gfx_rect((GfxRect){ CB_LOGO_X, CB_LOGO_Y + (CB_LOGO_H - h) * 0.5f, w, h }, tex,
             tex_marca_escura(arq) ? GFX_MARCA : GFX_TEXTO, 0, 0, 0, 0.0f, GFX_TOK_RGB(NV_C_GLASS_FG), a);
    return;
  }
  { TxtLinha l = txt_linha_corta_bruta(TXT_CB_28B, tituloDe(idx), GFX_TOK_BYTES(NV_C_GLASS_FG), 255,
                                       CB_LOGO_WMAX);
    txt_desenhar_alpha(l, CB_LOGO_X, CB_LOGO_Y + (CB_LOGO_H - (float)l.h) * 0.5f, a); }
}
static void cbCapsula(GfxRect r, unsigned cor, float a) {
  if (a <= 0.002f || r.w <= 0) return;
  if (ajustes_vidro()) gfx_vidro_chip(r, 0.5f, 0.0f, a);
  gfx_cor(r, 0.5f, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
}
// Janela de 5 em volta da secao atual (CB-02, CB-05, CB-16): a seta de cada
// lado diz que ha mais secoes. Cor: atual $glass-fg sobre $glass-seg-on,
// vizinhas $glass-fg-88, as demais $glass-fg-62. Sem tecla por
// $motion-menu-rest-ms, o menu recolhe no nome da secao (CB-18).
static void cbMenu(float a, float dt) {
  int ini, fim, i, n = cbN + 1;
  float larg[CB_NSEC + 1], x, total = 0, selX = 0, selW = 0;
  int setaE, setaD;
  GfxRect barra;
  Uint32 agora = SDL_GetTicks();
  if (a <= 0.002f || cbAt <= 0) return;
  { int quieto = (Sint32)(agora - cbUltTecla) >= NV_MOTION_MENU_REST_MS;
    anim_expande(&cbMenuW, &cbMenuRot, quieto ? 0.0f : 1.0f, dt,
                 quieto ? 400.0f : 300.0f, anim_politica_reduzida ? NV_MOTION_FADE_REDUCED_MS : 150.0f); }
  ini = cbAt - 2;
  if (ini > n - CB_JANELA) ini = n - CB_JANELA;
  if (ini < 0) ini = 0;
  fim = ini + CB_JANELA;
  if (fim > n) fim = n;
  setaE = ini > 0; setaD = fim < n;
  for (i = ini; i < fim; i++) {
    const char *rot = i == 0 ? i18n("Visão geral") : i18n(CB_NOME[cbLista[i]]);
    larg[i] = (float)txt_largura(TXT_CB_26B, rot) + 2.0f * CB_ITEM_PAD;
    total += larg[i] + (i > ini ? CB_ITEM_VAO : 0.0f);
  }
  total += 2.0f * CB_MENU_PAD + (setaE ? CB_SETA_W : 0) + (setaD ? CB_SETA_W : 0);
  barra = (GfxRect){ (NV_TELA_W - total) * 0.5f, CB_MENU_Y, total, CB_MENU_H };
  x = barra.x + CB_MENU_PAD + (setaE ? CB_SETA_W : 0);
  for (i = ini; i < fim; i++) {
    if (i == cbAt) { selX = x; selW = larg[i]; }
    x += larg[i] + CB_ITEM_VAO;
  }
  if (!cbMarcaPronta) { cbMarcaX = selX; cbMarcaW = selW; cbMarcaV = cbMarcaWV = 0; cbMarcaPronta = 1; }
  cbMarcaX = anim_mola2(&cbMarcaV, cbMarcaX, selX, dt, NV_MOTION_GLIDE_W);
  cbMarcaW = anim_mola2(&cbMarcaWV, cbMarcaW, selW, dt, NV_MOTION_GLIDE_W);
  // Recolhido: a barra encolhe ate a pilula da secao atual.
  { GfxRect sel = { cbMarcaX, CB_MENU_Y + CB_MENU_PAD, cbMarcaW, CB_ITEM_H };
    GfxRect b = barra;
    float k = anim_clamp(cbMenuW, 0, 1);
    b.x = anim_mistura(sel.x, barra.x, k); b.w = anim_mistura(sel.w, barra.w, k);
    b.y = anim_mistura(sel.y, barra.y, k); b.h = anim_mistura(sel.h, barra.h, k);
    cbCapsula(b, NV_C_GLASS_SEG, a);
    gfx_cor(sel, 0.5f, GFX_TOK_RGB(NV_C_GLASS_SEG_ON), GFX_TOK_A(NV_C_GLASS_SEG_ON) * a); }
  x = barra.x + CB_MENU_PAD + (setaE ? CB_SETA_W : 0);
  for (i = ini; i < fim; i++) {
    const char *rot = i == 0 ? i18n("Visão geral") : i18n(CB_NOME[cbLista[i]]);
    int d = abs(i - cbAt);
    unsigned cor = d == 0 ? NV_C_GLASS_FG : d == 1 ? NV_C_GLASS_FG_88 : NV_C_GLASS_FG_62;
    float al = d == 0 ? 1.0f : cbMenuRot;
    TxtLinha l = txt_linha_bruta(TXT_CB_26B, rot, GFX_TOK_BYTES(cor), 255);
    // A atual acompanha a marca enquanto ela desliza.
    float tx = d == 0 ? cbMarcaX + (cbMarcaW - (float)l.w) * 0.5f : x + CB_ITEM_PAD;
    txt_desenhar_alpha(l, tx, CB_MENU_Y + CB_MENU_PAD + (CB_ITEM_H - (float)l.h) * 0.5f,
                       a * al * GFX_TOK_A(cor));
    x += larg[i] + CB_ITEM_VAO;
  }
  if (cbMenuRot > 0.01f) {
    float sy = CB_MENU_Y + (CB_MENU_H - CB_SETA) * 0.5f;
    if (setaE) gfx_icone((GfxRect){ barra.x + CB_MENU_PAD + 10, sy, CB_SETA, CB_SETA }, "aj_chevron-left",
                         GFX_TOK_RGB(NV_C_GLASS_FG_62), GFX_TOK_A(NV_C_GLASS_FG_62) * a * cbMenuRot);
    if (setaD) gfx_icone((GfxRect){ barra.x + barra.w - CB_MENU_PAD - CB_SETA_W + 2, sy, CB_SETA, CB_SETA },
                         "aj_chevron-right", GFX_TOK_RGB(NV_C_GLASS_FG_62),
                         GFX_TOK_A(NV_C_GLASS_FG_62) * a * cbMenuRot);
  }
}

// "⌄ Proxima secao" no pe (CB-01, CB-18). Detalhes e a ultima: sem dica.
static void cbDica(const char *rot, float a) {
  TxtLinha l;
  float w, x;
  if (!rot || !rot[0] || a <= 0.002f) return;
  l = txt_linha_bruta(TXT_CB_26B, rot, GFX_TOK_BYTES(NV_C_GLASS_FG_88), 255);
  w = CB_DICA_ICONE + CB_DICA_VAO + (float)l.w;
  x = (NV_TELA_W - w) * 0.5f;
  gfx_icone((GfxRect){ x, CB_DICA_Y + 3.0f, CB_DICA_ICONE, CB_DICA_ICONE }, "aj_chevron-down",
            GFX_TOK_RGB(NV_C_GLASS_FG_66), GFX_TOK_A(NV_C_GLASS_FG_66) * a);
  txt_desenhar_alpha(l, x + CB_DICA_ICONE + CB_DICA_VAO, CB_DICA_Y + (31.0f - (float)l.h) * 0.5f,
                     a * GFX_TOK_A(NV_C_GLASS_FG_88));
}
static const char *cbProximaNome(void) {
  if (cbAt + 1 > cbN) return NULL;
  return i18n(CB_NOME[cbLista[cbAt + 1]]);
}
// A dica do hero ("⌄ Episódios"), desenhada por detail.c sobre a coluna.
static void cbDicaHero(float a) {
  cbConferirTitulo();
  cbMontar();
  if (cbN >= 1) cbDica(i18n(CB_NOME[cbLista[1]]), a);
  cbPreCarregar();
}

// ---- conteudo das secoes (lotes CB-2 a CB-6) -------------------------------
static const char *cbArteEpisodio(void) { return NULL; }
static const char *cbArteTrailer(void) { return NULL; }
static void cbConteudo(int s, float a, float t) { (void)s; (void)a; (void)t; }
static int cbTeclaSecao(int s, SDL_Keycode k, int ok) { (void)s; (void)k; (void)ok; return 0; }

// ---- quadro -----------------------------------------------------------------
static void cbDesenhar(void) {
  Uint32 agora = SDL_GetTicks();
  float dt = cbQuadroEm ? (float)(agora - cbQuadroEm) / 1000.0f : 0.0f;
  int s;
  float a, dx = 0.0f;
  if (dt > 0.1f) dt = 0.1f;
  cbQuadroEm = agora;
  cbConferirTitulo();
  cbMontar();
  cbVis = anim_politica_reduzida ? anim_rampa(cbVis, nivel ? 1.0f : 0.0f, dt, NV_MOTION_FADE_REDUCED_MS)
                                 : anim_mola(cbVis, nivel ? 1.0f : 0.0f, dt, NV_MOTION_VEIL_K);
  if (fabsf(cbVis - (nivel ? 1.0f : 0.0f)) < 0.004f) cbVis = nivel ? 1.0f : 0.0f;
  if (cbVis <= 0.002f) return;
  s = cbSecao();
  if (s < 0 && cbDe >= 0 && cbDe <= cbN) s = cbLista[cbDe];   // voltando ao hero
  if (s < 0) return;
  a = cbVis;
  cbPreCarregar();
  cbFundo(s, a, dt);
  cbVeus(s, a);
  if (anim_borda_passo(&cbBorda, dt, anim_politica_reduzida)) dx = cbBorda.x;
  // O que sai some antes de o novo entrar ($motion-exit-ms).
  if (cbSaida > 0.0f && cbDe > 0 && cbDe <= cbN && cbLista[cbDe] != s) {
    cbSaida = anim_rampa(cbSaida, 0.0f, dt, NV_MOTION_EXIT_MS);
    cbConteudo(cbLista[cbDe], a * cbSaida, 10.0f);
  } else {
    cbSaida = 0.0f;
    cbRelogio += dt;
    if (dx != 0.0f) gfx_transformar(0, 0, 1, 0, dx);
    cbConteudo(s, a, cbRelogio);
    if (dx != 0.0f) gfx_sem_transformar();
  }
  cbLogo(a);
  cbMenu(a, dt);
  cbDica(cbProximaNome(), a);
}

// ---- teclas -----------------------------------------------------------------
static void cbIrPara(int pos) {
  if (pos == cbAt) return;
  cbDe = cbAt;
  cbAt = pos;
  cbSaida = cbDe > 0 ? 1.0f : 0.0f;
  cbRelogio = 0.0f;
  cbUltTecla = SDL_GetTicks();
}
static void cbEntrar(void) {
  cbConferirTitulo();
  cbMontar();
  if (cbN < 1) return;
  cbIrPara(1);
  cbSaida = 0.0f;
  nivel = 1;
}
static void cbVoltarHero(void) {
  cbDe = cbAt;
  cbAt = 0;
  nivel = 0;
  botao = 0;
  cbUltTecla = SDL_GetTicks();
}
static int cbVoltar(SDL_Keycode k, const SDL_Event *e) {
  return k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_DELETE ||
         e->key.keysym.scancode == NV_SCANCODE_BACK;
}
// Devolve 1 quando a tecla foi do Cinema B.
static int cbEvento(const SDL_Event *e) {
  SDL_Keycode k;
  int s;
  if (!cbAtivo() || (e->type != SDL_KEYDOWN && e->type != SDL_KEYUP)) return 0;
  k = e->key.keysym.sym;
  cbConferirTitulo();
  cbMontar();
  if (nivel == 0) {
    // Baixo em qualquer acao do hero abre a primeira secao (CB-01).
    if (e->type == SDL_KEYDOWN && k == SDLK_DOWN && cbN >= 1) { cbEntrar(); return 1; }
    return 0;
  }
  s = cbSecao();
  if (s < 0) { cbVoltarHero(); return 1; }
  if (e->type == SDL_KEYUP) {
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER) cbTeclaSecao(s, k, 2);
    return 1;
  }
  cbUltTecla = SDL_GetTicks();
  if (cbVoltar(k, e)) { cbVoltarHero(); return 1; }
  if (k == SDLK_UP) {
    if (cbAt <= 1) cbVoltarHero(); else cbIrPara(cbAt - 1);
    return 1;
  }
  if (k == SDLK_DOWN) {
    if (cbAt < cbN) cbIrPara(cbAt + 1);
    else anim_borda_bater(&cbBorda, 0.0f), cbBorda.alvo = 0.0f;   // Detalhes e o limite
    return 1;
  }
  if (k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_RETURN || k == SDLK_KP_ENTER) {
    if (!cbTeclaSecao(s, k, k == SDLK_RETURN || k == SDLK_KP_ENTER))
      if (k == SDLK_LEFT || k == SDLK_RIGHT)
        anim_borda_bater(&cbBorda, k == SDLK_LEFT ? -(float)NV_MOTION_SHAKE_PX : (float)NV_MOTION_SHAKE_PX);
    return 1;
  }
  return 1;
}
