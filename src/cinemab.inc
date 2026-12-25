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
#include "focovivo.h"
#include "acetinado.h"
#include "detail_troca.inc"

enum { CB_EPI, CB_PROG, CB_AVAL, CB_SOBRE, CB_ELENCO, CB_COL, CB_TRAIL, CB_MUSICA, CB_RESEN, CB_CIT,
       CB_DET, CB_NSEC };
static const char *const CB_NOME[CB_NSEC] = {
  "Episódios", "Progresso", "Avaliações", "Sobre", "Elenco", "Coleção", "Trailers", "Música",
  "Resenhas", "Citações", "Detalhes" };
static int parteAtualColecao(void);
static const char *cbUrlTam(const char *u, const char *tam);
static float cbAcao(float x, float y, const char *ico, const char *rot, float foco, float esc, float a);
static float cbAcaoP(float x, float y, const char *ico, const char *rot, float foco, float a);
static void cartazColecao(GfxRect r, const char *po, float a);

// ---- medidas das pranchas (CB-02 a7mk1, CB-18 I8mxJ) ----------------------
#define CB_MARGEM      120.0f
#define CB_TRILHO_DIR  1872.0f   // borda direita do trilho de secoes (a da Ilha)
#define CB_TRILHO_TXT  1824.0f   // borda direita dos nomes
#define CB_TRILHO_Y    136.0f    // primeira marca em repouso; de 20 em 20
#define CB_TRILHO_PASSO 20.0f
#define CB_TRILHO_AY   140.0f    // aberto, com os nomes: de 36 em 36, acima de "Lista"
#define CB_TRILHO_APASSO 36.0f
#define CB_TRILHO_FICA_S 1.6f    // aberto por este tempo depois de trocar de secao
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
static float cbSaida;                     // opacidade do conteudo que sai
static float cbChegaA = 1.0f, cbChegaDy;  // a do que entra, e o que falta andar ao inverter
static float cbRelogio;                   // segundos desde que o conteudo novo entrou
static float cbRelogioSaida;              // preservar o ponto da animacao ao sair
static Uint32 cbUltTecla, cbQuadroEm;
static float cbMenuW;                      // trilho: 0 so as marcas .. 1 com os nomes (rampa)
static float cbTrilhoT = 9.0f;             // segundos desde a ultima troca de secao
static float cbFoE;                        // folha de lista aberta (0..1)
// Troca de secao (M-20): sentido da tecla e segundos desde que o novo entrou.
static int   cbDir = 1;
static float cbChegaT = 9.0f;
#define CB_CHEGA_DUR  0.5f    // cada desenho assenta em 500 ms
#define CB_CHEGA_CASC 0.16f   // atraso do topo ao pe da tela
#define CB_CHEGA_S (CB_CHEGA_DUR + CB_CHEGA_CASC)
#define CB_CHEGA_ESPERA 0.08f // o novo comeca quando o antigo ja nao se le
#define CB_SAI_MS     100.0f
// Descida do hero para a primeira secao: segundos desde o Baixo no hero. A
// tira de episodios, o trilho e a sinopse entram em cascata por este relogio.
static float cbEntraT = 9.0f;
static float cbEntra(float atrasoMs, float durMs) {
  if (anim_politica_reduzida || cbEntraT >= 3.0f) return 1.0f;
  return anim_saida((cbEntraT * 1000.0f - atrasoMs) / durMs);
}
// Segundos desde o ultimo passo de foco na secao: a arte (cena pesada) espera
// o foco parar; com a tecla presa nenhuma imagem do caminho e pedida.
static float cbCenaT = 9.0f;
#define CB_CENA_ESPERA_S 0.16f
// Episodios: foco na linha das temporadas (Cima na tira) e a troca de temporada.
static int   cbEpNaTemp, cbEpTrocaDir;
static float cbEpTroca = 1.0f, cbEpTrocaT = 9.0f;
// A tira da temporada de antes, enquanto sai: qual e, e a posicao dela
// (relativa a tira nova quando o foco atravessou a ponta).
static int   cbEpSaiTemp = -1, cbEpSaiJunto;
static float cbEpSaiPos;
static int   cbVeuSec = -2;               // secao dona dos veus na tela
static float cbVeuT = 1.0f;
static int   cbFoco[CB_NSEC];
static AnimBorda cbBorda;
static char  cbIdTitulo[64];
// A arte em cena e a que esta saindo (a troca so comeca com a nova pronta).
static char  cbArte[512], cbArteAnt[512];
static float cbArteT = 1.0f, cbArteZ = 1.0f, cbArteAntZ = 1.0f;
#define CB_CORTINA_MS 660.0f
#define CB_CORTINA_ESPERA_S 0.09f          // secoes: quem passa correndo nao troca a cena
static float cbRev = 1.0f;                  // volta ao hero: a cena se recolhe (0..1; 1 = acabou)
#define CB_REV_MS 540.0f
static int   cbArteVolta;                   // a tecla voltou no meio: o relogio anda para tras
static float cbArteDx, cbArteDy = 1.0f;     // sentido da cortina em curso
static float cbCenaDx, cbCenaDy = 1.0f;     // e o da ultima tecla
static int   cbArteEntra = 1;               // a pagina vem do hero: a arte guardada e de outra visita

static void cbZerarSecoes(void);   // o foco de cada secao, ao trocar de titulo
// Pe do bloco de texto (Sobre, Ficha): o quadro anterior mede, o seguinte
// desce o bloco ate CB_PE_Y. Dono, 17/12/2026: o texto estava alto demais
// nessas paginas, com o vao vazio ate a dica de baixo.
#define CB_PE_Y 904.0f
static float cbPeY[CB_NSEC];

static int cbAtivo(void) {
  // O APK do Android sai com NV_TOUCH_UI (o mesmo pacote serve TV e celular):
  // so o modo celular fica de fora. Antes era "#ifdef NV_TOUCH_UI return 0" e
  // a TCL nunca abria o Cinema B (dono, 17/12/2026).
#ifdef NV_TOUCH_UI
  if (layout_modo_mobile()) return 0;
#endif
  if (!heroSpecAtivo() || !estiloVitrine()) return 0;
#ifdef NV_DESKTOP_UI
  if (layout_desktop_ativo()) return 0;
#endif
  return 1;
}
static int cbSecao(void) { return cbAt > 0 && cbAt <= cbN ? cbLista[cbAt] : -1; }

// Quais secoes tem dado. Pular as vazias e regra do contrato de navegacao.
static int cbTem(int s) {
  const CatItem *ci = cat_item(idx);
  if (!ci) return 0;
  switch (s) {
    case CB_EPI:    return ehSerie() && secaoN(SEC_EPISODIOS) > 0;
    case CB_PROG: {
      // Serie: algum episodio visto ou um comecado (o ponto salvo ja conta).
      if (ehSerie()) {
        int v = 0, t = 0;
        extras_progresso_serie(&v, &t);
        return (t > 0 && v > 0) || (ci->progresso > 0 && ci->temporada > 0);
      }
      return ci->progresso > 0;
    }
    case CB_AVAL:   return 1;
    case CB_SOBRE:  { const char *s0 = sinopseDe(idx); return s0 && s0[0]; }
    case CB_ELENCO: return ci->nElenco > 0;
    // Filme numa colecao com mais de uma parte (CF-12; SEC_COLECAO).
    case CB_COL:    return !ehSerie() && extras_n_colecao() > 1 && !extras_colecao_do_autor();
    case CB_TRAIL:  return extras_n_trailers() > 0;
    case CB_MUSICA: return secaoN(SEC_MUSICAS) > 0;
    case CB_RESEN:  return extras_n_comentarios() > 0;
    case CB_CIT:    return secaoN(SEC_FRASES) > 0;
    case CB_DET:    return 1;
  }
  return 0;
}
static int cbVoltaSecPendente = -2;
static int cbPosSecao(int sec) {
  int pos;
  for (pos = 1; pos <= cbN; pos++) if (cbLista[pos] == sec) return pos;
  return 0;
}
// A lista muda quando um dado chega: o foco fica na MESMA secao. A volta de
// um titulo aninhado espera a secao de origem existir de novo; Coleção e
// trilhos dependentes de dados podem chegar um quadro depois.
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
  if (cbVoltaSecPendente >= 0) {
    int pos = cbPosSecao(cbVoltaSecPendente);
    if (pos) {
      cbAt = pos; cbDe = -1; cbSaida = 0.0f; cbRelogio = 0.0f;
      cbVoltaSecPendente = -2;
    }
  }
  if (cbAt > cbN) cbAt = cbN;
}
static void cbPrepararVolta(int sec) { cbVoltaSecPendente = sec; }
static void cbReiniciar(void) {
  const CatItem *ci = cat_item(idx);
  int voltaSec = cbVoltaSecPendente;
  cbVoltaSecPendente = -2;
  memset(cbFoco, 0, sizeof cbFoco);
  cbZerarSecoes();
  cbAt = 0; cbDe = -1; cbVis = 0.0f; cbRev = 1.0f; cbSaida = 0.0f; cbRelogio = 0.0f;
  cbMenuW = 0.0f; cbTrilhoT = 9.0f; cbChegaT = 9.0f; cbChegaA = 1.0f; cbChegaDy = 0.0f; cbCenaT = 9.0f; cbVeuSec = -2; cbVeuT = 1.0f;
  cbEntraT = 9.0f; cbEpNaTemp = 0; cbEpTroca = 1.0f; cbEpSaiTemp = -1;
  cbArte[0] = cbArteAnt[0] = 0; cbArteT = cbArteZ = cbArteAntZ = 1.0f;
  memset(&cbBorda, 0, sizeof cbBorda);
  if (ci) cbartes_pedir(ci, arteDe(idx));
  if (voltaSec >= 0) {
    cbVoltaSecPendente = voltaSec;
    cbMontar();
    if (cbVoltaSecPendente >= 0 && cbN >= 1) cbAt = 1;
  }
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
static int cbVoltar(SDL_Keycode k, const SDL_Event *e);
static const char *cbArteTrailer(void);
static const char *cbArteUrl(int s) {
  const char *hero = arteDe(idx);
  int ordem = -1, k, i, n;
  switch (s) {
    case CB_PROG:   return hero;
    case CB_EPI:    { const char *u = cbArteEpisodio(); return u ? u : hero; }
    case CB_TRAIL:  { const char *u = cbArteTrailer(); return u ? u : hero; }
    case CB_MUSICA: return NULL;
    case CB_COL: {  // o fundo da propria colecao; sem ele, o proximo da fila
      const char *u = extras_colecao_fundo();
      if (u && u[0]) return cbUrlTam(u, "w1280");
      ordem = 6; break; }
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
#define CB_S65  NV_C_FLOW00_HERO_SCRIM_65
#define CB_S90  NV_C_FLOW00_HERO_SCRIM_90
#define CB_S00  NV_C_FLOW00_HERO_SCRIM_OPEN
#define CB_SBG  NV_C_BG_NEUTRAL
typedef GfxVeuCb CbDeg;
// A base das telas de 26/12: o texto mora embaixo (pe em 1000) e a cena fica
// aberta em cima. Episodios e Resenhas dividem a mesma: a luz nao pisca na troca.
#define CB_VB(al) ((NV_C_BG_NEUTRAL & 0xFFFFFF00u) | (al))
static const CbDeg CB_V_EPI   = { 7, { 0, .17f, .33f, .58f, .75f, .998f, 1 },
                                  { CB_VB(0x80u), CB_S00, CB_S00, CB_VB(0xB8u), CB_VB(0xF2u), CB_SBG, CB_SBG } };
static const CbDeg CB_V_AVAL  = { 7, { 0, .2f, .46f, .66f, .8f, .94f, 1 },
                                  { CB_S65, CB_S00, CB_S00, CB_S65, CB_S90, CB_SBG, CB_SBG } };
static const CbDeg CB_V_SOBRE = { 5, { 0, .2f, .7f, .9f, 1 }, { CB_S65, CB_S00, CB_S00, CB_S90, CB_SBG } };
static const CbDeg CB_V_DET   = { 5, { 0, .2f, .72f, .92f, 1 }, { CB_S65, CB_S00, CB_S00, CB_S90, CB_SBG } };
static const CbDeg CB_V_MUS   = { 5, { 0, .3f, .7f, .92f, 1 }, { CB_S65, CB_S00, CB_S65, CB_SBG, CB_SBG } };
static const CbDeg CB_H_MUS   = { 3, { 0, .45f, 1 }, { CB_S00, CB_S65, CB_S90 } };
static const CbDeg CB_V_ELENCO= { 4, { 0, .5f, .9f, 1 }, { CB_S90, CB_S90, CB_SBG, CB_SBG } };
// Horizontais (da esquerda) e de base (de baixo para cima, ja virados).
static const CbDeg CB_H_SOBRE = { 5, { 0, .3f, .46f, .66f, 1 }, { CB_S90, CB_S90, CB_S65, CB_S00, CB_S00 } };
static const CbDeg CB_H_CIT   = { 4, { 0, .26f, .44f, 1 }, { CB_S90, CB_S65, CB_S00, CB_S00 } };
static const CbDeg CB_H_DET   = { 4, { 0, .3f, .42f, .6f }, { CB_S90, CB_S90, CB_S65, CB_S00 } };
// Radiais do canto esquerdo (Pencil "R c=0,cy s=2rx x 2ry"). Antes viravam um
// degrade de baixo para cima e apagavam a arte inteira na base (a direita
// tambem); na prancha so escurecem atras do texto.
static const CbDeg CB_R_AVAL  = { 3, { 0, .5f, 1 }, { CB_S90, CB_S65, CB_S00 }, .65f, .8f, 1.0f };
static const CbDeg CB_R_PROG  = { 3, { 0, .5f, 1 }, { CB_S90, CB_S65, CB_S00 }, .575f, .6f, 1.0f };
// CF-12 (Colecao) e CF-17 (Resenhas do filme): as rampas proprias das pranchas.
static const CbDeg CB_V_COL   = { 6, { 0, .2f, .52f, .72f, .9f, 1 }, { CB_S65, CB_S00, CB_S00, CB_S90, CB_SBG, CB_SBG } };

// CS-07 e CF-14: com o trilho Mais como este em foco a secao recolhe e a arte
// volta no alto; a base fecha antes, atras dos cartazes.
static const CbDeg CB_V_REL   = { 6, { 0, .14f, .3f, .42f, .62f, 1 }, { CB_S65, CB_S00, CB_S65, CB_S90, CB_SBG, CB_SBG } };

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
// Radial do canto (CbDeg com rx/ry/cy), fora da passada unica.
static void cbDegradeRadial(const CbDeg *d, float a) {
  unsigned cor[4];
  int i, n = d->n < 4 ? d->n : 4;
  if (a <= 0.002f) return;
  for (i = 0; i < n; i++) cor[i] = cbAlfa(d->c[i], a);
  gfx_degrade_radial((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, d->cy, d->rx, d->ry, n, d->p, cor);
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
static float cbRelVeu(int s);   // quanto a secao recolheu para o trilho Mais como este
// Os mesmos veus escritos com paradas correspondentes (pontos extras em cima da
// reta), para um poder virar o outro parada a parada: a troca de secao desenha
// UM par de veus, e nao dois sobrepostos.
#define CB_VC(al) ((NV_C_BG_NEUTRAL & 0xFFFFFF00u) | (al))
static const CbDeg CB_M_SOBRE = { 7, { 0, .2f, .7f, .844f, .9f, .998f, 1 }, { CB_S65, CB_S00, CB_S00, CB_S65, CB_S90, CB_SBG, CB_SBG } };
static const CbDeg CB_M_DET   = { 7, { 0, .2f, .72f, .864f, .92f, .998f, 1 }, { CB_S65, CB_S00, CB_S00, CB_S65, CB_S90, CB_SBG, CB_SBG } };
static const CbDeg CB_M_MUS   = { 7, { 0, .299f, .3f, .7f, .858f, .92f, 1 }, { CB_S65, CB_S00, CB_S00, CB_S65, CB_S90, CB_SBG, CB_SBG } };
static const CbDeg CB_M_ELENCO= { 7, { 0, .2f, .5f, .64f, .77f, .9f, 1 },
                                  { CB_S90, CB_S90, CB_S90, CB_VC(0xEFu), CB_VC(0xF7u), CB_SBG, CB_SBG } };
static const CbDeg CB_M_COL   = { 7, { 0, .2f, .52f, .664f, .72f, .9f, 1 }, { CB_S65, CB_S00, CB_S00, CB_S65, CB_S90, CB_SBG, CB_SBG } };
static const CbDeg CB_M_REL   = { 7, { 0, .139f, .14f, .3f, .42f, .62f, 1 }, { CB_S65, CB_S00, CB_S00, CB_S65, CB_S90, CB_SBG, CB_SBG } };
static const CbDeg CB_M_NADA  = { 7, { 0, .2f, .46f, .66f, .8f, .94f, 1 }, { CB_S00, CB_S00, CB_S00, CB_S00, CB_S00, CB_S00, CB_S00 } };
static const CbDeg CB_N_SOBRE = { 5, { 0, .3f, .46f, .66f, 1 }, { CB_S90, CB_S90, CB_S65, CB_S00, CB_S00 } };
static const CbDeg CB_N_CIT   = { 5, { 0, .001f, .26f, .44f, 1 }, { CB_S90, CB_S90, CB_S65, CB_S00, CB_S00 } };
static const CbDeg CB_N_DET   = { 5, { 0, .3f, .42f, .6f, 1 }, { CB_S90, CB_S90, CB_S65, CB_S00, CB_S00 } };
static const CbDeg CB_N_MUS   = { 5, { 0, .001f, .45f, .999f, 1 }, { CB_S00, CB_S00, CB_S65, CB_S90, CB_S90 } };
static const CbDeg CB_N_NADA  = { 5, { 0, .3f, .42f, .6f, 1 }, { CB_S00, CB_S00, CB_S00, CB_S00, CB_S00 } };
static unsigned cbCorMix(unsigned a, unsigned b, float k) {
  return CB_VC((unsigned)(anim_mistura((float)(a & 255u), (float)(b & 255u), k) + 0.5f));
}
// Uma parada a mais entre a primeira e a segunda, na mesma reta (so o veu de 8
// paradas das Resenhas do filme precisa).
static void cbDegPonto(CbDeg *d) {
  int i;
  for (i = d->n; i > 1; i--) { d->p[i] = d->p[i - 1]; d->c[i] = d->c[i - 1]; }
  d->p[1] = d->p[2] * 0.375f; d->c[1] = cbCorMix(d->c[0], d->c[2], 0.375f); d->n++;
}
static CbDeg cbDegMix(CbDeg a, CbDeg b, float k) {
  int i;
  while (a.n < b.n) cbDegPonto(&a);
  while (b.n < a.n) cbDegPonto(&b);
  for (i = 0; i < a.n; i++) { a.p[i] = anim_mistura(a.p[i], b.p[i], k); a.c[i] = cbCorMix(a.c[i], b.c[i], k); }
  a.rx = anim_mistura(a.rx, b.rx, k); a.ry = anim_mistura(a.ry, b.ry, k); a.cy = anim_mistura(a.cy, b.cy, k);
  return a;
}
static CbDeg cbDegForca(CbDeg d, float f) {
  int i;
  for (i = 0; i < d.n; i++) d.c[i] = cbAlfa(d.c[i], f);
  return d;
}
typedef struct { CbDeg v, o; int tipo; } CbVeu;   // tipo: 1 da esquerda, GFX_VEU_RADIAL do canto
static CbVeu cbVeuAgora, cbVeuDe;
static CbVeu cbVeuDaSecao(int s) {
  CbVeu r = { CB_M_NADA, CB_N_NADA, 1 };
  float rec = cbRelVeu(s);
  switch (s) {
    case CB_EPI: case CB_RESEN: r.v = CB_V_EPI; break;
    case CB_AVAL: case CB_TRAIL: r.v = CB_V_AVAL; r.o = CB_R_AVAL; r.tipo = GFX_VEU_RADIAL; break;
    case CB_SOBRE:  r.v = CB_M_SOBRE; r.o = CB_N_SOBRE; break;
    case CB_COL:    r.v = cbDegMix(CB_M_COL, CB_M_REL, rec); r.o = CB_N_DET; break;
    case CB_MUSICA: r.v = CB_M_MUS; r.o = CB_N_MUS; break;
    case CB_CIT:    r.v = CB_V_AVAL; r.o = CB_N_CIT; break;
    case CB_DET:    r.v = CB_M_DET; r.o = CB_N_DET; break;
    case CB_ELENCO: r.v = cbDegMix(CB_M_ELENCO, CB_M_REL, rec); r.o = cbDegForca(CB_N_DET, rec); break;
    default: break;   // Progresso tem os veus da arte dividida
  }
  return r;
}
// Um passo da troca de veus. Devolve 1 enquanto eles ainda andam.
static int cbVeuPasso(int s, float dt) {
  CbVeu alvo;
  if (s != cbVeuSec) {
    cbVeuT = cbVeuSec == -2 ? 1.0f : 0.0f;
    cbVeuDe = cbVeuAgora;   // do que esta na tela, tambem no meio de outra troca
    cbVeuSec = s;
  }
  alvo = cbVeuDaSecao(s);
  if (cbVeuT < 1.0f) {
    float k = cbVeuT = cbFunde(cbVeuT, 1.0f, dt, NV_MOTION_VEIL_K);
    if (cbVeuT > 0.995f) cbVeuT = 1.0f;
    cbVeuAgora.v = cbDegMix(cbVeuDe.v, alvo.v, k);
    if (cbVeuDe.tipo == alvo.tipo) { cbVeuAgora.o = cbDegMix(cbVeuDe.o, alvo.o, k); cbVeuAgora.tipo = alvo.tipo; }
    else if (k < 0.5f) { cbVeuAgora.o = cbDegForca(cbVeuDe.o, 1.0f - 2.0f * k); cbVeuAgora.tipo = cbVeuDe.tipo; }
    else { cbVeuAgora.o = cbDegForca(alvo.o, 2.0f * k - 1.0f); cbVeuAgora.tipo = alvo.tipo; }
  } else cbVeuAgora = alvo;
  return cbVeuT < 1.0f;
}
static void cbVeuPintar(const CbVeu *p, float a) {
  if (gfx_veus_cb(&p->v, &p->o, p->tipo, a)) return;
  cbDegrade(&p->v, 0, a);
  if (p->tipo == GFX_VEU_RADIAL) cbDegradeRadial(&p->o, a);
  else cbDegrade(&p->o, 1, a);
}
static void cbVeus(int s, float a, int emTransicao) {
  const CbDeg *v, *outro;
  int horizontal = 0;
  switch (s) {
    case CB_EPI: case CB_RESEN: v = &CB_V_EPI; outro = &CB_N_NADA; horizontal = 1; break;
    case CB_AVAL:   v = &CB_V_AVAL; outro = &CB_R_AVAL; horizontal = GFX_VEU_RADIAL; break;
    case CB_SOBRE:  v = &CB_V_SOBRE; outro = &CB_H_SOBRE; horizontal = 1; break;
    case CB_COL:    v = &CB_V_COL; outro = &CB_H_DET; horizontal = 1; break;
    case CB_MUSICA: v = &CB_V_MUS; outro = &CB_H_MUS; horizontal = 1; break;
    case CB_CIT:    v = &CB_V_AVAL; outro = &CB_H_CIT; horizontal = 1; break;
    case CB_DET:    v = &CB_V_DET; outro = &CB_H_DET; horizontal = 1; break;
    case CB_ELENCO:
      if (cbRelVeu(s) >= 1.0f) { cbDegrade(&CB_V_REL, 0, a); cbDegrade(&CB_H_DET, 1, a); }
      else cbDegrade(&CB_V_ELENCO, 0, a);
      return;
    // O alfa sobre o plano de video fica nas passadas originais.
    case CB_TRAIL:  cbDegrade(&CB_V_AVAL, 0, a); cbDegradeRadial(&CB_R_AVAL, a); return;
    default: return;  // Progresso tem os veus da arte dividida.
  }
  if (emTransicao && gfx_veus_cb(v, outro, horizontal, a)) return;
  { float rec = s == CB_COL ? cbRelVeu(s) : 0.0f;
    cbDegrade(v, 0, a * (1.0f - rec));
    cbDegrade(&CB_V_REL, 0, a * rec); }
  if (horizontal == GFX_VEU_RADIAL) cbDegradeRadial(outro, a);
  else if (horizontal) cbDegrade(outro, 1, a);
  else cbDegradeBase(outro, a);
}

// Fundo da secao: $bg-neutral, a arte que sai e a que entra por opacidade
// ($motion-veil-k). A troca so comeca com a textura nova pronta; ate la fica
// a anterior (cinema-b.md · Artes, carga e memoria).
static float cbTrFade;   // previa do trailer na tela (secao Trailers)
// A curva da cortina: parte macia e assenta sem repique.
static float cbCortina(float p) { return anim_suave(p * 0.55f + anim_saida(p) * 0.45f); }
static void cbMuFundo(float a);
// CB-16, CB-17 e CS-08: nos Detalhes da serie a arte vai a 1,25, encostada na
// esquerda e 10% da tela acima do topo. O filme (CF-19) fica em 1.
static float cbArteZoom(int s) { return s == CB_DET && ehSerie() ? 1.25f : 1.0f; }
static void cbArteFundo(GLuint tex, float aspecto, float z, float a) {
  dethero_fundo_em((GfxRect){ 0, z > 1.0f ? -0.1f * NV_TELA_H : 0.0f, NV_TELA_W * z, NV_TELA_H * z }, tex, aspecto, a);
}
static void cbFundoFixo(GLuint tex, float aspecto, int s) {
  if (s >= 100) s -= 100;   // a mesma secao, recolhida (outra variante guardada)
  cbArteFundo(tex, aspecto, cbArteZoom(s), 1.0f);
  if (s < 0) dethero_veus(1.0f);
  else cbVeus(s, 1.0f, 0);
}
static void cbFundo(int s, float a, float dt) {
  GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  const char *alvo = cbArteUrl(s);
  GLuint tn = 0, ta = 0;
  float z = cbArteZoom(s);
  int veuAnda = cbVeuPasso(s, dt);
  if (!alvo) alvo = "";
  // Vindo do hero parte da arte dele: a cena da secao sobe sobre ela.
  if (cbArteEntra) {
    const char *hero = arteDe(idx);
    cbArteEntra = 0; cbArteVolta = 0;
    snprintf(cbArte, sizeof cbArte, "%s", hero && hero[0] ? hero : alvo);
    cbArteAnt[0] = 0; cbArteT = 1.0f; cbArteZ = 1.0f;
  }
  // Com o foco andando a arte de tras espera ele parar.
  if (cbCenaT < CB_CENA_ESPERA_S && cbArte[0]) { alvo = cbArte; z = cbArteZ; }
  // A CORTINA corre num relogio (cbArteT) e no sentido da tecla. Voltar a cena
  // que sai so anda o relogio para tras, do quadro em que esta. Uma terceira
  // espera a atual fechar, que entao corre: o quadro nunca salta.
  { int troca = cbArteAnt[0] && cbArteT < 1.0f, outra = 0;
    if (troca && !strcmp(alvo, cbArteAnt) && z == cbArteAntZ && strcmp(alvo, cbArte)) cbArteVolta = 1;
    else if (troca && !strcmp(alvo, cbArte) && z == cbArteZ) cbArteVolta = 0;
    else if (troca) outra = 1;
    else if (strcmp(alvo, cbArte) || (alvo[0] && z != cbArteZ)) {
      GLuint pronta = alvo[0] ? tex_obter_hero(alvo) : 1;
      if (pronta || (alvo[0] && tex_falhou(alvo))) {
        snprintf(cbArteAnt, sizeof cbArteAnt, "%s", cbArte);
        snprintf(cbArte, sizeof cbArte, "%s", alvo);
        cbArteAntZ = cbArteZ; cbArteZ = z;
        cbArteT = 0.0f; cbArteVolta = 0;
        cbArteDx = cbCenaDx; cbArteDy = cbCenaDy;
      }
    }
    cbArteT = cbRampa(cbArteT, cbArteVolta ? 0.0f : 1.0f, dt * (outra ? 1.8f : 1.0f), CB_CORTINA_MS); }
  if (cbArteVolta && cbArteT <= 0.0f) {
    snprintf(cbArte, sizeof cbArte, "%s", cbArteAnt);
    cbArteZ = cbArteAntZ; cbArteT = 1.0f; cbArteVolta = 0;
  }
  if (cbArteT >= 1.0f) { cbArteT = 1.0f; cbArteAnt[0] = 0; }
  if (cbArteAnt[0] && cbArteT < 1.0f) ta = tex_obter_hero(cbArteAnt);
  if (cbArte[0]) tn = tex_obter_hero(cbArte);
  if (a == 1.0f && tn && !ta && !veuAnda && cbFoE <= 0.0f && cbArteT == 1.0f && z == cbArteZ &&
      s != CB_MUSICA && s != CB_TRAIL && s != CB_PROG &&
      (cbRelVeu(s) <= 0.0f || cbRelVeu(s) >= 1.0f) &&
      gfx_fundo_fixo(tn, tex_aspecto(cbArte), s + (cbRelVeu(s) >= 1.0f ? 100 : 0), cbFundoFixo)) return;
  float entrada = a * (ta ? cbArteT : 1.0f);
  int video = s == CB_TRAIL && cbTrFade > 0.005f;
  if (cbRev < 1.0f) {
    if (tn && !video && gfx_cortina_cb(0, 0, tn, tex_aspecto(cbArte), cbCortina(cbRev), 0.0f, -1.0f, 1.0f)) { cbVeuPintar(&cbVeuAgora, a); return; }
    cbRev = 1.0f;
  }
  if (ta && tn && !video && !anim_politica_reduzida && cbArteZ == 1.0f && cbArteAntZ == 1.0f &&
      gfx_cortina_cb(tn, tex_aspecto(cbArte), ta, tex_aspecto(cbArteAnt), cbCortina(cbArteT), cbArteDx, cbArteDy, a)) ;
  else if (ta && !anim_politica_reduzida) {
    // Sem o shader (HDR) ou com outro enquadramento: uma apaga, a outra acende.
    float q = anim_suave(cbArteT / 0.42f), k = anim_suave((cbArteT - 0.28f) / 0.5f);
    gfx_cor(tela, 0, GFX_TOK_RGB(NV_C_BG_NEUTRAL), a);
    if (q < 1.0f) cbArteFundo(ta, tex_aspecto(cbArteAnt), cbArteAntZ, a * (1.0f - q));
    if (tn && k > 0.0f) cbArteFundo(tn, tex_aspecto(cbArte), cbArteZ, a * k);
  } else if (s == CB_TRAIL || !tn || cbArteZ != 1.0f || (ta && cbArteAntZ != 1.0f) || !gfx_arte_cb(tn, tex_aspecto(cbArte), entrada, ta,
                                            ta ? tex_aspecto(cbArteAnt) : 0.0f, a)) {
    gfx_cor(tela, 0, GFX_TOK_RGB(NV_C_BG_NEUTRAL), a);
    if (ta) cbArteFundo(ta, tex_aspecto(cbArteAnt), cbArteAntZ, a);
    if (tn) cbArteFundo(tn, tex_aspecto(cbArte), cbArteZ, entrada);
  }
  if (s == CB_MUSICA) cbMuFundo(a);   // a capa desfocada (CB-11)
  // Previa do trailer tocando atras da pagina: o furo, e a arte se apaga por
  // cima dele; os veus continuam por cima, com alfa (como no hero).
  if (s == CB_TRAIL && cbTrFade > 0.005f) {
    gfx_furo(tela);
    if (cbTrFade < 0.995f && tn) cbArteFundo(tn, tex_aspecto(cbArte), cbArteZ, a * (1.0f - cbTrFade));
  }
  if (cbFoE > 0.0f) cbVeuPintar(&cbVeuAgora, a * (1.0f - cbFoE));   // a cena abre atras da lista
  else if (veuAnda || (cbRelVeu(s) > 0.0f && cbRelVeu(s) < 1.0f)) cbVeuPintar(&cbVeuAgora, a);
  else cbVeus(s, a, a < 1.0f || ta != 0);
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
    // A vizinha usa a mesma variante, mas nunca disputa a prioridade da
    // imagem visivel. tex_obter_hero promove a mesma entrada ao ganhar foco.
    if (u && u[0] && !tex_falhou(u)) tex_obter_hero_quente(u);
  }
}

// ---- cabecalho: logo pequeno e menu de secoes ------------------------------
static void cbLogo(float a) {
  const char *arq = logoDe(idx);
  GLuint tex = 0;
  if (a <= 0.002f) return;
  if (arq && !tex_falhou(arq)) tex = tex_obter_logo_larg(arq, CB_LOGO_WMAX);
  if (tex) {
    // Logo empilhado (duas linhas) em 36 de altura fica minusculo: a altura
    // cresce ate 60 para a marca ocupar perto de 200 de largura. Logo recortado
    // (borda transparente) ESCURO sai em $glass-fg pela forma do alfa, como na
    // prancha: o vermelho-escuro do Blade Runner 2049 sumia sobre o fundo. O
    // claro de varios tons (Breaking Bad) e o de fundo proprio ficam como
    // vieram: pela forma do alfa virariam um bloco chapado.
    float asp = tex_aspecto(arq), h, w, fr, fg, fb;
    if (asp <= 0.0f) asp = 1.0f;
    h = anim_clamp((ehSerie() ? 188.0f : 200.0f) / asp, 24.0f, 60.0f);   // CB: 188 x 36; CF: 200 x 41
    w = h * asp;
    if (w > CB_LOGO_WMAX) { w = CB_LOGO_WMAX; h = w / asp; }
    gfx_tex_aspect_atual = 0.0f;
    gfx_rect((GfxRect){ CB_LOGO_X, CB_LOGO_Y + (CB_LOGO_H - h) * 0.5f, w, h }, tex,
             tex_logo_tom_unico(arq) == 1 || (tex_cor_fundo(arq, &fr, &fg, &fb) == 2 && tex_luminancia(arq) < 80) ? GFX_MARCA : GFX_TEXTO, 0, 0, 0, 0.0f,
             GFX_TOK_RGB(NV_C_GLASS_FG), a);
    return;
  }
  { TxtLinha l = txt_linha_corta_bruta(TXT_CB_24B, tituloDe(idx), GFX_TOK_BYTES(NV_C_GLASS_FG), 255,
                                       CB_LOGO_WMAX);
    txt_desenhar_alpha(l, CB_LOGO_X, CB_LOGO_Y + (CB_LOGO_H - (float)l.h) * 0.5f, a); }
}
// O material da peca em foco (docs/motion/botoes.html, C Acetinado): o matiz do
// destaque com o brilho igualado e um degrade curto. A conta so roda quando a cor muda.
static const Acetinado *cbAcet(void) {
  static Acetinado m;
  static float de[3] = { -1, -1, -1 };
  float c[3];
  ajustes_acento(&c[0], &c[1], &c[2]);
  if (memcmp(c, de, sizeof c)) { m = acetinado(c[0], c[1], c[2], tintafoco_contraste(0xFFFFFFFFu) < 2.6f); memcpy(de, c, sizeof c); }
  return &m;
}
static unsigned cbRgb(const float *c, float a);
// A letra acompanha o material: branca no forte, escura no claro. Vira no meio.
static unsigned cbTinta(float f) {
  const Acetinado *m = cbAcet();
  float c[3], k = anim_clamp((f - 0.42f) / 0.16f, 0.0f, 1.0f);
  c[0] = anim_mistura(GFX_TOK_R(NV_C_GLASS_FG), m->tinta[0], k);
  c[1] = anim_mistura(GFX_TOK_G(NV_C_GLASS_FG), m->tinta[1], k);
  c[2] = anim_mistura(GFX_TOK_B(NV_C_GLASS_FG), m->tinta[2], k);
  return cbRgb(c, 1.0f);
}
static unsigned cbRgb(const float *c, float a) {
  return ((unsigned)(c[0] * 255.0f + 0.5f) << 24) | ((unsigned)(c[1] * 255.0f + 0.5f) << 16) |
         ((unsigned)(c[2] * 255.0f + 0.5f) << 8) | (unsigned)(anim_clamp(a, 0, 1) * 255.0f + 0.5f);
}
static void cbAcetinado(GfxRect r, float raioPx, float a) {
  const Acetinado *m = cbAcet();
  float pos[2] = { 0.0f, 1.0f };
  unsigned cor[2] = { cbRgb(m->cima, a), cbRgb(m->baixo, a) };
  gfx_degrade(r, raioPx, 0, 2, pos, cor);
}
static void cbCapsula(GfxRect r, unsigned cor, float a) {
  if (a <= 0.002f || r.w <= 0) return;
  // Em foco ($glass-seg-on) a capsula leva a cor de destaque, como os botoes
  // do Hero; so o Continuar do cartao do episodio fica em vidro (cbCapsulaVidro).
  if (cor == NV_C_GLASS_SEG_ON) {
    cbAcetinado(r, r.h * 0.5f, a);
    return;
  }
  if (ajustes_vidro()) gfx_vidro_chip(r, 0.5f, 0.0f, a);
  gfx_cor(r, 0.5f, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
}
// A capsula que acende no lugar: o repouso embaixo e a cor de foco por cima, na
// medida de `f` (foco_vivo). Em f = 1 sobra so a cor, como na pose parada.
static void cbCapsulaF(GfxRect r, float f, float a) {
  if (f < 1.0f) cbCapsula(r, NV_C_GLASS_CHIP, a);
  if (f > 0.0f) cbCapsula(r, NV_C_GLASS_SEG_ON, a * f);
}
// O lugar de uma imagem que ainda nao chegou, ou que nao existe, com o canto da
// propria peca: em capsula, um retrato 2:3 virava um oval com pontas.
static void cbPlaca(GfxRect r, float raioPx, float a) {
  float raio = raioPx / r.h;
  if (a <= 0.002f || r.w <= 0) return;
  if (ajustes_vidro()) gfx_vidro_chip(r, raio, 0.0f, a);
  gfx_cor(r, raio, GFX_TOK_RGB(NV_C_GLASS_CHIP), GFX_TOK_A(NV_C_GLASS_CHIP) * a);
}
static void cbCapsulaVidro(GfxRect r, unsigned cor, float a) {
  if (a <= 0.002f || r.w <= 0) return;
  if (ajustes_vidro()) gfx_vidro_chip(r, 0.5f, 0.0f, a);
  gfx_cor(r, 0.5f, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
}
// Trilho de secoes na lateral direita. Em repouso, uma marca pequena por secao
// e o nome da atual (CB-02, CB-14); ao trocar de secao os nomes aparecem por
// CB_TRILHO_FICA_S e recolhem (CB-18). A marca da atual estica no lugar: nada
// viaja de uma para a outra.
static void cbMenu(float a, float dt) {
  static const float vp[3] = { 0.0f, 0.25f, 1.0f };
  static char dono;
  int i, n = cbN + 1, abre;
  float o;
  unsigned vc[3];
  cbTrilhoT += dt;
  if (a <= 0.002f || cbAt <= 0) return;
  abre = cbTrilhoT < CB_TRILHO_FICA_S;
  cbMenuW = cbRampa(cbMenuW, abre ? 1.0f : 0.0f, dt, abre ? 240.0f : 420.0f);
  o = anim_suave(cbMenuW);
  vc[0] = vc[1] = cbAlfa(CB_S65, a * (0.6f + 0.4f * o)); vc[2] = cbAlfa(CB_S00, a);
  gfx_degrade_radial((GfxRect){ 1280.0f, 0.0f, 640.0f, 560.0f + 200.0f * o }, 1.0f, 0.32f, 0.75f, 0.75f, 3, vp, vc);
  for (i = 0; i < n; i++) {
    const char *rot = i == 0 ? i18n("Visão geral") : i18n(CB_NOME[cbLista[i]]);
    float f = foco_vivo(&dono, i, i == cbAt), d = fabsf((float)(i - cbAt));
    float y = anim_mistura(CB_TRILHO_Y + CB_TRILHO_PASSO * (float)i, CB_TRILHO_AY + CB_TRILHO_APASSO * (float)i, o);
    float pe = cbEntra(150.0f + 24.0f * d, 360.0f), ex = (1.0f - pe) * 28.0f, w = 16.0f + 16.0f * f;
    float al = fmaxf(f, o * GFX_TOK_A(NV_C_GLASS_FG_66)) * a * pe;
    gfx_cor((GfxRect){ ex + CB_TRILHO_DIR - w, y, w, 3.0f }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), anim_mistura(0.40f, 1.0f, f) * a * pe);
    if (al > 0.002f) {
      TxtLinha l = txt_linha_bruta(TXT_CB_22B, rot, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
      txt_desenhar_alpha(l, ex + CB_TRILHO_TXT - (float)l.w, y + 1.5f - (float)l.h * 0.5f, al);
    }
  }
}

// "⌄ Proxima secao" no pe (CB-01, CB-18). Detalhes e a ultima: sem dica.
static void cbDica(const char *rot, float a) {
  TxtLinha l;
  float w, x;
  if (!rot || !rot[0] || a <= 0.002f) return;
  l = txt_linha_bruta(TXT_CB_22B, rot, GFX_TOK_BYTES(NV_C_GLASS_FG_88), 255);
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
  // cbIniciarQuadro ja atualizou o titulo e o mapa de secoes deste quadro.
  if (cbN >= 1) cbDica(i18n(CB_NOME[cbLista[1]]), a);
  cbPreCarregar();
}

// A arte de `url` em manchas desfocadas (blur 150 da prancha, sigma 75) sobre
// $bg-neutral, composta na CPU numa textura pequena e opaca: `nm` caixas com a
// opacidade de cada uma; `veu` poe tambem o veu de leitura da CF-13. So roda
// quando a arte muda; nenhuma passada de desfoque por quadro.
static int cbCampoGerar(GLuint *tex, const char *url, const GfxRect *cx, const float *op, int nm, int veu) {
  enum { CW = 64, CH = 36, B = 9, GW = CW + 2 * B, GH = CH + 2 * B, R = 7 };
  static float g[GH][GW][4], h[GH][GW][4];
  static unsigned char out[CW * CH * 4];
  unsigned char px[16 * 16 * 4];
  float peso[R + 1], soma = 0.0f, cel = 1920.0f / CW, asp = tex_aspecto(url);
  int x, y, c, k, m;
  if (!tex_cores(url, px)) return 0;
  if (asp <= 0.05f) asp = 2.0f / 3.0f;
  for (k = 0; k <= R; k++) { float d = (float)k * cel / 75.0f; peso[k] = expf(-0.5f * d * d); soma += k ? 2.0f * peso[k] : peso[k]; }
  for (k = 0; k <= R; k++) peso[k] /= soma;
  for (x = 0; x < CW * CH; x++) { out[x * 4] = 8; out[x * 4 + 1] = 8; out[x * 4 + 2] = 9; out[x * 4 + 3] = 255; }
  for (m = 0; m < nm; m++) {
    // A arte em cover na caixa quadrada, premultiplicada.
    for (y = 0; y < GH; y++) for (x = 0; x < GW; x++) {
      float sx = ((float)(x - B) + 0.5f) * cel, sy = ((float)(y - B) + 0.5f) * cel;
      float u = (sx - cx[m].x) / cx[m].w, w = (sy - cx[m].y) / cx[m].h;
      int dentro = u >= 0 && u < 1 && w >= 0 && w < 1, iu, iv;
      if (asp < 1.0f) w = 0.5f + (w - 0.5f) * asp; else u = 0.5f + (u - 0.5f) / asp;
      iu = (int)(u * 16.0f); iv = (int)(w * 16.0f);
      if (iu < 0) iu = 0; if (iu > 15) iu = 15; if (iv < 0) iv = 0; if (iv > 15) iv = 15;
      for (c = 0; c < 3; c++) g[y][x][c] = dentro ? (float)px[(iv * 16 + iu) * 4 + c] : 0.0f;
      g[y][x][3] = dentro ? 1.0f : 0.0f;
    }
    for (y = 0; y < GH; y++) for (x = 0; x < GW; x++) for (c = 0; c < 4; c++) {
      float t = g[y][x][c] * peso[0];
      for (k = 1; k <= R; k++) t += peso[k] * ((x - k >= 0 ? g[y][x - k][c] : 0.0f) + (x + k < GW ? g[y][x + k][c] : 0.0f));
      h[y][x][c] = t;
    }
    for (y = 0; y < CH; y++) for (x = 0; x < CW; x++) {
      float p[4];
      for (c = 0; c < 4; c++) {
        p[c] = h[y + B][x + B][c] * peso[0];
        for (k = 1; k <= R; k++) p[c] += peso[k] * (h[y + B - k][x + B][c] + h[y + B + k][x + B][c]);
      }
      for (c = 0; c < 3; c++) {
        float f = (float)out[(y * CW + x) * 4 + c] * (1.0f - p[3] * op[m]) + p[c] * op[m];
        out[(y * CW + x) * 4 + c] = (unsigned char)(f > 255.0f ? 255.0f : f + 0.5f);
      }
    }
  }
  // O veu: da esquerda (aberto) a metade (65 %), e no alto e no pe.
  if (veu) for (y = 0; y < CH; y++) for (x = 0; x < CW; x++) {
    float fx = ((float)x + 0.5f) / CW, fy = ((float)y + 0.5f) / CH, a1, a2;
    a1 = 0.65f * (fx >= 0.5f ? 1.0f : fx / 0.5f);
    a2 = fy < 0.25f ? 0.65f * (1.0f - fy / 0.25f) : fy < 0.55f ? 0.0f : fy >= 0.95f ? 1.0f : (fy - 0.55f) / 0.40f;
    for (c = 0; c < 3; c++) {
      float b = c == 2 ? 9.0f : 8.0f, r = (float)out[(y * CW + x) * 4 + c];
      r += (b - r) * a1; r += (b - r) * a2;
      out[(y * CW + x) * 4 + c] = (unsigned char)(r + 0.5f);
    }
  }
  if (!*tex) glGenTextures(1, tex);
  glBindTexture(GL_TEXTURE_2D, *tex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, CW, CH, 0, GL_RGBA, GL_UNSIGNED_BYTE, out);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  gfx_tex_esquecer(*tex);
  return 1;
}

// ---- conteudo das secoes (lotes CB-2 a CB-6) -------------------------------
static float cbDt;   // passo do quadro, posto por cbDesenhar

// Peca de linha: texto bruto com a cor do token, devolve a largura.
static float cbTexto(TxtEstilo est, const char *s, unsigned cor, float x, float y, float a) {
  TxtLinha l;
  if (!s || !s[0]) return 0.0f;
  l = linhaTinta(est, s, cor, 0.0f);
  if (a > 0.002f) linhaPintar(l, cor, x, y, a);
  return (float)l.w;
}
// A caixa de linha do texto no app tem 1,21 do corpo; o no da prancha tem a
// entrelinha dele. O texto fica no mesmo lugar tirando metade da diferenca.
#define CB_TOPO(corpo, lh) (((corpo) * (1.21f - (lh))) * 0.5f)
static float cbTextoLarg(TxtEstilo est, const char *s) { return s && s[0] ? (float)txt_largura(est, s) : 0.0f; }
// Marca do TMDB antes da nota (CB-02, CB-05): o arquivo da marca na altura
// pedida; sem ele ainda, a pilula com o nome. Devolve a largura ocupada.
static float cbSeloTmdb(float x, float y, float h, float a) {
  const char *arq = extras_caminho_marca(EX_TMDB);
  GLuint tex = arq && arq[0] && !tex_falhou(arq) ? tex_obter(arq) : 0;
  GfxRect selo;
  if (tex) {
    float asp = tex_aspecto(arq), w = h * (asp > 0.0f ? asp : 1.0f);
    gfx_tex_aspect_atual = 0.0f;
    gfx_rect((GfxRect){ x, y, w, h }, tex, GFX_ARTE, 0, 0, 0, 0.0f, 1, 1, 1, a);
    return w;
  }
  selo = (GfxRect){ x, y, 16.0f + cbTextoLarg(TXT_G16B, "TMDB"), h };
  if (a > 0.002f) gfx_cor(selo, 0.5f, GFX_TOK_RGB(NV_C_GLASS_CHIP), GFX_TOK_A(NV_C_GLASS_CHIP) * a);
  cbTexto(TXT_G16B, "TMDB", NV_C_GLASS_FG_88, x + 8.0f, y + (h - 20.0f) * 0.5f, a);
  return selo.w;
}
static void cbIcone(const char *nome, float x, float y, float t, unsigned cor, float a) {
  // O play, o pular e as aspas das pranchas ocupam ~3/4 da caixa; o contorno
  // do nosso desenho ocupa a caixa toda e saia maior que o rotulo.
  if (!strcmp(nome, "aj_play") || !strncmp(nome, "aj_skip-", 8) || !strcmp(nome, "aj_quote")) {
    x += t * 0.13f; y += t * 0.13f; t *= 0.74f;
  }
  if (a > 0.002f) gfx_icone((GfxRect){ x, y, t, t }, nome, GFX_TOK_RGB(cor), GFX_TOK_A(cor) * a);
}
// " · " entre pecas de uma linha: 16 de cada lado, o ponto em $glass-fg-62.
static float cbSep(TxtEstilo est, float x, float y, float a) {
  return 16.0f + cbTexto(est, "·", NV_C_GLASS_FG_62, x + 16.0f, y, a) + 16.0f;
}
// "8h58", "54 min".
static void cbDuracao(int min, char *dst, size_t n) {
  if (min >= 60) snprintf(dst, n, "%dh%02d", min / 60, min % 60);
  else snprintf(dst, n, i18n("%d min"), min);
}
// A mesma foto do TMDB em outro tamanho (w300 da lista -> w780 do cartao em
// foco, w1280 do fundo). Outra origem passa como veio.
static const char *cbUrlTam(const char *u, const char *tam) {
  static char buf[6][512];
  static int k;
  const char *p, *barra;
  char *o;
  if (!u || !u[0] || !(p = strstr(u, "image.tmdb.org/t/p/"))) return u;
  p += strlen("image.tmdb.org/t/p/");
  if (!(barra = strchr(p, '/'))) return u;
  o = buf[k++ % 6];
  snprintf(o, sizeof buf[0], "%.*s%s%s", (int)(p - u), u, tam, barra);
  return o;
}

// ---- Episodios (CB-02 a7mk1, CB-03 EZdGK; M-02 R7Szqb) ----------------------
// A tira: o cartao em foco 640 x 360 na margem, o texto dele ao lado e os
// vizinhos 300 x 169; o anterior e o seguinte do seguinte espiam a 40 %. O
// episodio ja visto recua (cbEpRecuo). ← → andam um episodio; nas pontas da
// temporada passam para a vizinha; nas pontas da serie batem.
#define CB_EP_TEMP_Y   546.0f
#define CB_EP_TXT_X    792.0f
#define CB_EP_META_Y   860.0f    // sem sinopse; ela empurra as duas para cima
#define CB_EP_TIT_Y    (904.0f - CB_TOPO(52.0f, 1.05f))
#define CB_EP_SIN_PE   959.0f    // pe do bloco de texto
#define CB_EP_SIN_W    640.0f
#define CB_EP_SIN_LEAD 35.0f
#define CB_EP_DATA_Y   997.0f
static const float CB_EP_SX[6] = { -528, -204, 120, 1464, 1788, 2112 };
static const float CB_EP_SO[6] = { 0, 0.4f, 1, 1, 0.4f, 0 };
static int   cbEpCol = -1, cbEpTxtDe = -1;   // cbEpTxtDe: indice absoluto do texto que sai
static float cbEpPos, cbEpPosV, cbEpTempo;
static CbTroca cbEpTxt = CB_TROCA_PRONTA;
static int   cbEpSinAbs = -1;                // sinopse na tela
static float cbEpSinA;
static float cbEpSobe, cbEpSobeV, cbEpSobeDe;   // quanto a sinopse levanta o titulo (e o do texto que sai)
static float cbFoVis(void);

static const CatEp *cbEp(int c) {
  return c >= 0 && c < epVisiveis() ? cat_episodio(idx, epAbsoluto(c)) : NULL;
}
// O episodio `c` da temporada `k`, que nao e a que esta na tela.
static const CatEp *cbEpDe(int k, int c) {
  int i, n = cat_n_episodios(idx), t = temporadaEm(k);
  for (i = 0; c >= 0 && i < n; i++) {
    const CatEp *e = cat_episodio(idx, i);
    if (e && e->temporada == t && c-- == 0) return e;
  }
  return NULL;
}
static int cbEpVisto(const CatEp *e) {
  const CatItem *ci = cat_item(idx);
  return e && ci && vistoep_estado(ci->imdb, e->temporada, e->episodio) == 1;
}
// Percentual do ponto salvo NESTE episodio; 0 = sem ponto.
static int cbEpPct(const CatEp *e) {
  const CatItem *ci = cat_item(idx);
  if (!e || !ci || ci->progresso <= 0 || ci->progresso >= ajustes_cw_concluido()) return 0;
  return ci->temporada == e->temporada && ci->episodio == e->episodio ? ci->progresso : 0;
}
static void cbEpSincronizar(void) {
  int n = epVisiveis();
  if (cbEpCol < 0 || cbEpCol >= n) {
    cbEpCol = foco.colunaLembrada[SEC_EPISODIOS];
    if (cbEpCol < 0 || cbEpCol >= n) cbEpCol = 0;
    cbEpPos = (float)cbEpCol; cbEpPosV = 0.0f;
  }
  if (cbSecao() == CB_EPI && nivel) {
    foco.fileira = SEC_EPISODIOS;
    foco.coluna = cbEpCol;
    foco.colunaLembrada[SEC_EPISODIOS] = cbEpCol;
    epAncora = cbEpCol;
  }
}
// Atras da tira vai OUTRA foto do episodio, nunca a do cartao (dono, 26/12). A
// resposta do TMDB demora: ate ela chegar fica a cena que esta na tela. Sem
// outra foto boa, ou com o episodio escondido, a arte da temporada: um fundo sem
// texto que nenhuma secao usa. A do proprio cartao, so se nao houver mais nada.
static const char *cbArteTemporada(void) {
  const char *hero = arteDe(idx);
  int i, k = 0, n = cbartes_n();
  for (i = 0; i < n; i++) {
    const char *u = cbartes_url(i);
    if (u && !(hero && artehero_mesma_foto(u, hero)) && k++ == CB_IMAGENS) return u;
  }
  return NULL;
}
static const char *cbArteEpisodio(void) {
  static char buf[2][200];
  static int vez;
  const CatItem *ci = cat_item(idx);
  const CatEp *e;
  const char *temp;
  int r;
  cbEpSincronizar();
  e = cbEp(cbEpCol);
  if (!e) return NULL;
  if (!epOculto(e) && e->thumb[0]) {
    if (cbEpTempo > 0.15f || !nivel) cbartes_ep_pedir(ci, e->temporada, e->episodio, e->thumb);
    r = cbartes_ep(ci, e->temporada, e->episodio, buf[vez], sizeof buf[0]);
    if (r == 1) { const char *u = buf[vez]; vez ^= 1; return u; }
    if (r == 0) return cbSecao() == CB_EPI && cbArte[0] ? cbArte : NULL;
  }
  temp = cbArteTemporada();
  return temp ? temp : epOculto(e) || !e->thumb[0] ? NULL : cbUrlTam(e->thumb, "w1280");
}
static void cbEpTrocar(int col) {
  if (col == cbEpCol) return;
  if (cbTrocaVai(&cbEpTxt)) { cbEpTxtDe = epAbsoluto(cbEpCol); cbEpSobeDe = cbEpSobe; }
  cbEpSobe = cbEpSobeV = 0.0f;
  cbCenaDx = col > cbEpCol ? 1.0f : -1.0f; cbCenaDy = 0.0f;
  cbEpCol = col;
  cbEpTempo = cbCenaT = 0.0f;
  cbEpSincronizar();
}
// Outra temporada. `junto`: o foco atravessou a ponta e as duas tiras andam
// como uma so; senao a nova entra do lado para onde a pessoa andou.
static void cbEpOutraTemporada(int d, int junto) {
  int velha = temporada, nv = epVisiveis(), abs = epAbsoluto(cbEpCol);
  float pos = cbEpPos;
  temporada += d; epAncora = 0;
  if (cbTrocaVai(&cbEpTxt)) { cbEpTxtDe = abs; cbEpSobeDe = cbEpSobe; }
  cbEpSobe = cbEpSobeV = 0.0f;
  if (junto) {
    int n = epVisiveis();
    cbEpCol = d > 0 ? 0 : (n > 0 ? n - 1 : 0);
    cbEpSaiPos = d > 0 ? (float)nv : -(float)n;   // tira velha = nova + isto
    cbEpPos = pos - cbEpSaiPos;                    // a velocidade continua
  }
  if (junto || cbEpTrocaT > CB_TROCA_CORRE_S) {
    cbEpSaiTemp = velha; cbEpSaiJunto = junto;
    if (!junto) cbEpSaiPos = pos;
    cbEpTroca = anim_politica_reduzida ? 1.0f : 0.0f; cbEpTrocaDir = junto ? 0 : d > 0 ? 1 : -1;
  }
  cbEpTempo = cbCenaT = cbEpTrocaT = 0.0f;
  cbCenaDx = d > 0 ? 1.0f : -1.0f; cbCenaDy = 0.0f;
}
static void cbTemporadaNome(int k, char *dst, size_t n) {
  int t = temporadaEm(k);
  if (t == 0) snprintf(dst, n, "%s", i18n("Especiais"));
  else snprintf(dst, n, i18n("Temporada %d"), t);
}
// Troca de temporada pela linha das temporadas: cai no episodio em andamento
// se ele for desta temporada, senao no primeiro. A tira nova entra do lado
// para onde a pessoa andou.
static void cbEpTemporadaIr(int d) {
  const CatItem *ci = cat_item(idx);
  int c, n;
  cbEpOutraTemporada(d, 0);
  cbEpCol = 0;
  n = epVisiveis();
  for (c = 0; ci && c < n; c++) {
    const CatEp *e = cbEp(c);
    if (e && e->temporada == ci->temporada && e->episodio == ci->episodio && ci->progresso > 0) { cbEpCol = c; break; }
  }
  cbEpPos = (float)cbEpCol; cbEpPosV = 0.0f;
  cbEpSincronizar();
}
// Na linha das temporadas o destaque anda na hora e a tira troca quando ele
// para: passar por uma temporada a caminho de "Lista" nao a abre.
#define CB_EP_TEMP_PARA_S 0.26f
static int   cbEpTempAlvo;
static float cbEpTempT;
static void cbEpTempAplicar(void) { if (cbEpNaTemp == 1 && cbEpTempAlvo != temporada) cbEpTemporadaIr(cbEpTempAlvo - temporada); }
static int cbEpTecla(SDL_Keycode k) {
  const CatItem *ci = cat_item(idx);
  int n = epVisiveis(), nt = ci && ci->nTemporadas > 0 ? ci->nTemporadas : 1;
  // Na linha das temporadas ← → trocam de temporada de uma vez.
  // Depois da ultima temporada vem o botao "Lista" (cbEpNaTemp 2).
  if (cbEpNaTemp && (k == SDLK_LEFT || k == SDLK_RIGHT)) {
    int d = k == SDLK_RIGHT ? 1 : -1;
    if (cbEpNaTemp == 2) { if (d > 0 || nt < 2) return 0; cbEpNaTemp = 1; cbEpTempAlvo = nt - 1; cbEpTempT = 0.0f; return 1; }
    if (cbEpTempAlvo + d >= nt) { cbEpNaTemp = 2; cbEpTempAlvo = temporada; return 1; }
    if (cbEpTempAlvo + d < 0) return 0;
    cbEpTempAlvo += d; cbEpTempT = 0.0f;
    return 1;
  }
  if (k == SDLK_RIGHT) {
    if (cbEpCol + 1 < n) { cbEpTrocar(cbEpCol + 1); return 1; }
    if (temporada + 1 < nt) {
      cbEpOutraTemporada(1, 1);
      cbEpSincronizar();
      return 1;
    }
    return 0;
  }
  if (k == SDLK_LEFT) {
    if (cbEpCol > 0) { cbEpTrocar(cbEpCol - 1); return 1; }
    if (temporada > 0) {
      cbEpOutraTemporada(-1, 1);
      cbEpSincronizar();
      return 1;
    }
    return 0;
  }
  return 0;
}

// Posicao, tamanho e opacidade de um cartao a `d` colunas do foco (fracao =
// no meio do deslize: os cartoes trocam de tamanho junto com a tira).
static void cbEpSlot(float d, GfxRect *r, float *op, float *grande) {
  float f = d + 2.0f, t, x, w, o;
  int i;
  if (f < 0.0f) f = 0.0f;
  if (f > 5.0f) f = 5.0f;
  i = (int)f; if (i > 4) i = 4;
  t = f - (float)i;
  x = anim_mistura(CB_EP_SX[i], CB_EP_SX[i + 1], t);
  o = anim_mistura(CB_EP_SO[i], CB_EP_SO[i + 1], t);
  { float g = anim_clamp(1.0f - fabsf(d), 0.0f, 1.0f);
    w = anim_mistura(300.0f, 640.0f, g);
    *grande = g;
    *r = (GfxRect){ x, anim_mistura(812.0f, 621.0f, g), w, w * 9.0f / 16.0f }; }
  *op = o;
}
// O EPISODIO VISTO RECUA (dono, 26/12, variacao F): na fila e na lista a foto apaga
// e leva um check fino no meio; o que falta ver fica em cores. Com o foco (`k` vai a
// 0) as cores voltam, e quem diz "Visto" e o botao. O marcado na hora recua devagar;
// o que entra na fila ja vem recuado.
// `aVeu` separado de `a`: o cartao que espia ja e translucido, e com a mesma
// opacidade o veu nele quase nao apagava.
static void cbEpRecuo(GfxRect r, float raioPx, float ico, int chave, int visto, float k, float a, float aVeu) {
  static struct { int k; float v; unsigned q; } t[40];
  float v, alvo = visto ? 1.0f : 0.0f, e;
  int i, p = -1, velho = 0;
  for (i = 0; i < 40 && p < 0; i++) { if (t[i].k == chave) p = i; else if (t[i].q < t[velho].q) velho = i; }
  if (p < 0) { p = velho; t[p].k = chave; t[p].v = alvo; }
  else if (anim_quadro_id - t[p].q > 4 || anim_dt_quadro <= 0.0f) t[p].v = alvo;
  else if (t[p].q != anim_quadro_id) t[p].v = cbRampa(t[p].v, alvo, cbDt, 360.0f);
  t[p].q = anim_quadro_id;
  v = anim_suave(t[p].v) * anim_clamp(k, 0.0f, 1.0f);
  if (v * a <= 0.002f) return;
  gfx_cor(r, raioPx / r.h, GFX_TOK_RGB(NV_C_BG_NEUTRAL), 0.72f * v * aVeu);
  e = ico * (anim_politica_reduzida ? 1.0f : 0.8f + 0.2f * anim_saida(t[p].v));
  gfx_icone((GfxRect){ r.x + (r.w - e) * 0.5f, r.y + (r.h - e) * 0.5f, e, e }, "aj_check", GFX_TOK_RGB(NV_C_GLASS_FG),
            0.88f * a * anim_clamp(2.0f * k - 1.0f, 0.0f, 1.0f) * anim_suave(t[p].v));
}
// O pe do cartao: o botao e a linha do tempo. A linha para onde a pessoa parou
// (com quanto falta). Visto: estado e acao numa peca so, "✓ Visto | Reassistir", no
// vidro escuro da Ilha. A ver: so o botao, a duracao ja esta ao lado do titulo.
static void cbEpFaixa(const CatEp *e, GfxRect c, float a) {
  static const float pos[2] = { 0.0f, 1.0f };
  const unsigned cor[2] = { cbAlfa(CB_S00, a), cbAlfa(NV_C_BG_NEUTRAL, a * 0.74f) };
  int pct = cbEpPct(e), min = minutosDe(e->duracao), fim = pct <= 0 && cbEpVisto(e);
  const char *rot = pct > 0 ? i18n("Continuar") : fim ? i18n("Reassistir") : i18n("Assistir");
  float pe = c.y + c.h - 24.0f, dir = c.x + c.w - 24.0f;
  GfxRect cap;
  if (a <= 0.002f) return;
  gfx_degrade((GfxRect){ c.x, c.y + c.h * 0.5f, c.w, c.h * 0.5f }, (float)NV_R_CONTAINER, 0, 2, pos, cor);
  if (pct > 0) {
    const Acetinado *m = cbAcet();
    GfxRect tr = { c.x + 24.0f, pe - 6.0f, c.w - 48.0f, 6.0f };
    gfx_cor(tr, 0.5f, 1, 1, 1, 0.28f * a);
    tr.w *= (float)pct / 100.0f;
    gfx_cor(tr, 0.5f, m->cima[0], m->cima[1], m->cima[2], a);
    pe -= 6.0f + 18.0f;
  }
  cap = (GfxRect){ c.x + 24.0f, pe - 48.0f, 52.0f + cbTextoLarg(TXT_CB_22B, rot) + 24.0f, 48.0f };
  if (fim) {
    const char *sv = i18n("Visto");
    float w1 = 49.0f + cbTextoLarg(TXT_CB_22M, sv) + 16.0f;
    GfxRect v = { cap.x, pe - 52.0f, w1 + cap.w + 4.0f, 52.0f };
    if (ajustes_vidro()) gfx_vidro_chip(v, 0.5f, 0.0f, a);
    gfx_cor(v, 0.5f, 0.051f, 0.067f, 0.086f, 0.78f * a);
    gfx_anel(v, 0.5f, 1.0f, 1, 1, 1, 0.14f * a);
    cbIcone("aj_check", v.x + 18.0f, v.y + 14.5f, 23.0f, NV_C_GLASS_FG, a);
    cbTexto(TXT_CB_22M, sv, NV_C_GLASS_FG, v.x + 49.0f, v.y + 12.5f, a);
    cap.x += w1; cap.y = v.y + 4.0f; cap.h = 44.0f;
  }
  // O foco mora no botao do cartao; na linha das temporadas ele volta a vidro.
  { static char dono;
    float f = foco_vivo(&dono, 0, !cbEpNaTemp);
    unsigned tinta = cbTinta(f);
    if (f < 1.0f) cbCapsulaVidro(cap, NV_C_GLASS_SEG_ON, a * (1.0f - f * f));
    if (f > 0.0f) cbAcetinado(cap, cap.h * 0.5f, a * f);
    cbIcone(fim ? "aj_rotate-ccw" : "aj_play", cap.x + 18.0f, cap.y + (cap.h - 24.0f) * 0.5f, 24.0f, tinta, a);
    cbTexto(TXT_CB_22B, rot, tinta, cap.x + 52.0f, cap.y + (cap.h - 27.0f) * 0.5f, a); }
  if (pct > 0 && min > 0) {
    char t[32], lin[64];
    cbDuracao((min * (100 - pct) + 99) / 100, t, sizeof t);
    snprintf(lin, sizeof lin, i18n("%s restantes"), t);
    cbTexto(TXT_CB_22M, lin, NV_C_GLASS_FG_88, dir - cbTextoLarg(TXT_CB_22M, lin), cap.y + 10.5f, a);
  }
}
static void cbEpCartao(const CatEp *e, float d, float dx, float a) {
  GfxRect r;
  float op, g, al, raio;
  GLuint tex = 0;
  const char *url;
  if (!e) return;
  cbEpSlot(d, &r, &op, &g);
  r.x += dx;
  al = a * op;
  if (al <= 0.002f || r.x > NV_TELA_W || r.x + r.w < 0) return;
  raio = anim_mistura((float)NV_R_CARD, (float)NV_R_CONTAINER, g);
  if (g > 0.01f) gfx_sombra_caixa(r, raio, 0.0f, 16.0f, 40.0f, cbAlfa(NV_C_FLOW00_SHADOW, al * g));
  url = e->thumb[0] ? cbUrlTam(e->thumb, g > 0.3f ? "w780" : "w300") : NULL;
  if (url && !tex_falhou(url)) tex = tex_obter(url);
  if (!tex && url && g > 0.3f) {   // o w780 ainda nao chegou: o w300 enquanto isso
    const char *pq = cbUrlTam(e->thumb, "w300");
    if (!tex_falhou(pq)) { tex = tex_obter(pq); if (tex) url = pq; }
  }
  if (tex && epOculto(e)) {
    GLuint tb = gfx_desfocado(tex, url);
    if (tb) tex = tb;
    else tex = 0;
  }
  // A chave e a miniatura, e nao o tamanho: o w780 que chega sobre o w300 so afia.
  float chega = e->thumb[0] ? arteChega(e->thumb, tex != 0) : 0.0f;
  if (!tex || chega < 1.0f) {
    float ap = tex ? al * focoPassoA(0, chega) : al;
    // Sem a imagem ainda: a placa com o canto do cartao (nao a capsula).
    gfx_cor(r, r.h > 0.0f ? raio / r.h : 0.0f, GFX_TOK_RGB(NV_C_GLASS_CHIP), GFX_TOK_A(NV_C_GLASS_CHIP) * ap);
    txt_bloco_corta_bruto(TXT_CB_22X, epOculto(e) ? i18n("Sem spoilers") : e->nome, GFX_TOK_BYTES(NV_C_GLASS_FG_88), r.x + 20.0f, r.y + 20.0f,
                          r.w - 40.0f, 31.0f, al * anim_clamp(1.0f - 2.5f * chega, 0.0f, 1.0f), 2);
  }
  if (tex) gfx_arte_cover_pb(r, tex, tex_aspecto(url), raio, 0, 0.0f, al * chega);
  if (g > 0.01f) cbEpFaixa(e, r, al * anim_clamp((g - 0.5f) * 2.0f, 0.0f, 1.0f));
  cbEpRecuo(r, raio, 44.0f, e->temporada * 1000 + e->episodio, cbEpVisto(e) && cbEpPct(e) <= 0, 1.0f - g, al, a * anim_clamp(op * 2.5f, 0.0f, 1.0f));
}
// "Episodio 4 · ⏱ 54 min · TMDB 8,1" e o titulo, ao lado do cartao em foco.
static void cbEpTexto(const CatEp *e, float a, const CbTroca *tr, float sobe) {
  char num[48], dur[32] = "", nota[16] = "";
  float x = CB_EP_TXT_X, y, e0, e1;
  int min;
  if (!e || a <= 0.002f) return;
  e0 = tr ? cbTrocaLinha(tr, 0) : 1.0f;
  e1 = tr ? cbTrocaLinha(tr, 1) : 1.0f;
  y = CB_EP_META_Y - sobe + cbTrocaDy(e0);
  snprintf(num, sizeof num, i18n("Episódio %d"), e->episodio);
  x += cbTexto(TXT_CB_24X, num, NV_C_GLASS_FG_88, x, y, a * e0);
  min = minutosDe(e->duracao);
  if (min > 0) {
    cbDuracao(min, dur, sizeof dur);
    x += cbSep(TXT_CB_24X, x, y, a * e0);
    x += cbTexto(TXT_CB_24X, dur, NV_C_GLASS_FG_88, x, y, a * e0);
  }
  if (e->nota > 0) {
    badge_nota_texto(nota, sizeof nota, e->nota);
    x += cbSep(TXT_CB_24X, x, y, a * e0);
    x += cbSeloTmdb(x, y - 5.0f, 38.0f, a * e0) + 10.0f;
    cbTexto(TXT_CB_24X, nota, NV_C_GLASS_FG, x, y, a * e0);
  }
  { txt_cabe_bruta(TXT_CB_52B, epOculto(e) ? i18n("Sem spoilers") : e->nome, GFX_TOK_BYTES(NV_C_GLASS_FG), CB_EP_TXT_X, CB_EP_TIT_Y - sobe + cbTrocaDy(e1), 640.0f, 0.6f, a * e1); }
}
// Legenda do vizinho da direita: "Cavalo de Troia" / "Episodio 5 · ⏱ 50 min".
static void cbEpLegenda(int col, GfxRect r, float a) {
  const CatEp *e = cbEp(col);
  char lin[64], dur[32];
  float x = r.x, y = r.y + r.h + 16.0f;
  int min;
  if (!e || a <= 0.002f) return;
  { TxtLinha l = txt_linha_corta_bruta(TXT_CB_22X, epOculto(e) ? i18n("Sem spoilers") : e->nome, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, r.w);
    txt_desenhar_alpha(l, x, y, a); }
  y += 31.0f;
  snprintf(lin, sizeof lin, i18n("Episódio %d"), e->episodio);
  x += cbTexto(TXT_CB_22M, lin, NV_C_GLASS_FG_88, x, y, a);
  if ((min = minutosDe(e->duracao)) > 0) {
    cbDuracao(min, dur, sizeof dur);
    x += 8.0f + cbTexto(TXT_CB_22B, "·", NV_C_GLASS_FG_62, x + 8.0f, y, a) + 8.0f;
    cbTexto(TXT_CB_22M, dur, NV_C_GLASS_FG_88, x, y, a);
  }
}
// "6 de fevereiro de 2025" -> ano "2025" e "6 de fevereiro".
static void cbEpData(const CatEp *e, char *ano, size_t na, char *dia, size_t nd) {
  size_t n = strlen(e->data);
  ano[0] = dia[0] = 0;
  if (n >= 4 && isdigit((unsigned char)e->data[n - 1]) && isdigit((unsigned char)e->data[n - 4])) {
    snprintf(ano, na, "%s", e->data + n - 4);
    n -= 4;
    while (n > 0 && e->data[n - 1] == ' ') n--;
    if (n >= 3 && !strncmp(e->data + n - 3, " de", 3)) n -= 3;
    // "11/04/2024" vira "11/04", sem a barra solta no fim.
    while (n > 0 && strchr(" ,/.-", e->data[n - 1])) n--;
    snprintf(dia, nd, "%.*s", (int)n, e->data);
  } else snprintf(dia, nd, "%s", e->data);
}
static int cbEpFuturo(const CatEp *e) {
  char hoje[16];
  time_t t = time(NULL);
  struct tm tmv;
  if (!e->dataIso[0]) return 0;
  localtime_r(&t, &tmv);
  strftime(hoje, sizeof hoje, "%Y-%m-%d", &tmv);
  return strncmp(e->dataIso, hoje, 10) > 0;
}
// A sinopse, depois de o foco parar ($motion-dwell-ms): entra embaixo do titulo,
// que sobe para lhe dar lugar com o pe do bloco parado (CB-02); a data, sob o
// cartao. Antes disso o estado e o CB-03.
// O Light do app e o corte Display da Inter, mais junto que a Inter de texto em
// que as pranchas medem o corpo leve. O espaco que falta, ja com o tracking da
// prancha: 24/300 (CF-04), 28/300 (CB-06), 32/300 com -0,4 (CB-07) e 32/200 com
// -0,4 (CB-02).
#define CB_TRK_24L 1.0f
#define CB_TRK_28L 1.28f
#define CB_TRK_32L 1.25f
#define CB_TRK_32L_200 0.8f
static float cbTrkBlocoC(TxtEstilo est, const char *t, unsigned cor, float x, float y, float larg, float lh,
                         float trk, float a, int max, int corta);
static void cbEpSinopse(int col, float a) {
  const CatEp *e;
  const char *sin;
  char ano[8], dia[48], lin[96];
  float x = 120.0f, y = CB_EP_DATA_Y, k, h, dy;
  int abs = epAbsoluto(col), pronta;
  // A que estava sai em 80 ms quando o foco anda; a nova espera ele parar.
  pronta = cbEpTempo >= (NV_MOTION_DWELL_MS + 150.0f) / 1000.0f;
  if (cbEpSinAbs != abs && cbEpSinA <= 0.0f) cbEpSinAbs = abs;
  k = anim_politica_reduzida ? (float)NV_MOTION_FADE_REDUCED_MS : 350.0f;
  cbEpSinA = pronta && cbEpSinAbs == abs ? fminf(1.0f, cbEpSinA + cbDt * 1000.0f / k)
                                         : fmaxf(0.0f, cbEpSinA - cbDt * 1000.0f / CB_TROCA_SAI_MS);
  e = cat_episodio(idx, cbEpSinAbs);
  if (!e) return;
  sin = epOculto(e) ? i18n("Segure OK para revelar") : e->sinopse;
  h = sin[0] ? txt_bloco_corta_bruto(TXT_CB_26R, sin, GFX_TOK_BYTES(NV_C_GLASS_FG_88), CB_EP_TXT_X, 0.0f, CB_EP_SIN_W, CB_EP_SIN_LEAD, 0.0f, 3) : 0.0f;
  { float alvo = pronta && cbEpSinAbs == abs && h > 0.0f ? h + 12.0f : 0.0f;
    if (anim_politica_reduzida) { cbEpSobe = alvo; cbEpSobeV = 0.0f; }
    else cbEpSobe = anim_mola2(&cbEpSobeV, cbEpSobe, alvo, cbDt, NV_MOTION_GLIDE_W); }
  k = anim_suave(cbEpSinA);
  // So acende depois de o titulo ter saido do lugar dela.
  if (pronta && h > 0.0f) k *= anim_clamp((cbEpSobe / (h + 12.0f) - 0.55f) / 0.4f, 0.0f, 1.0f);
  if (a <= 0.002f || k <= 0.002f) return;
  dy = pronta ? cbTrocaDy(k) : 0.0f;
  if (h > 0.0f)
    txt_bloco_corta_bruto(TXT_CB_26R, sin, GFX_TOK_BYTES(NV_C_GLASS_FG_88), CB_EP_TXT_X, CB_EP_SIN_PE - h + dy,
                          CB_EP_SIN_W, CB_EP_SIN_LEAD, a * k * GFX_TOK_A(NV_C_GLASS_FG_88), 3);
  cbEpData(e, ano, sizeof ano, dia, sizeof dia);
  if (ano[0]) {
    x += cbTexto(TXT_CB_22B, ano, NV_C_GLASS_FG_88, x, y + dy, a * k);
    if (dia[0]) x += cbSep(TXT_CB_22B, x, y + dy, a * k);
  }
  if (dia[0]) {
    snprintf(lin, sizeof lin, cbEpFuturo(e) ? i18n("estreia em %s") : i18n("estreou em %s"), dia);
    cbTexto(TXT_CB_22M, lin, NV_C_GLASS_FG_88, x, y + dy, a * k);
  }
}
// "Lista" na ponta da linha das temporadas; dentro da folha, "Cartões" desfaz.
#define CB_EP_LISTA_Y 540.0f
static void cbEpBotaoLista(float a) {
  static char dono;
  const char *rot = i18n("Lista");
  float w = 54.0f + cbTextoLarg(TXT_CB_22B, rot) + 22.0f, x = 1800.0f - w, f = foco_vivo(&dono, 0, cbEpNaTemp == 2);
  unsigned tinta = cbTinta(f);
  cbCapsulaF((GfxRect){ x, CB_EP_LISTA_Y, w, 48.0f }, f, a);
  cbIcone("aj_list", x + 22.0f, CB_EP_LISTA_Y + 13.0f, 22.0f, tinta, a);
  cbTexto(TXT_CB_22B, rot, tinta, x + 54.0f, CB_EP_LISTA_Y + 10.5f, a);
}
// "‹ Temporada 1   Temporada 2" e "10 episodios · ⏱ 8h58".
// Cada nome tem a propria posicao e a propria luz: trocar de temporada rola a
// linha, e a capsula apaga numa e acende na outra.
#define CB_EP_TEMPS 64
static void cbEpTemporadas(float a) {
  static float tx[CB_EP_TEMPS], tv[CB_EP_TEMPS], ta[CB_EP_TEMPS], txTot, tvTot, aEsq, aDir, xDir;
  static unsigned visto;
  static CbTxt vTot, vDur;
  static char dono, donoF;
  const CatItem *ci = cat_item(idx);
  char nome[48], tot[48], dur[32];
  float x = 120.0f, y = CB_EP_TEMP_Y;
  int n = epVisiveis(), c, min = 0;
  int nt = ci && ci->nTemporadas > 0 ? ci->nTemporadas : 1, k;
  int nasce = anim_dt_quadro <= 0.0f || anim_politica_reduzida || anim_quadro_id - visto > FOCO_VIVO_VAO;
  visto = anim_quadro_id;
  int marca = cbEpNaTemp == 1 ? cbEpTempAlvo : temporada;   // a do destaque, antes de a tira trocar
  if (nt > CB_EP_TEMPS) nt = CB_EP_TEMPS;
  if (nt > 1) {
    // A anterior, a atual e as seguintes ate caber. A atual leva a marca do
    // trilho (28 x 4); com o foco na linha (Cima na tira) vira capsula.
    int ini = marca > 0 ? marca - 1 : 0, cortou = 0;
    float rit = 1.0f - expf(-(float)NV_MOTION_FOCUS_K * cbDt);
    if (ini > 0) x += 32.0f;
    for (k = 0; k < nt; k++) {
      float w = 0.0f, alvo = 0.0f, atual = foco_vivo(&dono, k, k == marca), f = foco_vivo(&donoF, k, cbEpNaTemp == 1 && k == marca);
      if (k < ini) x = 120.0f - 40.0f * (float)(ini - k);
      if (k >= ini && !cortou) {
        cbTemporadaNome(k, nome, sizeof nome);
        w = cbTextoLarg(TXT_CB_24B, nome);
        if (k > marca && x + w > 900.0f) { cortou = 1; if (nasce || aDir <= 0.01f) xDir = x; }
        else alvo = 1.0f;
      }
      if (nasce) { tx[k] = x; tv[k] = 0.0f; ta[k] = alvo; }
      else {
        if (ta[k] <= 0.002f && alvo > 0.0f && fabsf(tx[k] - x) > 260.0f) { tx[k] = x + (tx[k] < x ? -120.0f : 120.0f); tv[k] = 0.0f; }
        tx[k] = anim_mola2(&tv[k], tx[k], x, cbDt, NV_MOTION_GLIDE_W);
        ta[k] += (alvo - ta[k]) * rit;
      }
      if (ta[k] > 0.004f) {
        float al = a * ta[k], yk = y + 3.0f * (1.0f - atual);
        if (w <= 0.0f) { cbTemporadaNome(k, nome, sizeof nome); w = cbTextoLarg(TXT_CB_24B, nome); }
        cbCapsula((GfxRect){ tx[k] - 20.0f, y - 8.0f, w + 40.0f, 50.0f }, NV_C_GLASS_SEG_ON, al * f);
        gfx_cor((GfxRect){ tx[k], y + 42.0f, 28.0f, 4.0f }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG),
                GFX_TOK_A(NV_C_GLASS_FG) * al * atual * (1.0f - f));
        cbTexto(TXT_CB_24B, nome, cbTinta(f), tx[k], yk, al * anim_mistura(GFX_TOK_A(NV_C_GLASS_FG_62), 1.0f, atual));
      }
      if (k == ini - 1) x = 152.0f;
      else if (k >= ini && !cortou) x += w + 44.0f + (k == marca ? 26.0f : 0.0f);   // CB-02: a atual guarda 26 a mais
    }
    if (nasce) { aEsq = ini > 0; aDir = (float)cortou; }
    else { aEsq += ((ini > 0 ? 1.0f : 0.0f) - aEsq) * rit; aDir += ((float)cortou - aDir) * rit; }
    if (cortou) { xDir = nasce ? x : xDir + (x - xDir) * rit; x += 32.0f + 44.0f; }
    cbIcone("aj_chevron-left", 120.0f, y + 3.0f, 28.0f, NV_C_GLASS_FG_62, a * aEsq);
    cbIcone("aj_chevron-right", xDir, y + 3.0f, 28.0f, NV_C_GLASS_FG_62, a * aDir);
    x -= 44.0f;
  } else {
    cbTemporadaNome(temporada, nome, sizeof nome);
    x += cbTexto(TXT_CB_24B, nome, NV_C_GLASS_FG, x, y, a);
  }
  for (c = 0; c < n; c++) { const CatEp *e = cbEp(c); if (e) min += minutosDe(e->duracao); }
  snprintf(tot, sizeof tot, n == 1 ? i18n("%d episódio") : i18n("%d episódios"), n);
  // O total vem logo depois das temporadas (48 de vao): a direita e do trilho.
  x += 48.0f;
  if (nasce) { txTot = x; tvTot = 0.0f; }
  else txTot = anim_mola2(&tvTot, txTot, x, cbDt, NV_MOTION_GLIDE_W);
  x = txTot;
  x += cbTextoVivo(&vTot, TXT_CB_24M, tot, NV_C_GLASS_FG_88, x, y + 3.0f, 0.0f, 0, a);
  if (min > 0) {
    cbDuracao(min, dur, sizeof dur);
    x += cbSep(TXT_CB_24B, x, y + 3.0f, a);
    cbTextoVivo(&vDur, TXT_CB_24M, dur, NV_C_GLASS_FG_88, x, y + 3.0f, 0.0f, 0, a);
  }
}
// Uma tira inteira em volta de `pos`: a da temporada na tela (velha < 0) ou a
// de antes, enquanto sai. Os pequenos primeiro: o grande e a sombra por cima.
static void cbEpTira(int velha, float pos, float dx, float a) {
  int passo, c, c0 = (int)floorf(pos);
  if (a <= 0.002f) return;
  for (passo = 0; passo < 2; passo++)
    for (c = c0 - 2; c <= c0 + 4; c++) {
      float d = (float)c - pos;
      const CatEp *e;
      if ((fabsf(d) < 0.5f) != passo || fabsf(d) > 3.0f) continue;
      e = velha < 0 ? cbEp(c) : cbEpDe(velha, c);
      if (e) cbEpCartao(e, d, dx, a);
    }
}
static void cbEpisodios(float a) {
  int c, c0;
  float q, longe;
  cbEpSincronizar();
  if (epVisiveis() < 1) return;
  cbEpTempo += cbDt; cbEpTrocaT += cbDt;
  if ((cbEpTempT += cbDt) >= CB_EP_TEMP_PARA_S) cbEpTempAplicar();
  // Foco parado: a cena do episodio seguinte ja escolhida e aquecida, para a
  // cortina nao esperar a rede quando a pessoa andar.
  if (cbEpTempo > 0.7f && nivel && cbSecao() == CB_EPI) {
    const CatEp *px = cbEp(cbEpCol + 1);
    char u[200];
    if (px && px->thumb[0] && !epOculto(px)) {
      cbartes_ep_pedir(cat_item(idx), px->temporada, px->episodio, px->thumb);
      if (cbartes_ep(cat_item(idx), px->temporada, px->episodio, u, sizeof u) == 1 && !tex_falhou(u)) tex_obter_hero_quente(u);
    }
  }
  cbTrocaPasso(&cbEpTxt, cbDt);
  if (anim_politica_reduzida) { cbEpPos = (float)cbEpCol; cbEpPosV = 0.0f; }
  else cbEpPos = anim_mola2(&cbEpPosV, cbEpPos, (float)cbEpCol, cbDt, NV_MOTION_GLIDE_W);
  if (fabsf(cbEpPos - (float)cbEpCol) < 0.002f && fabsf(cbEpPosV) < 0.01f) cbEpPos = (float)cbEpCol;
  cbEpTroca = anim_rampa(cbEpTroca, 1.0f, cbDt, 320.0f);
  if (cbEpTroca >= 1.0f) cbEpSaiTemp = -1;
  q = anim_saida(cbEpTroca);
  cbEpTemporadas(a);
  cbEpBotaoLista(a);
  // O texto fica atras dos cartoes: o que chega passa na frente dele. Com a
  // tecla presa (a tira varios cartoes atras do foco) ele vem para a frente.
  if (cbEpTxt.sai > 0.0f) cbEpTexto(cat_episodio(idx, cbEpTxtDe), a * cbEpTxt.sai, NULL, cbEpSobeDe);
  { // Num passo so, ele acende quando o cartao ja passou; correndo, nao apaga.
    static int corre;
    float d = fabsf(cbEpPos - (float)cbEpCol);
    if (d > 1.3f) corre = 1; else if (d <= 0.0f) corre = 0;
    cbEpTexto(cbEp(cbEpCol), a * (corre ? 1.0f : anim_clamp((0.09f - d) * 14.0f, 0.0f, 1.0f)), &cbEpTxt, cbEpSobe); }
  // Troca de temporada (M-19): a tira velha sai enquanto a nova entra, as duas
  // para o mesmo lado (140 px); na ponta da temporada elas seguem emendadas.
  if (cbEpSaiTemp >= 0)
    cbEpTira(cbEpSaiTemp, cbEpSaiJunto ? cbEpPos + cbEpSaiPos : cbEpSaiPos, -(float)cbEpTrocaDir * q * 140.0f, a * (1.0f - q));
  cbEpTira(-1, cbEpPos, (float)cbEpTrocaDir * (1.0f - q) * 140.0f, a * q);
  longe = anim_clamp(fabsf(cbEpPos - (float)cbEpCol) - 1.0f, 0.0f, 1.0f);
  if (longe > 0.0f) cbEpTexto(cbEp(cbEpCol), a * longe, &cbEpTxt, cbEpSobe);
  // A legenda e do cartao a direita do foco: cada um acende a sua ao chegar la.
  c0 = (int)floorf(cbEpPos);
  for (c = c0; c <= c0 + 2; c++) {
    GfxRect r; float op, g, d = (float)c - cbEpPos;
    cbEpSlot(d, &r, &op, &g);
    cbEpLegenda(c, r, a * q * anim_clamp(1.0f - fabsf(d - 1.0f) * 2.0f, 0, 1));
  }
  cbEpSinopse(cbEpCol, a);
}

// ---- Progresso (CB-04 gKbVc) -----------------------------------------------
// Leitura, sem foco: a arte do titulo em cor ate o ponto onde a pessoa esta e
// sem cor no que falta; quanto da serie foi visto (por tempo), quanto falta,
// onde parou e a regua com um segmento por episodio.
#define CB_PR_REGUA_Y  930.0f
#define CB_PR_ROT_Y    878.0f
#define CB_PR_NUM_Y    640.0f
#define CB_PR_LEG_Y    760.0f
#define CB_PR_VAO      6.0f
#define CB_PR_VAO_TEMP 23.0f
#define CB_PR_MAX      400
typedef struct {
  int n, min[CB_PR_MAX], visto[CB_PR_MAX], temp[CB_PR_MAX], abs[CB_PR_MAX];
  int total, vistoMin, faltaEp, atual, atualPct;
} CbProg;
static void cbProgDados(CbProg *p) {
  int i, n = cat_n_episodios(idx), soma = 0, conhecidos = 0, media;
  memset(p, 0, sizeof *p);
  p->atual = -1;
  for (i = 0; i < n && p->n < CB_PR_MAX; i++) {
    const CatEp *e = cat_episodio(idx, i);
    if (!e || e->temporada <= 0) continue;   // especiais fora da conta
    p->abs[p->n] = i;
    p->temp[p->n] = e->temporada;
    p->min[p->n] = minutosDe(e->duracao);
    p->visto[p->n] = cbEpVisto(e);
    if (p->min[p->n] > 0) { soma += p->min[p->n]; conhecidos++; }
    if (p->atual < 0 && cbEpPct(e) > 0) { p->atual = p->n; p->atualPct = cbEpPct(e); }
    p->n++;
  }
  media = conhecidos ? soma / conhecidos : 45;
  for (i = 0; i < p->n; i++) {
    if (p->min[i] <= 0) p->min[i] = media;
    p->total += p->min[i];
    if (p->visto[i] && i != p->atual) p->vistoMin += p->min[i];
    else { p->faltaEp++; }
  }
  if (p->atual >= 0) p->vistoMin += p->min[p->atual] * p->atualPct / 100;
  if (p->atual < 0)   // sem ponto salvo: o proximo a ver
    for (i = 0; i < p->n; i++) if (!p->visto[i]) { p->atual = i; break; }
}
// x da regua onde a pessoa esta (o marcador e a divisa).
static float cbProgX(const CbProg *p, float *segX, float *segW) {
  float escala, x = 120.0f, mx = 1800.0f;
  int i, trocas = 0;
  // CB-04 (20/12): 6 entre episodios e 23 entre temporadas (T1 E9 acaba em 888,
  // T2 E1 comeca em 911, sob o rotulo "Temporada 2").
  for (i = 1; i < p->n; i++) trocas += p->temp[i] != p->temp[i - 1];
  escala = p->total > 0 ? (1680.0f - CB_PR_VAO * (float)(p->n - 1 - trocas) - CB_PR_VAO_TEMP * (float)trocas) /
                          (float)p->total : 0.0f;
  for (i = 0; i < p->n; i++) {
    if (i && p->temp[i] != p->temp[i - 1]) x += CB_PR_VAO_TEMP - CB_PR_VAO;
    segX[i] = x; segW[i] = (float)p->min[i] * escala;
    x += segW[i] + CB_PR_VAO;
  }
  if (p->atual >= 0) mx = segX[p->atual] + segW[p->atual] * (float)p->atualPct / 100.0f;
  return mx;
}
static void cbProgFundo(float divisa, float a) {
  const char *u = arteDe(idx);
  GLuint tex = u && !tex_falhou(u) ? tex_obter_hero(u) : 0;
  GfxRect arte = { -80.0f, -10.0f, 2000.0f, 1125.0f };
  if (!tex) return;
  gfx_recorte(divisa, 0, NV_TELA_W - divisa, NV_TELA_H);
  gfx_arte_cover_pb(arte, tex, tex_aspecto(u), 0.0f, 0, 1.0f, a);
  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, GFX_TOK_RGB(CB_S65), GFX_TOK_A(CB_S65) * a);
  gfx_sem_recorte();
  gfx_recorte(0, 0, divisa, NV_TELA_H);
  gfx_arte_cover_pb(arte, tex, tex_aspecto(u), 0.0f, 0, 0.0f, a);
  gfx_sem_recorte();
}
// Os numeros: visto a esquerda da divisa, o que falta a direita (serie e filme).
static void cbProgNumeros(float mx, int pct, int falta, const char *s1, const char *s2, float a) {
  {
    char num[16], h[16], m[16];
    float wJa, wFa, xJa, xFa, wl;
    // A unidade: 64 na serie (CB-04), 52 no filme (CF-02), na mesma base.
    TxtEstilo un = ehSerie() ? TXT_CB_64B : TXT_CB_52B;
    float yNum = CB_PR_NUM_Y - CB_TOPO(112.0f, 1.0f);
    float yUn = ehSerie() ? 679.0f - CB_TOPO(64.0f, 1.0f) : 691.0f - CB_TOPO(52.0f, 1.0f);
    snprintf(num, sizeof num, "%d", pct);
    wJa = cbTextoLarg(TXT_CB_112F, num) + 4.0f + cbTextoLarg(un, "%");
    wl = cbTextoLarg(TXT_CB_24M, s1);
    if (wl > wJa) wJa = wl;
    if (falta < 0) falta = 0;
    snprintf(h, sizeof h, "%d", falta / 60);
    snprintf(m, sizeof m, falta >= 60 ? "%02d" : "%d", falta % 60);
    wFa = (falta >= 60 ? cbTextoLarg(TXT_CB_112B, h) + 2.0f + cbTextoLarg(un, "h") + 2.0f : 0.0f) +
          cbTextoLarg(TXT_CB_112B, m) + (falta >= 60 ? 0.0f : 4.0f + cbTextoLarg(un, "min"));
    wl = cbTextoLarg(TXT_CB_24M, s2);
    if (wl > wFa) wFa = wl;
    xJa = mx - 36.0f;
    if (xJa - wJa < 652.0f) xJa = 652.0f + wJa;
    xFa = mx + 36.0f;
    if (xFa < xJa + 72.0f) xFa = xJa + 72.0f;
    if (xFa + wFa > 1800.0f) { float d = xFa + wFa - 1800.0f; xFa -= d; xJa -= d; }
    { float x = xJa - cbTextoLarg(un, "%");
      cbTexto(un, "%", NV_C_GLASS_FG_88, x, yUn, a);
      x -= 4.0f + cbTextoLarg(TXT_CB_112F, num);
      cbTexto(TXT_CB_112F, num, NV_C_GLASS_FG, x, yNum, a);
      cbTexto(TXT_CB_24M, s1, NV_C_GLASS_FG, xJa - cbTextoLarg(TXT_CB_24M, s1), CB_PR_LEG_Y, a); }
    { float x = xFa;
      if (falta >= 60) {
        x += cbTexto(TXT_CB_112B, h, NV_C_GLASS_FG, x, yNum, a) + 2.0f;
        x += cbTexto(un, "h", NV_C_GLASS_FG_88, x, yUn, a) + 2.0f;
        cbTexto(TXT_CB_112B, m, NV_C_GLASS_FG, x, yNum, a);
      } else {
        x += cbTexto(TXT_CB_112B, m, NV_C_GLASS_FG, x, yNum, a) + 4.0f;
        cbTexto(un, "min", NV_C_GLASS_FG_88, x, yUn, a);
      }
      cbTexto(TXT_CB_24M, s2, NV_C_GLASS_FG, xFa, CB_PR_LEG_Y, a); } }
}
static const CbDeg CB_V_PROG2 = { 7, { 0, .2f, .54f, .72f, .84f, .95f, 1 },
                                  { CB_S65, CB_S00, CB_S00, CB_S65, CB_S90, CB_SBG, CB_SBG } };
// Segundo veu das pranchas CB-02/CF-02: radial no canto de baixo a esquerda
// (centro 0,1; tamanho 1,15 x 1,2 do quadro), 90 > 65 > aberto. Escurece so
// atras do "Voce parou em"; o alto da metade em cor fica aceso.
static void cbProgVeuCanto(float a) { cbDegradeRadial(&CB_R_PROG, a); }
// Filme (CF-02 IiIUs): trilho unico do tempo do filme, sem segmentos. A
// esquerda "Voce parou em" com o ponto, a duracao e a hora de terminar.
static void cbProgFilme(float a) {
  const CatItem *ci = cat_item(idx);
  int total = filmeMinTotal(), resta, visto, pct;
  float mx, ar, ag, ab;
  char s1[96], s2[96], tmp[48];
  if (!ci || total <= 0 || ci->progresso <= 0) return;
  pct = ci->progresso > 100 ? 100 : ci->progresso;
  resta = ci->restanteMin > 0 ? ci->restanteMin : (total * (100 - pct) + 99) / 100;
  if (resta > total) resta = total;
  visto = total - resta;
  pct = (visto * 100 + total / 2) / total;
  mx = 120.0f + 1680.0f * (float)visto / (float)total;
  ajustes_acento(&ar, &ag, &ab);
  cbProgFundo(mx, a);
  cbDegrade(&CB_V_PROG2, 0, a);
  cbProgVeuCanto(a);
  { float pos[3] = { 0.0f, 0.3f, 1.0f };
    unsigned cor[3] = { cbAlfa(NV_C_GLASS_FG_32, a), cbAlfa(NV_C_GLASS_FG, a), cbAlfa(NV_C_GLASS_FG, a) };
    gfx_degrade((GfxRect){ mx - 2.0f, 132.0f, 4.0f, 802.0f }, 0.0f, 0, 3, pos, cor); }
  cbProgNumeros(mx, pct, resta, i18n("do filme assistido"), i18n("para terminar"), a);
  // Onde parou.
  cbTexto(TXT_CB_22B, i18n("Você parou em"), NV_C_GLASS_FG_88, 120.0f, 665.0f, a);
  duracaoEspacada(visto, tmp, sizeof tmp);
  { txt_cabe_bruta(TXT_CB_52B, tmp, GFX_TOK_BYTES(NV_C_GLASS_FG), 120.0f, 702.0f - CB_TOPO(52.0f, 1.05f), 560.0f, 0.6f, a); }
  { char dur[48], h[16], fim[64];
    time_t t2 = time(NULL) + (time_t)resta * 60;
    struct tm lf;
    float x = 158.0f;
    localtime_r(&t2, &lf);
    hora_tela(h, sizeof h, &lf);
    duracaoEspacada(total, dur, sizeof dur);
    snprintf(s1, sizeof s1, i18n("de %s"), dur);
    snprintf(fim, sizeof fim, i18n("termina \xc3\xa0s %s"), h);
    cbIcone("aj_clock", 120.0f, 775.0f, 30.0f, NV_C_GLASS_FG, a);
    x += cbTexto(TXT_CB_22B, s1, NV_C_GLASS_FG, x, 777.0f, a);
    x += cbSep(TXT_CB_22B, x, 777.0f, a);
    cbTexto(TXT_CB_22B, fim, NV_C_GLASS_FG, x, 777.0f, a); }
  // A regua: assistido e duracao total.
  duracaoEspacada(visto, tmp, sizeof tmp);
  snprintf(s2, sizeof s2, i18n("%s assistidos"), tmp);
  cbTexto(TXT_CB_22B, s2, NV_C_GLASS_FG, 120.0f, CB_PR_ROT_Y, a);
  { char dur[32];
    float x;
    cbDuracao(total, dur, sizeof dur);
    x = 1800.0f - cbTextoLarg(TXT_CB_22M, dur) - 36.0f;
    cbIcone("aj_clock", x, CB_PR_ROT_Y + 1.0f, 28.0f, NV_C_GLASS_FG_66, a);
    cbTexto(TXT_CB_22M, dur, NV_C_GLASS_FG_88, x + 36.0f, CB_PR_ROT_Y, a);
    x -= 41.0f;   // o separador " · " ocupa o vao
    { float w = cbTextoLarg(TXT_CB_22M, i18n("Duração total"));
      cbTexto(TXT_CB_22M, i18n("Duração total"), NV_C_GLASS_FG_88, x - w, CB_PR_ROT_Y, a);
      cbSep(TXT_CB_22M, x, CB_PR_ROT_Y, a); } }
  { GfxRect tr = { 120.0f, CB_PR_REGUA_Y, 1680.0f, 8.0f }, fe = tr;
    gfx_cor(tr, 0.5f, GFX_TOK_RGB(NV_C_EO_PROGRESS_TRACK), GFX_TOK_A(NV_C_EO_PROGRESS_TRACK) * a);
    fe.w = mx - 120.0f;
    if (fe.w > 0.5f) gfx_cor(fe, 0.5f, ar, ag, ab, a);
    { GfxRect mk = { mx - 12.0f, CB_PR_REGUA_Y - 8.0f, 24.0f, 24.0f };
      gfx_sombra_caixa(mk, 12.0f, 0.0f, 4.0f, 12.0f, cbAlfa(NV_C_FLOW00_SHADOW, a));
      gfx_cor(mk, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), a); } }
}
static void cbProgresso(float a) {
  static CbProg p;
  static float segX[CB_PR_MAX], segW[CB_PR_MAX];
  float mx, ar, ag, ab;
  int i;
  char s1[64], s2[96];
  if (!ehSerie()) { cbProgFilme(a); return; }
  cbProgDados(&p);
  if (p.n < 1) return;
  mx = cbProgX(&p, segX, segW);
  ajustes_acento(&ar, &ag, &ab);
  cbProgFundo(mx, a);
  cbDegrade(&CB_V_PROG2, 0, a);
  cbProgVeuCanto(a);
  // Divisa "voce esta aqui".
  { float pos[3] = { 0.0f, 0.3f, 1.0f };
    unsigned cor[3] = { cbAlfa(NV_C_GLASS_FG_32, a), cbAlfa(NV_C_GLASS_FG, a), cbAlfa(NV_C_GLASS_FG, a) };
    gfx_degrade((GfxRect){ mx - 2.0f, 132.0f, 4.0f, 802.0f }, 0.0f, 0, 3, pos, cor); }
  // Os numeros: visto a esquerda da divisa, o que falta a direita.
  { int pct = p.total > 0 ? (p.vistoMin * 100 + p.total / 2) / p.total : 0;
    snprintf(s1, sizeof s1, "%s", i18n("da série assistida"));
    snprintf(s2, sizeof s2, p.faltaEp == 1 ? i18n("para terminar   ·   %d episódio") : i18n("para terminar   ·   %d episódios"),
             p.faltaEp);
    cbProgNumeros(mx, pct, p.total - p.vistoMin, s1, s2, a); }
  // Onde parou.
  if (p.atual >= 0) {
    const CatEp *e = cat_episodio(idx, p.abs[p.atual]);
    if (e) {
      int min = p.min[p.atual];
      snprintf(s1, sizeof s1, i18n("Temporada %d   ·   Episódio %d"), e->temporada, e->episodio);
      cbTexto(TXT_CB_22B, s1, NV_C_GLASS_FG_88, 120.0f, 665.0f, a);
      { txt_cabe_bruta(TXT_CB_52B, e->nome, GFX_TOK_BYTES(NV_C_GLASS_FG), 120.0f, 702.0f - CB_TOPO(52.0f, 1.05f), 492.0f, 0.6f, a); }
      if (p.atualPct > 0) {
        int ss = min * 60 * p.atualPct / 100, resta = (min * (100 - p.atualPct) + 99) / 100;
        char pt[16];
        if (ss >= 3600) snprintf(pt, sizeof pt, "%d:%02d:%02d", ss / 3600, ss / 60 % 60, ss % 60);
        else snprintf(pt, sizeof pt, "%d:%02d", ss / 60, ss % 60);
        snprintf(s2, sizeof s2, i18n("Parou em %s   ·   %d min restantes"), pt, resta);
      } else cbDuracao(min, s2, sizeof s2);
      cbIcone("aj_clock", 120.0f, 775.0f, 30.0f, NV_C_GLASS_FG, a);
      cbTexto(TXT_CB_22B, s2, NV_C_GLASS_FG, 158.0f, 777.0f, a);
    }
  }
  // A regua: um segmento por episodio, largura pela duracao.
  { float fimRot = 0.0f, xTot;
    char tot[48], dur[32];
    snprintf(tot, sizeof tot, p.n == 1 ? i18n("%d episódio") : i18n("%d episódios"), p.n);
    cbDuracao(p.total, dur, sizeof dur);
    xTot = 1800.0f - cbTextoLarg(TXT_CB_22M, dur) - 36.0f - 41.0f - cbTextoLarg(TXT_CB_22M, tot);
    { float x = xTot;
      x += cbTexto(TXT_CB_22M, tot, NV_C_GLASS_FG_88, x, CB_PR_ROT_Y, a);
      x += cbSep(TXT_CB_22M, x, CB_PR_ROT_Y, a);
      cbIcone("aj_clock", x, CB_PR_ROT_Y + 1.0f, 28.0f, NV_C_GLASS_FG_66, a);
      cbTexto(TXT_CB_22M, dur, NV_C_GLASS_FG_88, x + 36.0f, CB_PR_ROT_Y, a); }
    for (i = 0; i < p.n; i++) {
      GfxRect sg = { segX[i], CB_PR_REGUA_Y, segW[i], 8.0f };
      if (i == 0 || p.temp[i] != p.temp[i - 1]) {
        int j, completa = 1;
        char nome[48];
        for (j = i; j < p.n && p.temp[j] == p.temp[i]; j++) if (!p.visto[j] || j == p.atual) completa = 0;
        snprintf(nome, sizeof nome, i18n("Temporada %d"), p.temp[i]);
        { float w = cbTextoLarg(TXT_CB_22B, nome) + (completa ? 34.0f : 0.0f);
          if (segX[i] >= fimRot + 24.0f && segX[i] + w < xTot - 24.0f) {
            cbTexto(TXT_CB_22B, nome, NV_C_GLASS_FG, segX[i], CB_PR_ROT_Y, a);
            if (completa) cbIcone("aj_check", segX[i] + w - 26.0f, CB_PR_ROT_Y + 2.0f, 26.0f, NV_C_GLASS_FG_88, a);
            fimRot = segX[i] + w;
          } }
      }
      if (i == p.atual) {
        sg.y -= 2.0f; sg.h = 12.0f;
        gfx_cor(sg, 0.5f, GFX_TOK_RGB(NV_C_EO_PROGRESS_TRACK), GFX_TOK_A(NV_C_EO_PROGRESS_TRACK) * a);
        sg.w = segW[i] * (float)p.atualPct / 100.0f;
        if (sg.w > 0.5f) gfx_cor(sg, 0.5f, ar, ag, ab, a);
      } else if (p.visto[i]) gfx_cor(sg, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), a);
      else gfx_cor(sg, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG_32), GFX_TOK_A(NV_C_GLASS_FG_32) * a);
    }
    { GfxRect mk = { mx - 12.0f, CB_PR_REGUA_Y - 8.0f, 24.0f, 24.0f };
      gfx_sombra_caixa(mk, 12.0f, 0.0f, 4.0f, 12.0f, cbAlfa(NV_C_FLOW00_SHADOW, a));
      gfx_cor(mk, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), a); } }
}

// ---- Avaliacoes (CB-05 ylIQ8) -----------------------------------------------
// A reacao ao episodio (ou ao filme): quatro circulos de vidro, o focado abre
// em capsula com o rotulo. A direita, a media das fontes escolhidas, as
// fontes com a marca e a barra espelhada critica x publico. O que a reacao
// grava e o mesmo da fileira de notas da pagina (reacao_nota_definir; o sino
// liga o lembrete do titulo).
static void rolagemChaveReacao(char chave[96], const CatItem *ci, const CatEp *ep);
static const char *const CB_REA_ICO[DETHERO_NOTA_N] = { "aj_heart", "aj_thumbs-up", "aj_thumbs-down", "aj_bell" };
static const char *const CB_REA_ROT[DETHERO_NOTA_N] = { "Amei", "Gostei", "Não é pra mim", "Lembrar depois" };
static int   cbReaFoco = -1;
static float cbReaW[DETHERO_NOTA_N], cbReaRot[DETHERO_NOTA_N];
static void cbReaChave(char chave[96]) {
  const CatItem *ci = cat_item(idx);
  chave[0] = 0;
  if (!ci || !ci->imdb[0]) return;
  if (ehSerie()) { cbEpSincronizar(); rolagemChaveReacao(chave, ci, cbEp(cbEpCol)); }
  else idbase_copiar(ci->imdb, chave, 96);
}
static void cbReaGarantir(void) {
  if (cbReaFoco < 0) {
    char chave[96];
    cbReaChave(chave);
    cbReaFoco = chave[0] ? dethero_nota_item(reacao_nota(chave)) : DETHERO_NOTA_AMEI;
  }
}
static int cbReaTecla(SDL_Keycode k, int ok) {
  cbReaGarantir();
  if (k == SDLK_LEFT && cbReaFoco > 0) { cbReaFoco--; return 1; }
  if (k == SDLK_RIGHT && cbReaFoco < DETHERO_NOTA_N - 1) { cbReaFoco++; return 1; }
  if (ok == 2) {   // na soltura do OK, como a fileira de notas
    char chave[96];
    cbReaChave(chave);
    if (!chave[0]) return 1;
    if (cbReaFoco == DETHERO_NOTA_SINO) {
      char id[64];
      idbase_copiar(chave, id, sizeof id);
      agenda_alternar_lembrete(id);
    } else reacao_nota_definir(chave, dethero_nota_valor(cbReaFoco));
    return 1;
  }
  return ok ? 1 : 0;
}
static float cbFontesMedia(int *n, int *critica, int *publico) {
  static const int F[] = { EX_IMDB, EX_TOMATOES, EX_METACRITIC, EX_AUDIENCE, EX_TMDB };
  int i, soma = 0, q = 0, cs = 0, cq = 0, ps = 0, pq = 0;
  for (i = 0; i < 5; i++) {
    int v = extras_nota(F[i]);
    if (v <= 0) continue;
    v = extras_fonte_percentual(F[i]) ? v / 10 : v;   // 0..100
    soma += v; q++;
    if (F[i] == EX_TOMATOES || F[i] == EX_METACRITIC) { cs += v; cq++; } else { ps += v; pq++; }
  }
  *n = q;
  *critica = cq ? (cs + cq / 2) / cq : 0;
  *publico = pq ? (ps + pq / 2) / pq : 0;
  return q ? (float)soma / (float)q : 0.0f;
}
// M-03 (w1BqHx): entrada da secao. Fontes uma a uma ($motion-stagger-lg-ms),
// a media conta de 0 ate o valor (700-1600 ms, anim_saida), critica, publico
// e barras crescem com anim_mola2 de 1500 ms em diante. Reduzido: so
// opacidade, sem contador.
static float cbAvBarra, cbAvBarraV;
#define CB_REA_K 16.0f   // a capsula muda de largura: mais macia que a mola do foco
static void cbAvaliacoes(float a, float t) {
  static const int F[] = { EX_IMDB, EX_TOMATOES, EX_METACRITIC, EX_AUDIENCE, EX_TMDB };
  const CatItem *ci = cat_item(idx);
  char chave[96], lin[96], est[96];
  // CB-05 (serie): bolinhas de 72 a 812, rotulo 24. CF-03 (filme): a focada tem
  // 64 com o rotulo 22 e icone 28, e o bloco sobe.
  int serie = ehSerie();
  float x = 120.0f, y = serie ? 687.0f : 683.0f, yRea = serie ? 812.0f : 805.0f;
  TxtEstilo estR = serie ? TXT_CB_24B : TXT_CB_22B;
  int nota, i;
  if (!ci) return;
  cbReaGarantir();
  cbReaChave(chave);
  nota = chave[0] ? reacao_nota(chave) : 0;
  // Contexto: "Temporada 2 · Episodio 4 · TMDB 8,1 · voce ainda nao avaliou".
  if (ehSerie()) {
    const CatEp *e = cbEp(cbEpCol);
    if (e) {
      snprintf(lin, sizeof lin, i18n("Temporada %d   ·   Episódio %d"), e->temporada, e->episodio);
      x += cbTexto(TXT_CB_22B, lin, NV_C_GLASS_FG_88, x, y, a);
      if (e->nota > 0) {
        char nt[16];
        badge_nota_texto(nt, sizeof nt, e->nota);
        x += cbSep(TXT_CB_22B, x, y, a);
        x += cbSeloTmdb(x, y - 4.0f, 34.0f, a) + 10.0f;
        x += cbTexto(TXT_CB_22B, nt, NV_C_GLASS_FG, x, y, a);
      }
      x += cbSep(TXT_CB_22B, x, y, a);
    }
  }
  // Abrindo a linha (filme, sem nota de episodio: CF-03) o estado vai em maiuscula.
  if (nota > 0) snprintf(est, sizeof est, i18n(x <= 120.5f ? "Sua reação: %s" : "sua reação: %s"), i18n(CB_REA_ROT[dethero_nota_item(nota)]));
  else snprintf(est, sizeof est, "%s", i18n(x <= 120.5f ? "Você ainda não avaliou" : "você ainda não avaliou"));
  { static CbTxt v; cbTextoVivo(&v, TXT_CB_22B, est, NV_C_GLASS_FG_88, x, y, 0.0f, 0, a); }
  cbTexto(TXT_CB_52B, i18n("O que você achou?"), NV_C_GLASS_FG, 120.0f, (serie ? 727.0f : 720.0f) - CB_TOPO(52.0f, 1.05f), a);
  // Reacoes: o focado abre (largura primeiro, rotulo depois: anim_expande).
  x = 120.0f;
  for (i = 0; i < DETHERO_NOTA_N; i++) {
    const char *rot = i18n(CB_REA_ROT[i]);
    float bE = serie ? 24.0f : 26.0f, bI = serie ? 32.0f : 28.0f;
    float aberta = bE + bI + 12.0f + cbTextoLarg(estR, rot) + 32.0f, w, h, k, ic, mk;
    int marcado = i == DETHERO_NOTA_SINO ? agenda_lembrete(ci->imdb) : nota > 0 && dethero_nota_item(nota) == i;
    GfxRect r;
    // Largura, cor e rotulo num movimento so: um fecha na medida em que o outro abre.
    k = cbReaW[i] = foco_vivo_k(cbReaW, i, i == cbReaFoco, CB_REA_K);
    cbReaRot[i] = anim_clamp(k * 2.0f - 1.0f, 0.0f, 1.0f);
    w = anim_mistura(72.0f, aberta, k);
    h = serie ? 72.0f : anim_mistura(72.0f, 64.0f, k);
    ic = anim_mistura(32.0f, bI, k);
    r = (GfxRect){ x, yRea + (72.0f - h) * 0.5f, w, h };
    cbCapsulaF(r, k, a);
    mk = foco_vivo(cbReaRot, i, marcado);
    if (mk > 0.0f) gfx_anel(r, 0.5f, 2.0f, GFX_TOK_RGB(NV_C_GLASS_FG_88), a * mk);
    cbIcone(CB_REA_ICO[i], x + anim_mistura(20.0f, bE, k), yRea + 36.0f - ic * 0.5f, ic,
            tintaviva(NV_C_GLASS_FG_88, NV_C_GLASS_FG, k), a);
    if (cbReaRot[i] > 0.01f) {
      gfx_recorte(r.x, r.y, r.w, r.h);
      cbTexto(estR, rot, cbTinta(1.0f), x + bE + bI + 12.0f, yRea + (serie ? 22.0f : 23.0f), a * cbReaRot[i]);
      gfx_sem_recorte();
    }
    x += w + 16.0f;
  }
  // Notas da serie (ou do filme): media, fontes, critica x publico.
  { int n = 0, cr = 0, pu = 0;
    float med = cbFontesMedia(&n, &cr, &pu), xr = 1800.0f;
    char m[16];
    float red = anim_politica_reduzida ? anim_clamp(t * 1000.0f / NV_MOTION_FADE_REDUCED_MS, 0.0f, 1.0f) : -1.0f;
    float conta = red >= 0.0f ? 1.0f : anim_saida(anim_clamp((t - 0.7f) / 0.9f, 0.0f, 1.0f));
    float aMed = red >= 0.0f ? red : anim_clamp((t - 0.7f) / 0.2f, 0.0f, 1.0f);
    int nf = 0;
    if (red >= 0.0f) cbAvBarra = 1.0f;
    else if (t < 1.5f) cbAvBarra = cbAvBarraV = 0.0f;
    else cbAvBarra = anim_mola2(&cbAvBarraV, cbAvBarra, 1.0f, cbDt, NV_MOTION_GLIDE_W);
    if (n > 0) {
      snprintf(m, sizeof m, "%d", (int)(med * conta + 0.5f));
      cbTexto(TXT_CB_112B, m, NV_C_GLASS_FG, 1800.0f - cbTextoLarg(TXT_CB_112B, m), 586.0f - CB_TOPO(112.0f, 1.0f), a * aMed);
      snprintf(lin, sizeof lin, ehSerie() ? (n == 1 ? i18n("média da série em %d fonte") : i18n("média da série em %d fontes"))
                                         : (n == 1 ? i18n("média do filme em %d fonte") : i18n("média do filme em %d fontes")), n);
      cbTexto(TXT_CB_24M, lin, NV_C_GLASS_FG, 1800.0f - cbTextoLarg(TXT_CB_24M, lin), 706.0f, a * aMed);
      // Fontes, da direita para a esquerda: marca (altura 48) + nota 40/700.
      for (i = 4; i >= 0; i--) {
        int v = extras_nota(F[i]);
        const char *arq = extras_caminho_marca(F[i]);
        char tx[16];
        GLuint tex;
        float wv, wm = 0.0f, af;
        if (v <= 0) continue;
        af = a * (red >= 0.0f ? red : anim_atraso(t, nf, NV_MOTION_STAGGER_LG_MS, 400.0f));
        nf++;
        // Como a prancha: IMDb e TMDB em 0-10 com virgula, Metacritic em
        // 0-100 sem %, Rotten Tomatoes (critica e publico) em %.
        if (F[i] == EX_METACRITIC) snprintf(tx, sizeof tx, "%d", extras_fonte_percentual(F[i]) ? v / 10 : v);
        else if (F[i] == EX_TMDB && extras_fonte_percentual(F[i])) badge_nota_texto(tx, sizeof tx, v / 10);
        else if (extras_fonte_percentual(F[i])) snprintf(tx, sizeof tx, "%d%%", v / 10);
        else badge_nota_texto(tx, sizeof tx, v);
        wv = cbTextoLarg(serie ? TXT_CB_32B : TXT_CB_24X, tx);
        xr -= wv;
        cbTexto(serie ? TXT_CB_32B : TXT_CB_24X, tx, NV_C_GLASS_FG, xr, serie ? 766.0f : 771.0f, af);
        tex = arq && arq[0] && !tex_falhou(arq) ? tex_obter(arq) : 0;
        if (tex) {
          float asp = tex_aspecto(arq), h = 48.0f;
          wm = h * asp;
          if (wm > 100.0f) { wm = 100.0f; h = wm / asp; }
          xr -= 12.0f + wm;
          gfx_tex_aspect_atual = 0.0f;
          gfx_rect((GfxRect){ xr, 761.0f + (48.0f - h) * 0.5f, wm, h }, tex, GFX_ARTE, 0, 0, 0, 0.0f, 1, 1, 1, af);
        }
        xr -= 36.0f;
      }
      // Critica x publico: barras espelhadas a partir do centro.
      if (cr > 0 || pu > 0) {
        char cv[8], pv[8];
        // CB-05: o grupo fecha em 1800 pela direita; barras de 408 (2 px por
        // ponto) sobre os trilhos, com o risco do centro. 16 entre os tres blocos.
        float yb = 841.0f, ab = a * anim_clamp(cbAvBarra * 1.4f, 0.0f, 1.0f), kb = anim_clamp(cbAvBarra, 0.0f, 1.2f);
        float a = ab;   // critica, publico e barras entram juntos
        const char *rc = i18n("Crítica"), *rp = i18n("Público");
        float wpv, wrp = cbTextoLarg(TXT_CB_22M, rp), xx, cx0;
        snprintf(cv, sizeof cv, "%d", cr); snprintf(pv, sizeof pv, "%d", pu);
        wpv = cbTextoLarg(TXT_CB_24X, pv);
        xx = 1800.0f - 32.0f;
        cbIcone("aj_users", xx, 829.0f, 32.0f, NV_C_GLASS_FG_88, a);
        xx -= 10.0f + wrp;
        cbTexto(TXT_CB_22M, rp, NV_C_GLASS_FG_88, xx, 832.0f, a);
        xx -= 10.0f + wpv;
        cbTexto(TXT_CB_24X, pv, NV_C_GLASS_FG, xx, 831.0f, a);
        cx0 = xx - 16.0f - 408.0f;
        for (i = 0; i < 2; i++) gfx_cor((GfxRect){ cx0 + 208.0f * (float)i, yb, 200.0f, 8.0f }, 0.5f, GFX_TOK_RGB(NV_C_EO_PROGRESS_TRACK), GFX_TOK_A(NV_C_EO_PROGRESS_TRACK) * a);
        if (cr > 0) gfx_cor((GfxRect){ cx0 + 200.0f - 2.0f * (float)cr * kb, yb, 2.0f * (float)cr * kb, 8.0f }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), a);
        if (pu > 0) gfx_cor((GfxRect){ cx0 + 208.0f, yb, 2.0f * (float)pu * kb, 8.0f }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), a);
        gfx_cor((GfxRect){ cx0 + 202.0f, 833.0f, 4.0f, 24.0f }, 2.0f / 24.0f, GFX_TOK_RGB(NV_C_GLASS_FG_62), GFX_TOK_A(NV_C_GLASS_FG_62) * a);
        xx = cx0 - 16.0f - cbTextoLarg(TXT_CB_24X, cv);
        cbTexto(TXT_CB_24X, cv, NV_C_GLASS_FG, xx, 831.0f, a);
        xx -= 10.0f + cbTextoLarg(TXT_CB_22M, rc);
        cbTexto(TXT_CB_22M, rc, NV_C_GLASS_FG_88, xx, 832.0f, a);
        cbIcone("aj_newspaper", xx - 42.0f, 829.0f, 32.0f, NV_C_GLASS_FG_88, a);
      }
    } }
}

// ---- Sobre (CB-06 pjEYS) ----------------------------------------------------
// Coluna de leitura: generos, a sinopse inteira, rede e classificacao, e a
// equipe (criacao, direcao, musica, exibicao). Sem foco proprio: e leitura.
// O app nao tem a frase da serie (tagline do TMDB): sem ela, a sinopse sobe.
// "5 de out. de 2017": a data curta do Cinema B (CF-04, CF-19).
static void cbDataCurta(const char *iso, char *dst, size_t n) {
  static const char *const MES[12] = { "jan.", "fev.", "mar.", "abr.", "maio", "jun.",
                                       "jul.", "ago.", "set.", "out.", "nov.", "dez." };
  int ano = 0, mes = 0, dia = 0;
  dst[0] = 0;
  if (!iso || sscanf(iso, "%d-%d-%d", &ano, &mes, &dia) < 1 || ano <= 0) return;
  if (mes >= 1 && mes <= 12 && dia >= 1) {
    // A abreviatura e do portugues. Nas outras linguas vai o dia e o mes por
    // extenso, que a tabela ja traduz, e o ano: "4 October 2017".
    static const char *const EXT[12] = { "janeiro", "fevereiro", "março", "abril", "maio", "junho", "julho",
                                         "agosto", "setembro", "outubro", "novembro", "dezembro" };
    if (!strcmp(i18n("janeiro"), "janeiro")) snprintf(dst, n, "%d de %s de %d", dia, MES[mes - 1], ano);
    else snprintf(dst, n, "%d %s %d", dia, i18n(EXT[mes - 1]), ano);
  } else snprintf(dst, n, "%d", ano);
}
// A serifa da fala (Newsreader) so tem latim: fala com outra escrita sai na sans.
static int cbCiLatina(const char *s) {
  const unsigned char *p = (const unsigned char *)s;
  while (*p) {
    unsigned c;
    if (*p < 0x80) { p++; continue; }
    if ((*p & 0xE0) == 0xC0 && p[1]) { c = (unsigned)(*p & 0x1F) << 6 | (p[1] & 0x3F); p += 2; }
    else if ((*p & 0xF0) == 0xE0 && p[1] && p[2]) { c = (unsigned)(*p & 0x0F) << 12 | (unsigned)(p[1] & 0x3F) << 6 | (p[2] & 0x3F); p += 3; }
    else return 0;
    if (!(c < 0x250 || (c >= 0x300 && c < 0x370) || (c >= 0x1E00 && c < 0x1F00) || (c >= 0x2010 && c <= 0x203A))) return 0;
  }
  return 1;
}
// Texto com o espacamento da prancha: txt_tracking desenha letra a letra, entao
// a largura e a soma das letras mais o espaco entre elas, sem rasterizar.
static float cbTrkLarg(TxtEstilo est, const char *s, float trk) {
  const unsigned char *p = (const unsigned char *)s;
  int n = 0;
  for (; *p; p++) if ((*p & 0xC0) != 0x80) n++;
  return n ? txt_glifos_largura(est, s) + trk * (float)(n - 1) : 0.0f;
}
// As linhas de `t` em `larg` com `trk`, quebradas uma vez por texto (quatro
// guardados: na troca o que sai e o que entra convivem). 0 = escrita sem
// latim ou texto que nao cabe em `max` linhas: o bloco comum resolve.
// `corta`: o que passa de `max` linhas sai com reticencias, em vez de 0.
#define CB_TRK_LIN 6
static int cbTrkQuebraC(TxtEstilo est, const char *t, float larg, float trk, int max, const char **lin, int corta) {
  static struct { char de[900], txt[904]; int est, n, max, corta; float larg, trk; short em[CB_TRK_LIN]; } mem[4];
  static int vez;
  int k, m;
  if (max > CB_TRK_LIN) max = CB_TRK_LIN;
  if (strlen(t) >= sizeof mem[0].de) return 0;
  for (m = 0; m < 4; m++)
    if (mem[m].est == (int)est && mem[m].max == max && mem[m].larg == larg && mem[m].trk == trk &&
        mem[m].corta == corta && !strcmp(mem[m].de, t)) break;
  if (m == 4) {
    char *p, *ini, *ult = NULL;
    m = vez; vez = (vez + 1) % 4;
    snprintf(mem[m].de, sizeof mem[m].de, "%s", t);
    snprintf(mem[m].txt, sizeof mem[m].txt, "%s", t);
    mem[m].est = (int)est; mem[m].max = max; mem[m].larg = larg; mem[m].trk = trk; mem[m].corta = corta; mem[m].em[0] = 0;
    mem[m].n = cbCiLatina(t) ? 1 : 0;
    for (ini = p = mem[m].txt; mem[m].n; p++) {
      char c = *p;
      if (c != ' ' && c) continue;
      *p = 0;
      if (cbTrkLarg(est, ini, trk) > larg) {
        if (ult && corta && mem[m].n >= max) {
          for (;;) {   // a ultima linha perde palavras ate caber com o "…"
            strcpy(ult, "\xe2\x80\xa6");
            if (cbTrkLarg(est, ini, trk) <= larg) break;
            do ult--; while (ult > ini && *ult != ' ');
            if (ult <= ini) break;
          }
          break;
        }
        if (!ult || mem[m].n >= max) { mem[m].n = 0; break; }
        *ult = 0; ini = ult + 1; ult = NULL;
        mem[m].em[mem[m].n++] = (short)(ini - mem[m].txt);
        if (cbTrkLarg(est, ini, trk) > larg) { mem[m].n = 0; break; }
      }
      if (!c) break;
      *p = ' '; ult = p;
    }
  }
  for (k = 0; k < mem[m].n; k++) lin[k] = mem[m].txt + mem[m].em[k];
  return mem[m].n;
}
static int cbTrkQuebra(TxtEstilo est, const char *t, float larg, float trk, int max, const char **lin) {
  return cbTrkQuebraC(est, t, larg, trk, max, lin, 0);
}
// O bloco inteiro: as linhas com `trk`, ou o bloco comum quando nao da.
static float cbTrkBlocoC(TxtEstilo est, const char *t, unsigned cor, float x, float y, float larg, float lh,
                         float trk, float a, int max, int corta) {
  const char *l[CB_TRK_LIN];
  int k, n = cbTrkQuebraC(est, t, larg, trk, max, l, corta);
  if (!n) return txt_bloco_corta_bruto(est, t, GFX_TOK_BYTES(cor), x, y, larg, lh, a * GFX_TOK_A(cor), max);
  for (k = 0; k < n && a > 0.002f; k++)
    txt_tracking(est, l[k], GFX_TOK_BYTES(cor), x, y + (float)k * lh, a * GFX_TOK_A(cor), trk);
  return (float)n * lh;
}
static float cbTrkBloco(TxtEstilo est, const char *t, unsigned cor, float x, float y, float larg, float lh,
                        float trk, float a, int max) {
  return cbTrkBlocoC(est, t, cor, x, y, larg, lh, trk, a, max, 0);
}

static void cbSobreLinha(const char *ico, const char *rot, const char *val, float *y, float a) {
  TxtLinha l;
  cbIcone(ico, 120.0f, *y + 2.0f, 32.0f, NV_C_GLASS_FG_62, a);
  cbTexto(TXT_CB_24M, i18n(rot), NV_C_GLASS_FG_62, 168.0f, *y + 2.0f, a);
  l = txt_linha_corta_bruta(TXT_CB_24B, val, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 816.0f);
  txt_desenhar_alpha(l, 324.0f, *y + 2.0f, a);
  *y += 46.0f;
}
// Filme (CF-04): Direcao, Roteiro, Musica e Estreia com a duracao e a
// classificacao no selo de contorno.
static void cbSobreFilme(const CatItem *ci, float y, const char *musAlbum, float a) {
  const char *mus = extras_ficha_musica()[0] ? extras_ficha_musica() : musAlbum;
  char dt[48], dur[32];
  if (ci->direcao[0]) cbSobreLinha("aj_clapperboard", "Direção", ci->direcao, &y, a);
  if (extras_ficha_roteiro()[0]) cbSobreLinha("aj_pencil", "Roteiro", extras_ficha_roteiro(), &y, a);
  if (mus && mus[0]) cbSobreLinha("aj_music", "Música", mus, &y, a);
  cbDataCurta(extras_ficha_lancamento(), dt, sizeof dt);
  if (!dt[0] && strlen(ci->meta) >= 4 && strspn(ci->meta, "0123456789") == 4) snprintf(dt, sizeof dt, "%.4s", ci->meta);
  dur[0] = 0;
  if (filmeMinTotal() > 0) duracaoEspacada(filmeMinTotal(), dur, sizeof dur);
  if (dt[0] || dur[0]) {
    const char *cl = extras_ficha_classificacao()[0] ? extras_ficha_classificacao() : ci->classificacao;
    float x = 324.0f;
    // CF-04: a linha tem 48 (o selo de 44 em y+2); icone e textos centrados nela.
    cbIcone("aj_calendar", 120.0f, y + 8.0f, 32.0f, NV_C_GLASS_FG_62, a);
    cbTexto(TXT_CB_24M, i18n("Estreia"), NV_C_GLASS_FG_62, 168.0f, y + 10.0f, a);
    if (dt[0]) x += cbTexto(TXT_CB_24B, dt, NV_C_GLASS_FG, x, y + 10.0f, a);
    if (dt[0] && dur[0]) x += cbSep(TXT_CB_24B, x, y + 10.0f, a);
    if (dur[0]) x += cbTexto(TXT_CB_24B, dur, NV_C_GLASS_FG, x, y + 10.0f, a);
    if (cl && cl[0]) {
      float w = cbTextoLarg(TXT_CB_22X, cl) + 17.0f;
      GfxRect b = { x + 16.0f, y + 2.0f, w < 44.0f ? 44.0f : w, 44.0f };
      gfx_anel(b, (float)NV_R_BADGE / b.h, 2.0f, GFX_TOK_RGB(NV_C_GLASS_FG_88), a);
      cbTexto(TXT_CB_22X, cl, NV_C_GLASS_FG, b.x + (b.w - cbTextoLarg(TXT_CB_22X, cl)) * 0.5f, y + 8.0f, a);
    }
    y += 48.0f;
  }
  cbPeY[CB_SOBRE] = y;
}
static void cbSobre(float a) {
  const CatItem *ci = cat_item(idx);
  char gen[200], criador[192] = "", periodo[24] = "";
  const char *sin = sinopseDe(idx);
  float y = ehSerie() ? 167.0f : 210.0f, larg = ehSerie() ? 820.0f : 1162.0f;
  const char *frase = extras_ficha_frase();
  static MusAlbum mus;
  if (!ci) return;
  { const char *g = generoDe(idx), *p = g ? strstr(g, "\xc2\xb7") : NULL, *ini = g ? g : "";
    if (p) {
      size_t n = (size_t)(p - ini);
      while (n && ini[n - 1] == ' ') n--;
      if ((n == strlen("Programa de TV") && !strncmp(ini, "Programa de TV", n)) ||
          (n == strlen("Filme") && !strncmp(ini, "Filme", n)) ||
          (n == strlen(i18n("Programa de TV")) && !strncmp(ini, i18n("Programa de TV"), n)) ||
          (n == strlen(i18n("Filme")) && !strncmp(ini, i18n("Filme"), n)))
        ini = p + 2;
      while (*ini == ' ') ini++;
    }
    // CB-06/CF-04: "Drama   ·   Mistério" (tres espacos de cada lado do ponto).
    { size_t o = 0;
      while (*ini && o + 8 < sizeof gen) {
        if (!strncmp(ini, " \xc2\xb7 ", 4)) { memcpy(gen + o, "   \xc2\xb7   ", 8); o += 8; ini += 4; }
        else gen[o++] = *ini++;
      }
      gen[o] = 0; } }
  if (gen[0]) { cbTexto(TXT_CB_24B, gen, NV_C_GLASS_FG_88, 120.0f, y, a); y += 41.0f; }   // CB-06 (20/12)
  // A frase do titulo (tagline do TMDB): 52 na serie (CB-06); no filme
  // (CF-04, 20/12) 32/700 numa caixa de 88 (duas linhas), largura 1400.
  // Quebra em ate 2 linhas: a frase nunca sai cortada com reticencias.
  if (frase && frase[0]) {
    float h = ehSerie() ? txt_bloco_corta_bruto(TXT_CB_52B, frase, GFX_TOK_BYTES(NV_C_GLASS_FG), 120.0f,
                                                y - CB_TOPO(52.0f, 1.05f), 820.0f, 54.6f, a, 2)
                        : cbTrkBloco(TXT_CB_32B, frase, NV_C_GLASS_FG, 120.0f, y - CB_TOPO(32.0f, 1.06f), 1400.0f, 34.0f, -1.8f, a, 2);
    y += ehSerie() ? h + 10.0f : fmaxf(h, 88.0f) + 10.0f;
  }
  if (sin && sin[0]) {
    // Filme: 24/300, linhas de 32 em 1162 (CF-04); serie: 28 em 820.
    float h = cbTrkBlocoC(ehSerie() ? TXT_CB_28R : TXT_CB_24L, sin, NV_C_GLASS_FG, 120.0f, y + 12.0f, larg,
                          ehSerie() ? 38.0f : 32.0f, ehSerie() ? CB_TRK_28L : CB_TRK_24L, a, 6, 1);
    // CB-06: a serie reserva 293 para a sinopse; rede e equipe ficam paradas.
    y += ehSerie() ? fmaxf(12.0f + h + 15.0f, 304.0f) : 12.0f + h + 18.0f + 10.0f;
  }
  // Rede (a marca em tinta escura sobre $glass-fg-88) e classificacao. O
  // filme nao tem rede: a classificacao vai na linha da Estreia (CF-04).
  if (ehSerie()) { float x = 130.0f;
    int teve = 0;
    // A MARCA E A DO CANAL (a rede do TMDB, a mesma de Detalhes), nao a do
    // servico de streaming do pais (provLogo): essa so entra sem rede nenhuma.
    const char *marca = ci->provLogo, *cert = extras_ficha_classificacao_serie();
    if (!cert[0]) cert = ci->classificacao;
    for (int i = 0; i < extras_n_estudios(); i++)
      if (extras_estudio_rede(i)) { marca = extras_estudio_logo(i); break; }
    if (!marca) marca = "";
    if (marca[0] && !tex_falhou(marca)) {
      GLuint tex = tex_obter(marca);
      // Icone de app com fundo proprio (opaco): vai como esta, 45 de altura e
      // cantos de selo. So o logo recortado vira marca escura na placa clara.
      if (tex && tex_opaca(marca)) {
        float asp = tex_aspecto(marca), w = 45.0f * (asp > 0.0f ? asp : 1.0f);
        if (w > 160.0f) w = 160.0f;
        gfx_arte_cover((GfxRect){ x, y, w, 45.0f }, tex, asp, (float)NV_R_BADGE, 0, a);
        x += w + 12.0f; teve = 1;
      } else if (tex) {
        float asp = tex_aspecto(marca), h = 29.0f, w = h * asp;
        GfxRect b;
        if (w > 120.0f) { w = 120.0f; h = w / asp; }
        b = (GfxRect){ x, y, w + 24.0f, 45.0f };   // CB-06: 12 de cada lado
        gfx_cor(b, (float)NV_R_BADGE / b.h, GFX_TOK_RGB(NV_C_GLASS_FG_88), GFX_TOK_A(NV_C_GLASS_FG_88) * a);
        gfx_tex_aspect_atual = 0.0f;
        gfx_rect((GfxRect){ x + 12.0f, y + (45.0f - h) * 0.5f, w, h }, tex, GFX_MARCA, 0, 0, 0, 0.0f,
                 GFX_TOK_RGB(NV_C_BG_NEUTRAL), a);
        x += b.w + 12.0f; teve = 1;
      }
    }
    if (cert[0]) {
      float w = cbTextoLarg(TXT_CB_22X, cert) + 17.0f;
      GfxRect b = { x, y + 0.5f, w < 44.0f ? 44.0f : w, 44.0f };
      gfx_anel(b, (float)NV_R_BADGE / b.h, 2.0f, GFX_TOK_RGB(NV_C_GLASS_FG_88), a);
      cbTexto(TXT_CB_22X, cert, NV_C_GLASS_FG, b.x + (b.w - cbTextoLarg(TXT_CB_22X, cert)) * 0.5f, y + 6.0f, a);
      teve = 1;
    }
    if (teve) y += 77.0f; }
  if (!ehSerie()) { cbSobreFilme(ci, y, musEstadoAtual(&mus) == MUS_PRONTO ? mus.artista : "", a); return; }
  extras_ficha_creditos(ci->imdb, criador, sizeof criador, periodo, sizeof periodo);
  if (!periodo[0] && strlen(ci->meta) >= 4 && strspn(ci->meta, "0123456789") == 4) snprintf(periodo, sizeof periodo, "%.4s", ci->meta);
  // CB-06: "2022 – 2025", com espaco dos dois lados do traco.
  { char *tr = strstr(periodo, "\xe2\x80\x93");
    if (tr && tr > periodo && tr[-1] != ' ' && strlen(periodo) + 3 < sizeof periodo) {
      char fim[24];
      snprintf(fim, sizeof fim, "%s", tr + 3);
      snprintf(tr, sizeof periodo - (size_t)(tr - periodo), " \xe2\x80\x93 %s", fim);
    } }
  // "Exibição" sozinho e tambem o seletor de visualizacao ("Display"): a chave
  // da linha da serie leva o contexto, e em portugues sai sem ele.
  { const char *ex = i18n("Exibição · série");
    const char *rot[4] = { "Criação", "Direção", "Música", strcmp(ex, "Exibição · série") ? ex : "Exibição" };
    const char *ico[4] = { "aj_pencil", "aj_clapperboard", "aj_music", "aj_calendar" };
    const char *val[4] = { criador, extras_ficha_direcao()[0] ? extras_ficha_direcao() : ci->direcao,
                           extras_ficha_musica()[0] ? extras_ficha_musica()
                           : musEstadoAtual(&mus) == MUS_PRONTO ? mus.artista : "", periodo };
    int i;
    for (i = 0; i < 4; i++) if (val[i] && val[i][0]) cbSobreLinha(ico[i], rot[i], val[i], &y, a); }
  cbPeY[CB_SOBRE] = y - 6.0f;
}

// ---- Elenco (CB-07 DdBCd) ---------------------------------------------------
// O retrato em foco 420 x 630 com a pessoa ao lado e a fila dos seguintes
// (240 x 360, apagando para a direita). ← → andam no elenco; OK abre a
// Filmografia (a ficha da pessoa, que e uma pagina: Voltar devolve aqui).
static int   cbElFoco;
static float cbElPos, cbElPosV;
static void cbRetrato(const char *url, GfxRect r, float raio, float a) {
  GLuint tex = url && url[0] && !tex_falhou(url) ? tex_obter(url) : 0;
  float f = url && url[0] ? arteChega(url, tex != 0) : 0.0f;
  if (f < 1.0f || !tex) cbPlaca(r, raio, tex ? a * focoPassoA(0, f) : a);
  if (tex) gfx_arte_cover_pb(r, tex, tex_aspecto(url), raio, 0, 0.0f, a * f);
}
// M-04 (AO5YV): o retrato seguinte cresce e viaja da fila para o lugar do foco
// enquanto a fila anda (uma mola so, cbElPos) e a pessoa anterior desliza e
// some na primeira metade. O nome novo acende quando o retrato que chega descobre
// a coluna dele: atras dos que passam ele aparecia cortado. Reduzido: opacidade.
static int   cbElDe = -1;
static float cbElT = 10.0f;
static CbTroca cbElTxt = CB_TROCA_PRONTA;
static void cbElIr(int i);
// ---- Mais como este focavel (CF-14 ZhZ2N, CS-07 IVoHb; M-16 n9uN7) ---------
// No filme o trilho fica pendurado na Colecao; na serie (e no filme sem saga)
// no Elenco (decisao 22 do dono, 17/12/2026). ↓ no botao recolhe a secao e o
// trilho sobe; ← → escolhem; OK abre; ↑ volta ao botao; ↓ no trilho segue
// para a proxima secao. A placa de vidro com nome e ano so no cartaz em foco.
#define CB_REL_MAX 24
static int   cbRelZona, cbRelFoco;
static float cbRelRec, cbRelRecV, cbRelX, cbRelXV;
static float cbRelT = 10.0f;   // desde a ultima troca de zona: a cascata dos cartazes (M-16)
static float cbLsSai;          // logo e abas saem com a lista da saga em $motion-exit-ms (M-16)
static int cbRelN(void) { int n = extras_n_relacionados(); return n > CB_REL_MAX ? CB_REL_MAX : n; }
static int cbRelHost(int s) {
  return cbRelN() > 0 && (s == CB_COL || (s == CB_ELENCO && !cbTem(CB_COL)));
}
static void cbAbrirRelacionado(int i) {
  const char *id = extras_relacionado_imdb(i);
  if (!id) return;
  if (!strncmp(id, "tmdb:", 5))
    desc_pedir_titulo_semente("", atol(id + 5), ehSerie() ? "tv" : "movie", extras_relacionado_titulo(i),
                              extras_relacionado_ano(i), extras_relacionado_poster(i));
  else {
    int alvo = id[0] ? cat_indice_por_imdb(id) : -1;
    if (alvo >= 0) pedAbrir = alvo;
    else if (id[0]) desc_pedir_titulo_semente(id, 0, ehSerie() ? "series" : "movie", extras_relacionado_titulo(i),
                                              extras_relacionado_ano(i), extras_relacionado_poster(i));
  }
}
// ↑ ↓ na secao que leva o trilho. 1 = a tecla ficou aqui.
static int cbRelVertical(int s, SDL_Keycode k) {
  if (!cbRelHost(s)) { cbRelZona = 0; return 0; }
  if (k == SDLK_DOWN) {
    if (!cbRelZona) { cbRelZona = 1; cbRelT = 0.0f; return 1; }
    cbRelZona = 0; cbRelT = 0.0f;   // sai para a proxima secao; volta aberta
    return 0;
  }
  if (k == SDLK_UP && cbRelZona) { cbRelZona = 0; cbRelT = 0.0f; return 1; }
  return 0;
}
static int cbRelTecla(SDL_Keycode k, int ok) {
  int n = cbRelN();
  if (cbRelFoco >= n) cbRelFoco = n ? n - 1 : 0;
  if (k == SDLK_LEFT) { if (cbRelFoco > 0) { cbRelFoco--; return 1; } return 0; }
  if (k == SDLK_RIGHT) { if (cbRelFoco + 1 < n) { cbRelFoco++; return 1; } return 0; }
  if (ok == 2 && n) { cbAbrirRelacionado(cbRelFoco); return 1; }
  return ok ? 1 : 0;
}
// O recolhimento da secao (0 aberta, 1 trilho em foco).
static float cbRelVeu(int s) { return cbRelHost(s) ? anim_clamp(cbRelRec, 0.0f, 1.0f) : 0.0f; }
static float cbRelPasso(void) {
  float alvo = cbRelZona ? 1.0f : 0.0f;
  cbRelT += cbDt;
  if (anim_politica_reduzida) { cbRelRec = alvo; cbRelRecV = 0.0f; }
  else cbRelRec = anim_mola2(&cbRelRecV, cbRelRec, alvo, cbDt, NV_MOTION_GLIDE_W);
  if (fabsf(cbRelRec - alvo) < 0.002f) cbRelRec = alvo;
  return anim_clamp(cbRelRec, 0, 1);
}
// O trilho: cabeca em `y`, cartazes 200x300 54 abaixo (68 com o foco, CF-14),
// passo 224. O cartaz em foco cresce 5 % (210 x 315) com sombra; nome e ano
// ficam soltos 32 abaixo dele, sem placa (CF-14 ZhZ2N, 20/12).
static void cbRelTrilho(float y, float rec, float a) {
  static char dono;
  int n = cbRelN(), i;
  float maxX = (float)n * 224.0f - 24.0f + 16.0f * rec - (1800.0f - 120.0f), alvo, abre = 0.0f;
  if (n < 1 || a <= 0.002f || y > NV_TELA_H) return;
  if (maxX < 0) maxX = 0;
  alvo = cbRelZona ? fminf((float)cbRelFoco * 224.0f, maxX) : 0.0f;
  cbRelX = anim_mola2(&cbRelXV, cbRelX, alvo, cbDt, NV_MOTION_GLIDE_W);
  { float w = cbTexto(TXT_CB_24B, i18n("Mais como este"), NV_C_GLASS_FG, 120.0f, y, a);
    if (rec > 0.01f) {
      char pos[32];
      snprintf(pos, sizeof pos, i18n("%d de %d"), cbRelFoco + 1, n);
      { static CbTxt v; cbTextoVivo(&v, TXT_CB_22M, pos, NV_C_GLASS_FG_62, 120.0f + w + 23.0f, y + 4.0f, 0.0f, 0, a * rec); }
    } }
  { float topo = y + anim_mistura(56.0f, 68.0f, rec);
  for (i = 0; i < n; i++) {
    // CF-14: depois do cartaz em foco abrem mais 16. Escala, sombra, vao e nome
    // saem do mesmo foco, que acende em cada cartaz no lugar.
    float fv = foco_vivo(&dono, i, i == cbRelFoco), f = rec * fv;
    GfxRect r = { 120.0f + 224.0f * (float)i - cbRelX + 16.0f * fminf(abre, rec), topo, 200.0f, 300.0f };
    const char *po = extras_relacionado_poster(i);
    float perto = f;
    abre += f;
    if (r.x > NV_TELA_W || r.x + r.w < 0) continue;
    // M-16: o trilho sobe (ou desce) e os cartazes seguem um a um, $motion-stagger-ms.
    if (!anim_politica_reduzida && cbRelT < 1.2f) {
      int iv = (int)((r.x - 120.0f) / 224.0f + 0.5f);
      float k = anim_atraso(cbRelT, iv < 0 ? 0 : iv, NV_MOTION_STAGGER_MS, 560.0f);
      k = 1.0f - (1.0f - k) * (1.0f - k);
      r.y += (1.0f - k) * (float)NV_MOTION_ENTER_DY * (cbRelZona ? 1.0f : -1.0f);
    }
    if (perto > 0.002f) {   // o foco: 200 x 300 -> 210 x 315 em volta do centro
      float k = 1.0f + 0.05f * perto;
      r = (GfxRect){ r.x - r.w * (k - 1.0f) * 0.5f, r.y - r.h * (k - 1.0f) * 0.5f, r.w * k, r.h * k };
      gfx_sombra_caixa(r, (float)NV_R_CARD, 0.0f, 20.0f, 44.0f, cbAlfa(NV_C_HOME21_C_000000AA, a * perto));
    }
    cartazColecao(r, po ? po : "", a);
    // Nome e ano, soltos 32 abaixo do cartaz: o antigo ja saiu quando o novo entra.
    if (fv > 0.5f && rec > 0.01f) {
      const char *an = extras_relacionado_ano(i);
      float px = 120.0f + 224.0f * (float)i - cbRelX, ac = a * rec * (fv * 2.0f - 1.0f);
      TxtLinha l = txt_linha_corta_bruta(TXT_CB_22M, extras_relacionado_titulo(i), GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 900.0f);
      txt_desenhar_alpha(l, px, topo + 332.0f, ac);
      if (an && an[0]) cbTexto(TXT_CB_22M, an, NV_C_GLASS_FG_62, px, topo + 365.0f, ac);
    }
  }
  // Borda direita: o trilho continua.
  if (rec > 0.01f && cbRelX < maxX - 1.0f) {
    float pos[2] = { 0.0f, 1.0f };
    unsigned cor[2] = { NV_C_BG_NEUTRAL & 0xFFFFFF00u, cbAlfa(NV_C_BG_NEUTRAL, 0.9f * a * rec) };
    gfx_degrade((GfxRect){ 1760.0f, topo - 12.0f, 160.0f, 340.0f }, 0, 1, 2, pos, cor);
  } }
}

static void cbElIr(int i) {
  if (cbTrocaVai(&cbElTxt)) cbElDe = cbElFoco;
  cbElFoco = i; cbElT = 0.0f;
}
static int cbElTecla(SDL_Keycode k, int ok) {
  const CatItem *ci = cat_item(idx);
  int n = ci ? ci->nElenco : 0;
  if (cbRelZona) return cbRelTecla(k, ok);
  if (k == SDLK_LEFT && cbElFoco > 0) { cbElIr(cbElFoco - 1); return 1; }
  if (k == SDLK_RIGHT && cbElFoco + 1 < n) { cbElIr(cbElFoco + 1); return 1; }
  if (ok == 2 && ci && cbElFoco < n) {
    detail_mostrar_pessoa(ci->elenco[cbElFoco].tmdb, ci->elenco[cbElFoco].nome, ci->elenco[cbElFoco].foto);
    return 1;
  }
  return ok ? 1 : 0;
}
// CB-07 comeca em 511; CF-05, em 559 (o filme nao tem a linha de episodios).
static float cbElY(float y) { return ehSerie() ? y : y + 48.0f; }
static float cbElEpsV, cbElEpsT;   // 0 sem a linha dos episodios .. 1 aberta
static void cbElTexto(const CatItem *ci, int i, int n, const CbTroca *tr, float a0) {
  char lin[96];
  float e = tr ? cbTrocaLinha(tr, 0) : 1.0f, dy = cbTrocaDy(e), a = a0 * e;
  if (a0 <= 0.002f) return;
  // Serie: "Elenco principal"; filme (CF-05): "Elenco".
  snprintf(lin, sizeof lin, ehSerie() ? i18n("Elenco principal   ·   %d de %d") : i18n("Elenco   ·   %d de %d"), i + 1, n);
  cbTexto(TXT_CB_24B, lin, NV_C_GLASS_FG_88, 596.0f, cbElY(511.0f) + dy, a);
  e = tr ? cbTrocaLinha(tr, 1) : 1.0f; dy = cbTrocaDy(e); a = a0 * e;
  { txt_cabe_bruta(TXT_CB_52B, ci->elenco[i].nome, GFX_TOK_BYTES(NV_C_GLASS_FG), 596.0f, cbElY(552.0f) - CB_TOPO(52.0f, 1.05f) + dy, 640.0f, 0.6f, a); }   // CB-07 (20/12)
  e = tr ? cbTrocaLinha(tr, 2) : 1.0f; dy = cbTrocaDy(e); a = a0 * e;
  if (ci->elenco[i].papel[0]) {
    // O TMDB as vezes manda o papel entre aspas simples ('K'): sai sem elas.
    { const char *pp = ci->elenco[i].papel;
      size_t ln = strlen(pp);
      char pl[64];
      if (ln >= 3 && pp[0] == '\'' && pp[ln - 1] == '\'') snprintf(pl, sizeof pl, "%.*s", (int)(ln - 2), pp + 1);
      else snprintf(pl, sizeof pl, "%s", pp);
      snprintf(lin, sizeof lin, i18n("como %s"), pl); }
    cbTrkBlocoC(TXT_CB_32L, lin, NV_C_GLASS_FG, 596.0f, (ehSerie() ? 621.0f : 667.0f) + dy, 640.0f, 39.0f,
                CB_TRK_32L, a, 1, 1);
  }
  // CB-07: "19 episódios" a 674; cbElEpsT abre a linha quando a contagem chega.
  if (ehSerie() && cbElEpsT > 0.002f) {
    int ne = extras_elenco_eps(ci->elenco[i].tmdb, ci->elenco[i].nome);
    if (ne > 0) {
      cbIcone("aj_tv-minimal-play", 596.0f, 674.0f + dy, 32.0f, NV_C_GLASS_FG_88, a * cbElEpsT);
      snprintf(lin, sizeof lin, i18n(ne == 1 ? "%d episódio" : "%d episódios"), ne);
      cbTexto(TXT_CB_24B, lin, NV_C_GLASS_FG_88, 638.0f, 676.0f + dy, a * cbElEpsT);
    }
  }
}
static void cbElenco(float a) {
  static const GfxRect FOCO = { 120.0f, 206.0f, 420.0f, 630.0f }, FILA = { 1280.0f, 476.0f, 240.0f, 360.0f };
  const CatItem *ci = cat_item(idx);
  int n = ci ? ci->nElenco : 0, i, red = anim_politica_reduzida;
  float t, sai, rec, a0 = a;
  if (n < 1) return;
  if (cbElFoco >= n) cbElFoco = n - 1;
  // Quem nao tem contagem nao abre a linha: o botao fica junto do papel.
  if (!ehSerie() || !extras_elenco_eps_tem()) cbElEpsT = 0.0f;
  else { float alvo = extras_elenco_eps(ci->elenco[cbElFoco].tmdb, ci->elenco[cbElFoco].nome) > 0 ? 1.0f : 0.0f;
    cbElEpsT = red ? alvo : anim_mola2(&cbElEpsV, cbElEpsT, alvo, cbDt, 22.0f); }
  // CS-07: com o trilho em foco o Elenco recolhe e o trilho sobe.
  rec = cbRelHost(CB_ELENCO) ? cbRelPasso() : 0.0f;
  a *= 1.0f - rec;
  t = (cbElT += cbDt);
  if (cbElDe < 0 || cbElDe >= n) t = 10.0f;
  if (red) {
    cbElPos = (float)cbElFoco; cbElPosV = 0.0f;
    sai = 1.0f - anim_clamp(t * 1000.0f / NV_MOTION_FADE_REDUCED_MS, 0.0f, 1.0f);
  } else {
    cbElPos = anim_mola2(&cbElPosV, cbElPos, (float)cbElFoco, cbDt, NV_MOTION_GLIDE_W);
    sai = 0.0f;
  }
  cbTrocaPasso(&cbElTxt, cbDt);
  if (cbElTxt.sai > 0.0f && cbElDe >= 0 && cbElDe < n) cbElTexto(ci, cbElDe, n, NULL, a * cbElTxt.sai);
  // O retrato que viaja passa por cima desta coluna: o nome novo so acende quando
  // ele a descobre. Com a tecla presa ela fica livre, em vez de piscar a cada um.
  { float falta = anim_clamp((fabsf((float)cbElFoco - cbElPos) - 0.06f) / 0.22f, 0.0f, 1.0f);
    cbElTexto(ci, cbElFoco, n, &cbElTxt, a * (1.0f - anim_suave(falta))); }
  // Retratos: d = posicao relativa ao foco animado. d em (0,1) viaja da fila
  // para o foco crescendo; d em (-1,0) e quem saiu, deslizando e apagando.
  for (i = n - 1; i >= 0; i--) {
    float d = (float)i - cbElPos, op;
    GfxRect r;
    if (red) d = (float)(i - cbElFoco);
    if (d <= -1.0f || d > 3.999f) continue;
    if (d < 0.0f) {
      float k = -d;   // 0..1
      r = FOCO; r.x -= 180.0f * k * 2.0f;
      op = anim_clamp(1.0f - k * 2.0f, 0.0f, 1.0f);
      if (red) op = i == cbElDe ? sai : 0.0f;
      if (op <= 0.002f) continue;
      cbRetrato(ci->elenco[i].foto, r, (float)NV_R_CONTAINER, a * op);
      continue;
    }
    if (d < 1.0f) {
      r.x = anim_mistura(FOCO.x, FILA.x, d); r.y = anim_mistura(FOCO.y, FILA.y, d);
      r.w = anim_mistura(FOCO.w, FILA.w, d); r.h = anim_mistura(FOCO.h, FILA.h, d);
      op = 1.0f;
    } else {
      static const float OP[3] = { 1.0f, 0.85f, 0.6f };
      int kq = (int)d - 1;
      float fr = d - 1.0f - (float)kq;
      r = FILA; r.x += (d - 1.0f) * 264.0f;
      // A fila apaga para a direita (1 · 0,85 · 0,6); o quarto entra/sai a 0.
      op = kq >= 2 ? OP[2] * (4.0f - d) : anim_mistura(OP[kq], OP[kq + 1], fr);
    }
    if (r.x > NV_TELA_W) continue;
    if (d < 0.5f) gfx_sombra_caixa(r, (float)NV_R_CONTAINER, 0.0f, 16.0f, 40.0f, cbAlfa(NV_C_FLOW00_SHADOW, a * (1.0f - d * 2.0f)));
    cbRetrato(ci->elenco[i].foto, r, d < 0.5f ? (float)NV_R_CONTAINER : (float)NV_R_CARD, a * op);
    // Nome sob o retrato da fila.
    if (d >= 0.6f) {
      float an = a * op * anim_clamp((d - 0.6f) / 0.4f, 0.0f, 1.0f);
      TxtLinha l = txt_linha_corta_bruta(TXT_CB_24B, ci->elenco[i].nome,
                                         GFX_TOK_BYTES(d < 1.5f ? NV_C_GLASS_FG : NV_C_GLASS_FG_88), 255, 240.0f);
      txt_desenhar_alpha(l, r.x, r.y + r.h + 16.0f, an);
    }
  }
  // CB-07: o botao fica 34 abaixo da linha "N episodios" (740); enquanto a
  // contagem nao chega, 34 abaixo do papel (694). CF-05: a 742, 22/600.
  if (ehSerie()) {
    GfxRect b = { 596.0f, anim_mistura(694.0f, 740.0f, cbElEpsT), 22.0f + 32.0f + 12.0f + cbTextoLarg(TXT_CB_24B, i18n("Filmografia")) + 30.0f, 64.0f };
    cbCapsula(b, NV_C_GLASS_SEG_ON, a);
    cbIcone("aj_clapperboard", b.x + 22.0f, b.y + 16.0f, 32.0f, cbTinta(1.0f), a);
    cbTexto(TXT_CB_24B, i18n("Filmografia"), cbTinta(1.0f), b.x + 66.0f, b.y + 18.0f, a);
  } else cbAcaoP(596.0f, 742.0f, "aj_clapperboard", i18n("Filmografia"), 1, a);
  if (!cbRelHost(CB_ELENCO)) return;
  // Recolhido: "Elenco principal · N pessoas", "Elenco", Ver elenco e dois
  // retratos no canto (o da pessoa em foco na frente).
  if (rec > 0.002f) {
    float ar = a0 * rec, dy = (1.0f - rec) * NV_MOTION_ENTER_DY, x = 120.0f;
    char lin[64];
    for (i = 1; i >= 0; i--) {
      int p = cbElFoco + i;
      float w = 180.0f * (i ? 0.833f : 1.0f), h = w * 1.5f;
      GfxRect r = { 1420.0f - (i ? 130.0f : 0.0f), 140.0f + (270.0f - h), w, h };
      if (p >= n) continue;
      cbRetrato(ci->elenco[p].foto, r, (float)NV_R_CARD, ar * (i ? 0.85f : 1.0f));
    }
    x += cbTexto(TXT_CB_24B, i18n(ehSerie() ? "Elenco principal" : "Elenco"), NV_C_GLASS_FG_88, x, 150.0f + dy, ar);
    x += cbSep(TXT_CB_24B, x, 150.0f + dy, ar);
    snprintf(lin, sizeof lin, i18n("%d pessoas"), n);
    cbTexto(TXT_CB_24B, lin, NV_C_GLASS_FG_88, x, 150.0f + dy, ar);
    cbTexto(TXT_CB_52B, i18n("Elenco"), NV_C_GLASS_FG, 120.0f, 191.0f - CB_TOPO(52.0f, 1.05f) + dy, ar);
    cbAcaoP(120.0f, 280.0f + dy, "aj_layers", i18n("Ver elenco"), 0, ar);
  }
  cbRelTrilho(anim_mistura(1120.0f, 440.0f, rec), rec, a0);
}

// ---- Colecao (CF-12 XI03p) -------------------------------------------------
// O filme numa saga: "Colecao · N filmes · anos", o nome, as partes em ordem
// de lancamento (ano, titulo, duracao; "Voce esta aqui" no titulo aberto) e
// Ver colecao, que abre a lista da saga. A direita o leque de cartazes, o
// deste titulo na frente com o andamento. Embaixo espia o trilho Mais como
// este (SEC_RELACIONADOS).
#define CB_COL_LINHAS 4
// A JANELA e o LEQUE da saga (estudo do dono: PTHbW, jq224, Nc6kl, Xb39R). O
// leque mora inteiro entre x 980 e 1600 com a base em 666, para o nome e as
// partes terem ate x 900. Passo e tamanho mudam com o numero de filmes:
//   2: frente 360 x 540, passo 260 · 3: a mesma frente, passo 130 ·
//   4 ou mais: frente 320 x 480, passo 100. Cada um atras e 17 % menor.
// O titulo aberto vai na frente; os outros, em ordem de lancamento da esquerda
// para a direita. Com mais de 4, a janela comeca no filme anterior ao aberto.
#define CB_COL_TEXTO_D 900.0f
static int cbColJanela(int *ini) {
  int n = extras_n_colecao(), atual = parteAtualColecao(), nl = n < CB_COL_LINHAS ? n : CB_COL_LINHAS;
  int p = n > nl && atual > 0 ? atual - 1 : 0;
  if (p > n - nl) p = n - nl;
  *ini = p < 0 ? 0 : p;
  return nl;
}
// Preenche `ordem` da frente para tras e devolve quantos sao.
static int cbLequeOrdem(int ordem[CB_COL_LINHAS]) {
  int ini, nl = cbColJanela(&ini), atual = parteAtualColecao(), no = 0, i;
  if (atual >= ini && atual < ini + nl) ordem[no++] = atual;
  for (i = ini + nl - 1; i >= ini; i--) if (i != atual) ordem[no++] = i;
  return no;
}
static GfxRect cbLequePose(int i, int no) {
  float w0 = no > 3 ? 320.0f : 360.0f, passo = no > 3 ? 100.0f : no == 3 ? 130.0f : 260.0f;
  float w = w0 * powf(0.833f, (float)i), h = w * 1.5f;
  return (GfxRect){ 1600.0f - w0 - passo * (float)i, 666.0f - h, w, h };
}
static int cbColTecla(SDL_Keycode k, int ok) {
  if (cbRelZona) return cbRelTecla(k, ok);
  if (ok == 2) { abrirListaColecao(); return 1; }
  return ok ? 1 : 0;
}
static void cbColAno(GfxRect r, int parte, int aberto, float a) {
  const char *an = extras_colecao_ano(parte);
  char t[96];
  if (!an || !an[0]) return;
  if (aberto) snprintf(t, sizeof t, "%s  \xc2\xb7  %s", an, i18n("aberto"));
  else snprintf(t, sizeof t, "%s", an);
  { GfxRect b = { r.x + 12.0f, r.y + 12.0f, cbTextoLarg(TXT_CB_22B, t) + 28.0f, 40.0f };
    gfx_cor(b, 0.5f, GFX_TOK_RGB(NV_C_FLOW00_MEDIA_LABEL_SCRIM), GFX_TOK_A(NV_C_FLOW00_MEDIA_LABEL_SCRIM) * a);
    cbTexto(TXT_CB_22B, t, NV_C_GLASS_FG, b.x + 14.0f, b.y + 7.0f, a); }
}
static void cbColecao(float a) {
  const CatItem *ci = cat_item(idx);
  int n = extras_n_colecao(), atual = parteAtualColecao(), i, ini, nl = cbColJanela(&ini), resto = n - nl;
  float y, x, rec = cbRelPasso(), lk = 1.0f - rec, fs = anim_mistura(1.0f, 0.5f, rec);
  char lin[160];
  if (!ci || n < 2) return;
  // O botao fica parado (560) e o bloco cresce para cima com as linhas.
  const float sobe = 42.0f * (float)(nl + (resto > 0) - 2);
  y = anim_mistura(300.0f - sobe, 150.0f, rec);
  // De tras para a frente; o deste titulo por ultimo.
  { int ordem[CB_COL_LINHAS], no = cbLequeOrdem(ordem);
    for (i = no - 1; i >= 0; i--) {
      { GfxRect r = cbLequePose(i, no);
        const char *po = extras_colecao_poster(ordem[i]);
        if (no == 2 && i) r.x += 20.0f * rec;
        // Recolhida (CF-14): o leque vai para o canto, na metade.
        r.x = 1600.0f + (r.x - 1600.0f) * fs; r.y = 126.0f + (r.y - 126.0f) * fs + 14.0f * rec;
        r.w *= fs; r.h *= fs;
        gfx_sombra_caixa(r, (float)NV_R_CARD, 0.0f, 16.0f, 40.0f, cbAlfa(NV_C_FLOW00_SHADOW, a));
        cartazColecao(r, po ? cbUrlTam(po, "w500") : "", a);
        // Com 3 ou mais o vizinho so mostra uma faixa: o ano diz qual e.
        if (no > 2 && lk > 0.0f) cbColAno(r, ordem[i], ordem[i] == atual, a * lk);
        // Andamento no cartaz deste titulo.
        if (ordem[i] == atual && ci->progresso > 0 && ci->progresso < 100) {
          float ar, ag, ab;
          // CF-12: 22 de cada lado, 8 de alto; recolhido (CF-14): 12 e 6.
          float md = anim_mistura(22.0f, 12.0f, rec);
          GfxRect tr = { r.x + md, r.y + r.h - anim_mistura(30.0f, 18.0f, rec), r.w - 2.0f * md, anim_mistura(8.0f, 6.0f, rec) }, fe = tr;
          ajustes_acento(&ar, &ag, &ab);
          gfx_cor(tr, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG_32), GFX_TOK_A(NV_C_GLASS_FG_32) * a);
          fe.w = tr.w * (float)ci->progresso / 100.0f;
          gfx_cor(fe, 0.5f, ar, ag, ab, a);
        } } } }
  // Kicker: 22 em $glass-fg-62 aberta (CF-12); 24 em $glass-fg-88 recolhida
  // (CF-14). Os dois cruzam com o recolher.
  { char kk[160];
    const char *a0 = extras_colecao_ano(0), *a1 = NULL;
    snprintf(lin, sizeof lin, i18n("%d filmes"), n);
    snprintf(kk, sizeof kk, "%s   \xc2\xb7   %s", i18n("Coleção"), lin);
    for (i = n - 1; i >= 0 && !(a1 && a1[0]); i--) a1 = extras_colecao_ano(i);
    if (a0 && a0[0]) {
      size_t o = strlen(kk);
      if (a1 && a1[0] && strcmp(a0, a1)) snprintf(kk + o, sizeof kk - o, "   \xc2\xb7   %s – %s", a0, a1);
      else snprintf(kk + o, sizeof kk - o, "   \xc2\xb7   %s", a0);
    }
    cbTexto(TXT_CB_22B, kk, NV_C_GLASS_FG_62, 120.0f, y, a * lk);
    cbTexto(TXT_CB_24B, kk, NV_C_GLASS_FG_88, 120.0f, y, a * rec); }
  // O nome: 52 aberta e recolhida (CF-12, CF-14); so sobe.
  txt_cabe_bruta(TXT_CB_52B, extras_colecao_nome(), GFX_TOK_BYTES(NV_C_GLASS_FG), 120.0f,
                 anim_mistura(339.0f - sobe, 191.0f, rec) - CB_TOPO(52.0f, 1.05f), CB_COL_TEXTO_D - 120.0f, 0.6f, a);
  // As partes: somem quando a secao recolhe.
  { float a0 = a; a *= lk;
  y = 422.0f - sobe - 120.0f * rec; x = 120.0f;
  x += cbTexto(TXT_CB_22B, i18n("Nesta coleção"), NV_C_GLASS_FG_62, x, y, a);
  x += cbSep(TXT_CB_22B, x, y, a);
  cbTexto(TXT_CB_22B, i18n("ordem de lançamento"), NV_C_GLASS_FG_62, x, y, a);
  y = 457.0f - sobe - 120.0f * rec;
  { const char *aq = i18n("Você está aqui");
    float aqW = cbTextoLarg(TXT_CB_22B, aq) + 32.0f;
    int comDur = 1;
    // A duracao so entra se couber em todas as linhas sem cortar titulo.
    for (i = ini; i < ini + nl && comDur; i++) {
      char dur[32];
      float w = 212.0f + cbTextoLarg(TXT_CB_22B, extras_colecao_titulo(i)) + (i == atual ? 20.0f + aqW : 0.0f);
      if (extras_colecao_min(i) > 0) {
        duracaoEspacada(extras_colecao_min(i), dur, sizeof dur);
        w += 20.0f + cbTextoLarg(TXT_CB_22M, dur);
      }
      if (w > CB_COL_TEXTO_D) comDur = 0;
    }
    for (i = ini; i < ini + nl; i++) {
      const char *an = extras_colecao_ano(i);
      cbTexto(TXT_CB_22M, an && an[0] ? an : i18n("Sem data"), NV_C_GLASS_FG_62, 120.0f, y, a);
      x = 212.0f;
      { TxtLinha l = txt_linha_corta_bruta(TXT_CB_22B, extras_colecao_titulo(i), GFX_TOK_BYTES(NV_C_GLASS_FG), 255,
                                           CB_COL_TEXTO_D - x - (i == atual ? 20.0f + aqW : 0.0f));
        txt_desenhar_alpha(l, x, y, a);
        x += (float)l.w + 20.0f; }
      if (comDur && extras_colecao_min(i) > 0) {
        char dur[32];
        duracaoEspacada(extras_colecao_min(i), dur, sizeof dur);
        x += cbTexto(TXT_CB_22M, dur, NV_C_GLASS_FG_62, x, y, a) + 20.0f;
      }
      if (i == atual) {
        GfxRect b = { x, y - 7.0f, aqW, 40.0f };
        cbCapsula(b, NV_C_GLASS_CHIP, a);
        cbTexto(TXT_CB_22B, aq, NV_C_GLASS_FG, b.x + 16.0f, y, a);
      }
      y += 42.0f;
    }
    if (resto > 0) {
      snprintf(lin, sizeof lin, i18n(resto == 1 ? "+ %d filme em Ver coleção" : "+ %d filmes em Ver coleção"), resto);
      cbTexto(TXT_CB_22M, lin, NV_C_GLASS_FG_62, 212.0f, y, a);
      y += 42.0f;
    } }
  a = a0; }
  cbAcaoP(120.0f, anim_mistura(y + 120.0f * rec + 19.0f, 280.0f, rec), "aj_layers", i18n("Ver coleção"), foco_vivo(&cbFoco[CB_COL], 0, !cbRelZona), a);
  // Mais como este: espia no pe; com o foco, sobe para 440 (CF-14).
  cbRelTrilho(anim_mistura(778.0f, 440.0f, rec), rec, a);
}


// ---- Lista da saga (CF-13 OFHVl; M-16 n9uN7, protótipo L2jolW) ---------------
// Sobre a pagina: "← Colecao", a capa, o nome, os chips e a sinopse da saga a
// esquerda; as partes em ordem de lancamento a direita, a em foco numa placa
// de vidro com a sinopse inteira. Na abertura os cartazes do leque voam ate
// as linhas (decisao 27 do dono, 17/12/2026), os textos entram um a um e a
// placa por ultimo. ↑ ↓ sem dar a volta; OK abre o titulo (no aberto, so fecha).
#define CB_LS_X     700.0f
#define CB_LS_Y0    183.0f
#define CB_LS_H     220.0f
#define CB_LS_PASSO 232.0f
static int   cbLsEra;                 // a lista estava aberta no quadro anterior
static float cbLsT = 10.0f, cbLsVoo, cbLsVooV, cbLsRol, cbLsRolV;
static float cbLsParado = 9.0f;       // segundos com o foco na mesma linha
static AnimBorda cbLsBorda;
// Onde a parte `p` esta no leque da Colecao (aberta); 0 = fora do leque.
static int cbLequeRect(int p, GfxRect *out) {
  int ordem[CB_COL_LINHAS], no = cbLequeOrdem(ordem), i;
  for (i = 0; i < no; i++) if (ordem[i] == p) { *out = cbLequePose(i, no); return 1; }
  return 0;
}
static int cbListaTecla(const SDL_Event *e) {
  int n = extras_n_colecao(), k;
  if (e->type != SDL_KEYDOWN) return 1;
  k = e->key.keysym.sym;
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE ||
      e->key.keysym.scancode == NV_SCANCODE_BACK) { colListaAberta = 0; return 1; }
  if (k == SDLK_DOWN) { if (colListaFoco + 1 < n) colListaFoco++; else anim_borda_bater(&cbLsBorda, (float)NV_MOTION_SHAKE_PX); }
  else if (k == SDLK_UP) { if (colListaFoco > 0) colListaFoco--; else anim_borda_bater(&cbLsBorda, -(float)NV_MOTION_SHAKE_PX); }
  else if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && !e->key.repeat) abrirParteColecao();
  return 1;
}
// "ano · nota · duracao" com o ponto a 12 de cada lado (CF-13).
static float cbLsMeta(const char *t, unsigned cor, float x, float y, int *prim, float a) {
  float w = 0.0f;
  if (!*prim) w = 12.0f + cbTexto(TXT_CB_22B, "·", NV_C_GLASS_FG_62, x + 12.0f, y, a) + 12.0f;
  *prim = 0;
  return w + cbTexto(TXT_CB_22B, t, cor, x + w, y, a);
}
static void cbListaLinha(int i, int atual, float y, float f, float e, float a) {
  const CatItem *ci = cat_item(idx);
  const char *an = extras_colecao_ano(i), *sp = extras_colecao_sinopse_parte(i), *fr = extras_colecao_frase_parte(i);
  // Sem foco, a frase numa linha; em foco, a sinopse em ate tres. A linha sobe
  // com `f` e um texto da lugar ao outro sem os dois ficarem a meio tom.
  const char *txtF = sp, *txtR = fr[0] ? fr : sp;
  char meta[160], t[48];
  unsigned cor = NV_C_GLASS_FG;
  float x = CB_LS_X + 168.0f, ae0 = a * e, ae = ae0 * anim_mistura(GFX_TOK_A(NV_C_GLASS_FG_88), 1.0f, f), mx = x;
  float hTit = i == atual ? 38.0f : 29.0f, hF = 0.0f, hR = 0.0f, ty, tyF, tyR;
  int prim = 1;
  if (ae <= 0.002f) return;
  // Titulo, linha de dados e texto a 6 um do outro, centrados na linha.
  if (f > 0.0f && txtF && txtF[0]) hF = txt_bloco_corta_bruto(TXT_CB_22M, txtF, 255, 255, 255, x, 0.0f, 844.0f, 30.0f, 0.0f, 3);
  if (f < 1.0f && txtR && txtR[0]) hR = txt_bloco_corta_bruto(TXT_CB_22M, txtR, 255, 255, 255, x, 0.0f, 912.0f, 30.0f, 0.0f, 1);
  tyF = (CB_LS_H - (hTit + 6.0f + 27.0f + (hF > 0.0f ? 6.0f + hF : 0.0f))) * 0.5f;
  tyR = (CB_LS_H - (hTit + 6.0f + 27.0f + (hR > 0.0f ? 6.0f + hR : 0.0f))) * 0.5f;
  ty = y + anim_mistura(tyR, tyF, f) + (1.0f - e) * NV_MOTION_ENTER_DY;
  // CF-13: 24/700 com -0,6; o titulo que nao cabe em 620 encolhe como antes.
  { const char *tit = extras_colecao_titulo(i);
    float lw = cbTrkLarg(TXT_CB_24X, tit, -0.6f), yt = ty + (hTit - 29.0f) * 0.5f;
    if (lw <= 620.0f && cbCiLatina(tit)) txt_tracking(TXT_CB_24X, tit, GFX_TOK_BYTES(cor), x, yt, ae * GFX_TOK_A(cor), -0.6f);
    else lw = txt_cabe_bruta(TXT_CB_24X, tit, GFX_TOK_BYTES(cor), x, yt, 620.0f, 0.75f, ae * GFX_TOK_A(cor));
    if (i == atual) {
      const char *aq = i18n("Você está aqui");
      GfxRect b = { x + lw + 16.0f, ty, cbTextoLarg(TXT_CB_22B, aq) + 32.0f, 38.0f };
      // Na linha em foco a placa ja e vidro: o chip so clareia sobre ela (outro
      // vidro ali refaria o fundo sem a placa e o chip sumiria).
      if (f > 0.0f) gfx_cor(b, 0.5f, GFX_TOK_RGB(NV_C_GLASS_CHIP), GFX_TOK_A(NV_C_GLASS_CHIP) * ae0 * f);
      if (f < 1.0f) cbCapsula(b, NV_C_GLASS_CHIP, ae0 * (1.0f - f));
      cbTexto(TXT_CB_22B, aq, NV_C_GLASS_FG, b.x + 16.0f, b.y + 5.0f, ae0);
    } }
  ty += hTit + 6.0f;
  if (an && an[0]) mx += cbLsMeta(an, cor, mx, ty, &prim, ae);
  if (extras_colecao_nota(i) > 0) {
    char nt[8];
    badge_nota_texto(nt, sizeof nt, extras_colecao_nota(i));
    snprintf(t, sizeof t, "TMDB %s", nt);
    mx += cbLsMeta(t, cor, mx, ty, &prim, ae);
  }
  if (extras_colecao_min(i) > 0) {
    duracaoEspacada(extras_colecao_min(i), t, sizeof t);
    mx += cbLsMeta(t, cor, mx, ty, &prim, ae);
  }
  // O titulo aberto em andamento: onde parou, o mesmo minuto do Hero e do
  // Progresso (o que resta manda; o percentual e so o reserva).
  if (i == atual && ci && ci->progresso > 0 && ci->progresso < 100 && filmeMinTotal() > 0) {
    int tot = filmeMinTotal(), resta = ci->restanteMin > 0 ? ci->restanteMin : (tot * (100 - ci->progresso) + 99) / 100;
    duracaoEspacada(tot - (resta > tot ? tot : resta), t, sizeof t);
    snprintf(meta, sizeof meta, i18n("Parou em %s"), t);
    cbLsMeta(meta, NV_C_GLASS_FG_62, mx, ty, &prim, ae0);
  }
  if (hR > 0.0f && f < 0.5f)
    txt_bloco_corta_bruto(TXT_CB_22M, txtR, GFX_TOK_BYTES(NV_C_GLASS_FG_62), x, ty + 33.0f, 912.0f, 30.0f, ae0 * (1.0f - 2.0f * f) * GFX_TOK_A(NV_C_GLASS_FG_62), 1);
  if (hF > 0.0f && f > 0.5f)
    txt_bloco_corta_bruto(TXT_CB_22M, txtF, GFX_TOK_BYTES(NV_C_GLASS_FG_88), x, ty + 33.0f, 844.0f, 30.0f, ae0 * (2.0f * f - 1.0f) * GFX_TOK_A(NV_C_GLASS_FG_88), 3);
}
// Cartaz da parte com o canto da prancha; no titulo aberto, o andamento no pe.
static void cbLsCartaz(GfxRect r, const char *po, int atual, float raio, float a) {
  const CatItem *ci = cat_item(idx);
  cbRetrato(po && po[0] ? cbUrlTam(po, "w342") : "", r, raio, a);
  if (atual && ci && ci->progresso > 0 && ci->progresso < 100) {
    float ar, ag, ab, esc = r.w / 120.0f;
    GfxRect t = { r.x + 10.0f * esc, r.y + 164.0f * esc, r.w - 20.0f * esc, 6.0f };
    ajustes_acento(&ar, &ag, &ab);
    gfx_cor(t, 0.5f, GFX_TOK_RGB(NV_C_EO_PROGRESS_TRACK), GFX_TOK_A(NV_C_EO_PROGRESS_TRACK) * a);
    t.w = fmaxf(t.h, t.w * (float)ci->progresso / 100.0f);
    gfx_cor(t, 0.5f, ar, ag, ab, a);
  }
}
// Fundo da lista (CF-13): duas manchas do cartaz em foco e o veu de leitura.
static GLuint cbLsCampoTex[2];
static char   cbLsCampoUrl[2][300];
static int    cbLsCampoAt;
static float  cbLsCampoF = 1.0f;
static int cbLsCampoGerar(int v, const char *url) {
  static const GfxRect cx[2] = { { -160, -120, 900, 900 }, { 1000, 120, 820, 820 } };
  static const float op[2] = { 0.8f, 0.5f };
  if (!cbCampoGerar(&cbLsCampoTex[v], url, cx, op, 2, 1)) return 0;
  snprintf(cbLsCampoUrl[v], sizeof cbLsCampoUrl[v], "%s", url);
  return 1;
}
// A cor cruza de um cartaz para o outro em $motion-veil-k.
static void cbLsFundo(float a) {
  const char *po = extras_colecao_poster(colListaFoco), *u = po && po[0] ? cbUrlTam(po, "w342") : "";
  GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  // O campo e composto na CPU: so com o foco parado e com a fusao anterior pronta.
  if (u[0] && strcmp(u, cbLsCampoUrl[cbLsCampoAt]) && (cbLsT < 0.05f || (cbLsParado >= CB_CENA_ESPERA_S && cbLsCampoF >= 0.995f))) {
    tex_obter_larg(u, 120);
    if (!strcmp(u, cbLsCampoUrl[!cbLsCampoAt]) || cbLsCampoGerar(!cbLsCampoAt, u)) { cbLsCampoAt = !cbLsCampoAt; cbLsCampoF = cbLsT < 0.05f ? 1.0f : 0.0f; }
  }
  cbLsCampoF = cbFunde(cbLsCampoF, 1.0f, cbDt, NV_MOTION_VEIL_K);
  if (cbLsCampoF > 0.995f) cbLsCampoF = 1.0f;
  gfx_cor(tela, 0, GFX_TOK_RGB(NV_C_BG_NEUTRAL), a);
  if (cbLsCampoF < 0.995f && cbLsCampoTex[!cbLsCampoAt]) gfx_arte_cover(tela, cbLsCampoTex[!cbLsCampoAt], 16.0f / 9.0f, 0, 0, a);
  if (cbLsCampoTex[cbLsCampoAt]) gfx_arte_cover(tela, cbLsCampoTex[cbLsCampoAt], 16.0f / 9.0f, 0, 0, a * cbLsCampoF);
}
// O texto entra enquanto os cartazes pousam: 140 ms depois da tecla.
#define CB_LS_TXT_S  0.14f
#define CB_LS_TXT_MS 260.0f
static void cbListaSaga(float a0) {
  int n = extras_n_colecao(), atual = parteAtualColecao(), i, red = anim_politica_reduzida;
  float ent = anim_clamp(colListaEntrada, 0, 1), a, aT, fundo, dy = 0.0f;
  char lin[64];
  if (n < 1) return;
  // Reaberta antes de sumir, segue da pose em que esta.
  if (colListaAberta && !cbLsEra && ent < 0.4f) { cbLsT = 0.0f; cbLsVoo = 0.0f; cbLsVooV = 0.0f; cbLsRol = 0.0f; }
  { static int linha = -1;
    cbLsParado = linha == colListaFoco ? cbLsParado + cbDt : 0.0f;
    linha = colListaFoco; }
  cbLsEra = colListaAberta;
  cbLsT += cbDt;
  if (anim_borda_passo(&cbLsBorda, cbDt, red)) dy = cbLsBorda.x;
  // Fundo e cartazes na primeira parte da mola da pagina, texto na segunda: na
  // volta o texto da lista ja saiu quando o da secao aparece embaixo dela.
  if (ent <= 0.002f) return;
  a = a0 * anim_suave(ent / 0.6f);
  aT = a0 * anim_clamp((ent - 0.5f) / 0.5f, 0.0f, 1.0f);
  fundo = red ? anim_clamp(cbLsT * 1000.0f / NV_MOTION_FADE_REDUCED_MS, 0, 1) : anim_clamp(cbLsT * 1000.0f / NV_MOTION_EXIT_MS, 0, 1);
  // Fechando, os cartazes voltam para o leque, mais depressa do que vieram.
  cbLsVoo = anim_mola2(&cbLsVooV, cbLsVoo, colListaAberta ? 1.0f : 0.0f, cbDt, NV_MOTION_GLIDE_W * (colListaAberta ? 1.0f : 1.8f));
  if (red) cbLsVoo = 1.0f;
  { float alvo = colListaFoco > 2 ? (float)(colListaFoco - 2) * CB_LS_PASSO : 0.0f;
    cbLsRol = red ? alvo : anim_mola2(&cbLsRolV, cbLsRol, alvo, cbDt, NV_MOTION_GLIDE_W); }
  cbLsFundo(a * fundo);
  // "← Colecao" no lugar do logo e do menu.
  cbIcone("aj_arrow-left", 120.0f, 44.0f, 36.0f, NV_C_GLASS_FG, aT * fundo);
  cbTexto(TXT_CB_24B, i18n("Coleção"), NV_C_GLASS_FG, 170.0f, 48.0f, aT * fundo);
  // Esquerda: capa, nome, chips, sinopse.
  { float e = red ? fundo : anim_atraso(cbLsT - CB_LS_TXT_S, 0, NV_MOTION_STAGGER_MS, CB_LS_TXT_MS), ae = aT * e, y, x;
    float d2 = (1.0f - e) * NV_MOTION_ENTER_DY;
    const char *capa = extras_colecao_capa();
    { GfxRect cp = { 120.0f, 140.0f + d2, 240.0f, 360.0f };
      gfx_sombra_caixa(cp, (float)NV_R_CONTAINER, 0, 24.0f, 48.0f, cbAlfa(NV_C_FLOW00_SHADOW, ae));
      cbRetrato(capa && capa[0] ? cbUrlTam(capa, "w342") : "", cp, (float)NV_R_CONTAINER, ae); }
    y = 540.0f + d2;
    y += txt_bloco_corta_bruto(TXT_CB_52B, extras_colecao_nome(), GFX_TOK_BYTES(NV_C_GLASS_FG), 120.0f, y - CB_TOPO(52.0f, 1.08f), 520.0f, 56.0f, ae, 2) + 16.0f;
    x = 120.0f;
    snprintf(lin, sizeof lin, i18n("%d filmes"), n);
    { GfxRect b = { x, y, cbTextoLarg(TXT_CB_22B, lin) + 36.0f, 44.0f };
      cbCapsula(b, NV_C_GLASS_CHIP, ae); cbTexto(TXT_CB_22B, lin, NV_C_GLASS_FG, b.x + 18.0f, b.y + 9.0f, ae); x += b.w + 10.0f; }
    { const char *a0s = extras_colecao_ano(0), *a1s = NULL;
      for (i = n - 1; i >= 0 && !(a1s && a1s[0]); i--) a1s = extras_colecao_ano(i);
      if (a0s && a0s[0]) {
        if (a1s && a1s[0] && strcmp(a0s, a1s)) snprintf(lin, sizeof lin, "%s – %s", a0s, a1s); else snprintf(lin, sizeof lin, "%s", a0s);
        GfxRect b = { x, y, cbTextoLarg(TXT_CB_22B, lin) + 36.0f, 44.0f };
        cbCapsula(b, NV_C_GLASS_CHIP, ae); cbTexto(TXT_CB_22B, lin, NV_C_GLASS_FG, b.x + 18.0f, b.y + 9.0f, ae);
      } }
    y += 60.0f;
    if (extras_colecao_sinopse()[0])
      txt_bloco_corta_bruto(TXT_CB_22M, extras_colecao_sinopse(), GFX_TOK_BYTES(NV_C_GLASS_FG_88), 120.0f, y, 520.0f, 32.0f,
                            ae * GFX_TOK_A(NV_C_GLASS_FG_88), 6); }
  // Direita: as partes.
  cbTexto(TXT_CB_22B, i18n("Ordem de lançamento"), NV_C_GLASS_FG_62, CB_LS_X + 20.0f, 140.0f, aT * fundo);
  if (dy != 0.0f) gfx_transformar(0, 0, 1, 0, dy);
  gfx_recorte(0, 175.0f, NV_TELA_W, 780.0f);
  // A placa do foco acende na propria linha, junto com o texto dela.
  for (i = 0; i < n; i++) {
    float f = foco_vivo(cbLsCampoUrl, i, i == colListaFoco), e;
    GfxRect pl = { CB_LS_X, CB_LS_Y0 + (float)i * CB_LS_PASSO - cbLsRol, 1100.0f, CB_LS_H };
    if (f <= 0.0f) continue;
    // Saga comprida com a tecla segurada: a placa espera na ponta, meio a vista.
    pl.y = anim_clamp(pl.y, 251.0f - CB_LS_H, 879.0f);
    e = f * (red ? fundo : anim_atraso(cbLsT - CB_LS_TXT_S, colListaFoco - (int)(cbLsRol / CB_LS_PASSO) + 1, NV_MOTION_STAGGER_MS, CB_LS_TXT_MS));
    if (ajustes_vidro()) gfx_vidro_chip(pl, (float)NV_R_CONTAINER / pl.h, 0.0f, aT * e);
    gfx_cor(pl, (float)NV_R_CONTAINER / pl.h, GFX_TOK_RGB(NV_C_GLASS_SEG_ON), GFX_TOK_A(NV_C_GLASS_SEG_ON) * aT * e);
    cbIcone("aj_chevron-right", pl.x + pl.w - 60.0f, pl.y + pl.h * 0.5f - 20.0f, 40.0f, NV_C_GLASS_FG, aT * e);
  }
  // Os textos antes: o cartaz que ainda voa passa por cima deles, nao por baixo.
  for (int passo = 0; passo < 2; passo++) for (i = 0; i < n; i++) {
    float y = CB_LS_Y0 + (float)i * CB_LS_PASSO - cbLsRol, e;
    GfxRect fim = { CB_LS_X + 20.0f, y + 20.0f, 120.0f, 180.0f }, r = fim, ini;
    const char *po = extras_colecao_poster(i);
    if (y > 955.0f || y + CB_LS_H < 175.0f) continue;
    e = red ? fundo : anim_atraso(cbLsT - CB_LS_TXT_S, i - (int)(cbLsRol / CB_LS_PASSO) + 1, NV_MOTION_STAGGER_MS, CB_LS_TXT_MS);
    if (!passo) { cbListaLinha(i, atual, y, foco_vivo(cbLsCampoUrl, i, i == colListaFoco), e, aT); continue; }
    // O voo: do leque ate a linha (quem nao esta no leque so aparece).
    if (cbLequeRect(i, &ini) && cbLsVoo < 0.999f) {
      r.x = anim_mistura(ini.x, fim.x, cbLsVoo); r.y = anim_mistura(ini.y, fim.y, cbLsVoo);
      r.w = anim_mistura(ini.w, fim.w, cbLsVoo); r.h = anim_mistura(ini.h, fim.h, cbLsVoo);
      gfx_sem_recorte();
      cbLsCartaz(r, po, i == atual, anim_mistura((float)NV_R_CONTAINER, (float)NV_R_CARD, cbLsVoo), a);
      gfx_recorte(0, 175.0f, NV_TELA_W, 780.0f);
    } else cbLsCartaz(r, po, i == atual, (float)NV_R_CARD, a * (cbLequeRect(i, &ini) ? 1.0f : e));
  }
  gfx_sem_recorte();
  if (dy != 0.0f) gfx_sem_transformar();
  // Dicas do pe.
  { float e = red ? fundo : anim_atraso(cbLsT - CB_LS_TXT_S, 4, NV_MOTION_STAGGER_MS, CB_LS_TXT_MS);
    char dica[240];
    snprintf(dica, sizeof dica, "↑ ↓  %s   ·   OK  %s   ·   %s  %s", i18n("Escolher filme"), i18n("Ver detalhes"), i18n("Voltar"), i18n("Coleção"));
    cbTexto(TXT_CB_22B, dica, NV_C_GLASS_FG_62, CB_LS_X + 20.0f, 972.0f, aT * e); }
}

// ---- Trailers (CB-08 Ptpe3, CB-09 WkeG7, CB-10 xdqPY; M-05 uA8AD, M-06 Mh5JU)
// Fundo: a miniatura do video em foco. Com o foco parado
// $motion-preview-wait-ms, a previa toca MUDA atras da pagina (o furo, como o
// trailer do hero) e entra "Previa sem som" com a linha de andamento. OK em
// "Assistir com som" leva o MESMO video para a tela cheia com som:
// trailer_abrir com a mesma fonte so troca volume e modo, nao reinicia.
// Voltar na tela cheia devolve a previa muda e a pagina.
// Onde o cartao nao tem video proprio tocavel (LG, Android, .tpk: a fonte e a
// do TITULO, Apple/IMDb/Trailerio), so o primeiro tem previa; nos outros fica
// a arte, sem aviso (CB-09 · sem video tocavel). OK neles segue o caminho de
// sempre da pagina (tocarTrailerCheio).
#define CB_TR_FILA_X   1040.0f
#define CB_TR_FILA_Y   634.0f
#define CB_TR_PASSO    384.0f
#define CB_TR_ESPERA   (0.75f + NV_MOTION_PREVIEW_WAIT_MS / 1000.0f)   // fila assenta, depois a espera
static CbTroca cbTrTxt = CB_TROCA_PRONTA;
static int    cbTrFoco, cbTrTxtDe = -1, cbTrDono, cbTrTentou, cbTrQual;
static float  cbTrPos, cbTrPosV, cbTrTempo, cbTrAviso, cbTrOsd, cbTrBarra, cbTrBarraV, cbTrVolta = 1.0f;
static char   cbTrUrl[512];
static Uint32 cbTrCheiaEm, cbTrCheiaQuadro;

static const char *cbArteTrailer(void) {
  const char *u;
  if (cbTrFoco >= extras_n_trailers()) cbTrFoco = 0;
  static char grande[300];
  const char *p;
  u = extras_trailer_miniatura(cbTrFoco);
  if (!u || !u[0]) return NULL;
  // O fundo pede a miniatura grande do YouTube (1280); sem ela, a de 480.
  if ((p = strstr(u, "hqdefault")) != NULL) {
    snprintf(grande, sizeof grande, "%.*smaxresdefault%s", (int)(p - u), u, p + 9);
    if (!tex_falhou(grande)) return grande;
  }
  return u;
}
// A fonte tocavel do video k, ou NULL (fica a arte).
static const char *cbTrFonte(int k, int *qual) {
  const char *u = NULL;
  *qual = TRF_YOUTUBE;
  if (!trailer_suportado() || k < 0 || k >= extras_n_trailers()) return NULL;
#ifdef __EMSCRIPTEN__
  if (k > 0) return extras_trailer_yt(k)[0] ? extras_trailer_yt(k) : NULL;
#endif
  if (k == 0) u = trailerFonte(0, qual, 0, NULL);
#if defined(__APPLE__) || defined(NV_LINUX_DESKTOP)
  // So com o trailer falso dos testes (sem ele trailer_suportado e 0 aqui).
  if (!u && extras_trailer_yt(k)[0]) { u = extras_trailer_yt(k); *qual = TRF_YOUTUBE; }
#endif
  return u;
}
// A previa e do Cinema B enquanto a secao Trailers esta na tela: a regra do
// detalhe que fecha todo trailer fora do topo nao vale para ela.
static int cbTrPrevia(void) {
  return cbAtivo() && cbTrDono && nivel && cbSecao() == CB_TRAIL;
}
static void cbTrFechar(void) {
  if (cbTrDono && trailer_aberto()) trailer_fechar();
  cbTrDono = 0; cbTrUrl[0] = 0; cbTrAviso = 0.0f;
}
static void cbTrAbrir(const char *u, int qual, int som, int cheia) {
  GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  trailer_abrir(u, tela, som, cheia);
  if (!trailer_aberto()) return;
  if (u != cbTrUrl) snprintf(cbTrUrl, sizeof cbTrUrl, "%s", u);
  cbTrDono = 1; cbTrQual = qual;
  trailerCheioFonte(qual, cbTrFoco);
}
static int cbTrTecla(SDL_Keycode k, int ok) {
  int n = extras_n_trailers();
  if (k == SDLK_LEFT || k == SDLK_RIGHT) {
    int novo = cbTrFoco + (k == SDLK_RIGHT ? 1 : -1);
    if (novo < 0 || novo >= n) return 0;
    // Trocar de video apaga o aviso na hora (CB-08).
    cbTrFechar();
    if (cbTrocaVai(&cbTrTxt)) cbTrTxtDe = cbTrFoco;
    cbCenaDx = novo > cbTrFoco ? 1.0f : -1.0f; cbCenaDy = 0.0f;
    cbTrFoco = novo; cbTrTempo = cbCenaT = 0.0f; cbTrTentou = 0;
    return 1;
  }
  if (ok == 2) {
    // "Assistir com som": o video que ja toca vai para a tela cheia.
    if (cbTrDono && trailer_aberto() && !trailer_cheia() && cbTrUrl[0]) cbTrAbrir(cbTrUrl, cbTrQual, 1, 1);
    else {
      int q;
      const char *u = cbTrFonte(cbTrFoco, &q);
      if (u) cbTrAbrir(u, q, 1, 1);
      else { cbTrFechar(); tocarTrailerCheio(cbTrFoco); }
    }
    cbTrCheiaEm = SDL_GetTicks(); cbTrCheiaQuadro = 0;
    cbTrOsd = 0.0f; cbTrBarra = 0.0f; cbTrBarraV = 0.0f;
    return 1;
  }
  return ok ? 1 : 0;
}
// Voltar na tela cheia que saiu da previa: o video volta mudo atras da
// pagina, sem reiniciar, e o foco fica em Assistir com som (CB-10).
static int cbTrVoltarCheia(const SDL_Event *e) {
  if (!cbAtivo() || !cbTrDono || !cbTrUrl[0] || !trailer_cheia() || e->type != SDL_KEYDOWN) return 0;
  if (!cbVoltar(e->key.keysym.sym, e)) return 0;
  cbTrAbrir(cbTrUrl, cbTrQual, 0, 0);
  cbTrVolta = anim_politica_reduzida ? 1.0f : 0.0f;
  return 1;
}
// Por quadro, com a secao na tela: a previa abre depois da espera e some se o
// video parar (fim, erro): fica a arte.
static void cbTrPasso(void) {
  int tocando;
  cbTrTempo += cbDt;
  if (cbTrDono && !trailer_aberto()) { cbTrDono = 0; cbTrUrl[0] = 0; cbTrTentou = 1; }
  if (!cbTrDono && !cbTrTentou && cbTrTempo >= CB_TR_ESPERA && !anim_politica_reduzida && ajustes_trailer_auto()) {
    int q;
    const char *u = cbTrFonte(cbTrFoco, &q);
    cbTrTentou = 1;
    if (u) cbTrAbrir(u, q, 0, 0);
  }
  tocando = cbTrDono && trailer_aberto() && !trailer_cheia() && trailer_tocando() && trailer_mostra_video();
  cbTrFade = cbFunde(cbTrFade, tocando ? 1.0f : 0.0f, cbDt, NV_MOTION_VEIL_K);
  if (!tocando) cbTrAviso = 0.0f;
  else cbTrAviso = cbRampa(cbTrAviso, 1.0f, cbDt, 350.0f);
  cbTrVolta = anim_rampa(cbTrVolta, 1.0f, cbDt, 400.0f);
}
static void cbTrTipo(int k, const char **ico, const char **rot) {
  int of = 0, tp = 0;
  switch (extras_trailer_metadados(k, &of, &tp)) {
    case EX_VIDEO_TEASER:  *rot = i18n("Teaser"); break;
    case EX_VIDEO_TRAILER: *rot = i18n("Trailer"); break;
    default:               *rot = i18n("Vídeo"); break;
  }
  *ico = "aj_clapperboard";
}
// Tipo, ano e posicao; o nome; e as acoes. `aCap`/`escCap`: a capsula afunda e
// some na ida para a tela cheia (M-06).
static float cbTrAssistirW(void) {
  return ehSerie() ? 64.0f + cbTextoLarg(TXT_CB_24B, i18n("Assistir com som")) + 30.0f
                   : 66.0f + cbTextoLarg(TXT_CB_22B, i18n("Assistir com som")) + 32.0f;
}
static void cbTrTexto(int k, float a, const CbTroca *tr) {
  const char *ico, *rot;
  char lin[32];
  float x = 120.0f, y, e0, e1;
  int n = extras_n_trailers(), ano = extras_trailer_ano(k);
  if (k < 0 || k >= n || a <= 0.002f) return;
  e0 = tr ? cbTrocaLinha(tr, 0) : 1.0f;
  e1 = tr ? cbTrocaLinha(tr, 1) : 1.0f;
  y = 625.0f + cbTrocaDy(e0);
  cbTrTipo(k, &ico, &rot);
  cbIcone(ico, x, y + 1.0f, 32.0f, NV_C_GLASS_FG_88, a * e0);
  x += 42.0f + cbTexto(TXT_CB_24B, rot, NV_C_GLASS_FG_88, x + 42.0f, y, a * e0) + 24.0f;
  if (ano > 0) {
    snprintf(lin, sizeof lin, "%d", ano);
    cbIcone("aj_calendar", x, y + 1.0f, 32.0f, NV_C_GLASS_FG_88, a * e0);
    x += 42.0f + cbTexto(TXT_CB_24B, lin, NV_C_GLASS_FG_88, x + 42.0f, y, a * e0) + 24.0f;
  }
  snprintf(lin, sizeof lin, i18n("%d de %d"), k + 1, n);
  cbTexto(TXT_CB_24B, lin, NV_C_GLASS_FG_62, x, y, a * e0);
  { txt_cabe_bruta(TXT_CB_52B, extras_trailer_nome(k), GFX_TOK_BYTES(NV_C_GLASS_FG), 120.0f, 667.0f - CB_TOPO(52.0f, 1.05f) + cbTrocaDy(e1), 860.0f, 0.6f, a * e1); }
}
// A capsula em foco: a mesma para todos os videos, entao fica parada na troca.
static void cbTrCapsula(float a, float aCap, float escCap) {
  // Assistir com som: em foco. CB-08 (24/600, icone 34 a 20) e CF-15 (22/600,
  // icone 28 a 26).
  { const char *r = i18n("Assistir com som");
    int filme = !ehSerie();
    TxtEstilo er = filme ? TXT_CB_22B : TXT_CB_24B;
    float w = cbTrAssistirW(), h = 64.0f, s = escCap, xi = filme ? 26.0f : 20.0f, ti = filme ? 28.0f : 34.0f;
    GfxRect b = { 120.0f + w * (1.0f - s) * 0.5f, 754.0f + h * (1.0f - s) * 0.5f, w * s, h * s };   // CB-08 (20/12)
    float ac = a * aCap;
    if (ac > 0.002f) {
      cbCapsula(b, NV_C_GLASS_SEG_ON, ac);
      cbIcone("aj_play", b.x + xi * s, b.y + (h - ti) * 0.5f * s, ti * s, cbTinta(1.0f), ac);
      if (s > 0.995f) cbTexto(er, r, cbTinta(1.0f), b.x + (filme ? 66.0f : 64.0f), b.y + (filme ? 19.0f : 18.0f), ac);
    }
  }
}
// "Previa sem som" e a linha de andamento (CB-09), so com a previa tocando.
static void cbTrAvisoDesenhar(float a) {
  // CB-09: 24 depois de Assistir com som.
  float e = cbTrAviso, x = 120.0f + cbTrAssistirW() + 24.0f, y = 763.0f + (1.0f - e) * NV_MOTION_ENTER_DY, f = 0.0f;
  double d = video_duracao();
  if (a * e <= 0.002f) return;
  cbIcone("aj_volume-x", x, y + 1.0f, 32.0f, NV_C_GLASS_FG_88, a * e);
  cbTexto(TXT_CB_24B, i18n("Prévia sem som"), NV_C_GLASS_FG_88, x + 42.0f, y, a * e);
  if (d > 0.5) f = anim_clamp((float)(video_pos() / d), 0.0f, 1.0f);
  gfx_cor((GfxRect){ x, y + 42.0f, 225.0f, 4.0f }, 0.5f, GFX_TOK_RGB(NV_C_EO_PROGRESS_TRACK), GFX_TOK_A(NV_C_EO_PROGRESS_TRACK) * a * e);
  if (f > 0.0f) gfx_cor((GfxRect){ x, y + 42.0f, fmaxf(4.0f, 225.0f * f), 4.0f }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), a * e);
}
// "A seguir": os tres seguintes, 360 x 202, apagando para a direita.
static void cbTrFila(float a) {
  int n = extras_n_trailers(), i, i0 = (int)floorf(cbTrPos);
  cbTexto(TXT_CB_24B, i18n("A seguir"), NV_C_GLASS_FG_88, CB_TR_FILA_X, 586.0f, a * foco_vivo(&cbFoco[CB_TRAIL], 0, cbTrFoco + 1 < n));
  // Pela posicao da fila, e nao pelo foco: com a tecla presa ele vai na frente.
  for (i = i0 > 0 ? i0 : 0; i < n && i <= i0 + 5; i++) {
    static const float OP[4] = { 1.0f, 0.85f, 0.6f, 0.0f };
    float d = (float)i - cbTrPos - 1.0f, x = CB_TR_FILA_X + d * CB_TR_PASSO, op;
    const char *u = extras_trailer_miniatura(i);
    GLuint tex = u && u[0] && !tex_falhou(u) ? tex_obter(u) : 0;
    GfxRect r = { x, CB_TR_FILA_Y, 360.0f, 202.0f };
    int q = (int)floorf(d);
    if (d < -1.0f || d >= 3.0f || x > NV_TELA_W) continue;
    if (d < 0.0f) op = 1.0f + d;   // o que sai da fila para o foco apaga
    else { float t = d - (float)q; op = anim_mistura(OP[q > 3 ? 3 : q], OP[q + 1 > 3 ? 3 : q + 1], t); }
    if (op * a <= 0.002f) continue;
    { float f = u && u[0] ? arteChega(u, tex != 0) : 0.0f;
      if (f < 1.0f || !tex) cbPlaca(r, (float)NV_R_CARD, a * op * (tex ? focoPassoA(0, f) : 1.0f));
      if (tex) gfx_arte_cover(r, tex, tex_aspecto(u), (float)NV_R_CARD, 0, a * op * f); }
    txt_bloco_corta_bruto(TXT_CB_24B, extras_trailer_nome(i), GFX_TOK_BYTES(d < 0.5f ? NV_C_GLASS_FG : NV_C_GLASS_FG_88),
                          x, 852.0f, 360.0f, 35.0f, a * op, 2);
  }
}
// Partes da pagina com alfas proprios: na ida para a tela cheia saem em
// cascata (M-06) — fila, texto, capsula.
static void cbTrailersPartes(float aFila, float aTexto, float aCap, float escCap) {
  cbTrFila(aFila);
  cbTrocaPasso(&cbTrTxt, cbDt);
  if (cbTrTxt.sai > 0.0f && cbTrTxtDe >= 0) cbTrTexto(cbTrTxtDe, aTexto * cbTrTxt.sai, NULL);
  cbTrTexto(cbTrFoco, aTexto, &cbTrTxt);
  cbTrCapsula(aTexto, aCap, escCap);
  cbTrAvisoDesenhar(aTexto);
}
static void cbTrailers(float a) {
  float v = cbTrVolta;
  if (extras_n_trailers() < 1) return;
  if (cbTrFoco >= extras_n_trailers()) cbTrFoco = 0;
  cbTrPos = anim_mola2(&cbTrPosV, cbTrPos, (float)cbTrFoco, cbDt, NV_MOTION_GLIDE_W);
  if (fabsf(cbTrPos - (float)cbTrFoco) < 0.002f && fabsf(cbTrPosV) < 0.01f) cbTrPos = (float)cbTrFoco;
  cbTrailersPartes(a * anim_atraso(v * 0.495f, 1, NV_MOTION_STAGGER_MS, NV_MOTION_EXIT_MS),
                   a * anim_atraso(v * 0.495f, 2, NV_MOTION_STAGGER_MS, NV_MOTION_EXIT_MS), 1.0f, 1.0f);
}
// CB-10: a tela cheia. Nos primeiros ~900 ms a pagina sai por cima do video
// (cascata, veus abrindo, a capsula afunda) e a linha de andamento desce e
// vira a barra do player; os controles ficam $motion-osd-ms e somem.
static int cbTrailerCheia(void) {
  Uint32 agora = SDL_GetTicks();
  float dt, t, aOsd, sai, ent;
  GfxRect barra;
  double d = video_duracao();
  float f = 0.0f;
  if (!cbAtivo() || !cbTrDono) return 0;
  dt = cbTrCheiaQuadro ? (float)(agora - cbTrCheiaQuadro) / 1000.0f : 0.0f;
  if (dt > 0.1f) dt = 0.1f;
  cbTrCheiaQuadro = agora;
  cbDt = dt;
  t = (float)(agora - cbTrCheiaEm) / 1000.0f;
  // A pagina sai: topo, fila e titulo em cascata; veus abrem.
  if (!anim_politica_reduzida && t < 0.9f) {
    float veu = 1.0f - anim_clamp(t / 0.9f, 0.0f, 1.0f);
    veu = veu * veu;
    cbVeus(CB_TRAIL, veu, 0);
    { float aTopo = 1.0f - anim_atraso(t, 0, NV_MOTION_STAGGER_MS * 3.0f, NV_MOTION_EXIT_MS);
      float aFila = 1.0f - anim_atraso(t, 1, NV_MOTION_STAGGER_MS * 3.0f, NV_MOTION_EXIT_MS);
      float aTxt  = 1.0f - anim_atraso(t, 2, NV_MOTION_STAGGER_MS * 3.0f, NV_MOTION_EXIT_MS);
      float afunda = anim_clamp((t - 0.135f) / 0.315f, 0.0f, 1.0f);
      cbTrAviso = 0.0f;
      cbTrailersPartes(aFila, aTxt, 1.0f - afunda, 1.0f - (1.0f - NV_MOTION_SHEET_SCALE) * fminf(afunda * 2.0f, 1.0f));
      cbLogo(aTopo); cbMenu(aTopo, dt); cbDica(cbProximaNome(), aTopo); }
  }
  // Controles: entram 495-900 ms, ficam $motion-osd-ms, saem em $motion-exit-ms.
  { int vis = (agora - cbTrCheiaEm) < (Uint32)(900 + NV_MOTION_OSD_MS) || trailer_osd_visivel();
    if (vis && t >= 0.495f) cbTrOsd = cbRampa(cbTrOsd, 1.0f, dt, 405.0f);
    else if (!vis) cbTrOsd = cbRampa(cbTrOsd, 0.0f, dt, NV_MOTION_EXIT_MS); }
  aOsd = cbTrOsd;
  // A linha da previa desce e vira a barra (90-900 ms, mola).
  if (t >= 0.09f) cbTrBarra = anim_mola2(&cbTrBarraV, cbTrBarra, 1.0f, dt, NV_MOTION_GLIDE_W);
  ent = anim_politica_reduzida ? 1.0f : anim_clamp(cbTrBarra, 0.0f, 1.2f);
  sai = anim_clamp(ent, 0.0f, 1.0f);
  barra = (GfxRect){ anim_mistura(438.0f, 120.0f, ent), anim_mistura(805.0f, 996.0f, ent),
                     anim_mistura(225.0f, 1680.0f, ent), anim_mistura(4.0f, 8.0f, sai) };
  {
    float aBar = t < 0.9f ? 1.0f : aOsd;
    float ab = aOsd;
    if (aBar > 0.002f) {
      { float pos[2] = { 0.0f, 1.0f };
        unsigned cor[2] = { cbAlfa(CB_S00, aBar), cbAlfa(CB_S65, aBar) };
        gfx_degrade((GfxRect){ 0, 780.0f, NV_TELA_W, 300.0f }, 0, 0, 2, pos, cor); }
      if (d > 0.5) f = anim_clamp((float)(trailer_posicao() / d), 0.0f, 1.0f);
      gfx_cor(barra, 0.5f, GFX_TOK_RGB(NV_C_EO_PROGRESS_TRACK), GFX_TOK_A(NV_C_EO_PROGRESS_TRACK) * aBar);
      if (f > 0.0f) gfx_cor((GfxRect){ barra.x, barra.y, fmaxf(barra.h, barra.w * f), barra.h }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), aBar);
      if (sai > 0.98f) gfx_cor((GfxRect){ barra.x + barra.w * f - 11.0f, barra.y + barra.h * 0.5f - 11.0f, 22.0f, 22.0f },
                               0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), aBar);
    }
    if (ab > 0.002f) {
      float dy = (1.0f - ab) * NV_MOTION_ENTER_DY;
      const char *som = trailer_com_som() ? i18n("Com som") : i18n("Sem som");
      float ws = cbTextoLarg(TXT_CB_28B, som);
      cbIcone("aj_clapperboard", 120.0f, 931.0f + dy, 32.0f, NV_C_GLASS_FG, ab);
      { TxtLinha l = txt_linha_corta_bruta(TXT_CB_28B, extras_trailer_nome(cbTrFoco), GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 1200.0f);
        txt_desenhar_alpha(l, 162.0f, 930.0f + dy, ab); }
      cbIcone(trailer_com_som() ? "aj_volume-2" : "aj_volume-x", 1800.0f - ws - 42.0f, 931.0f + dy, 32.0f, NV_C_GLASS_FG, ab);
      cbTexto(TXT_CB_28B, som, NV_C_GLASS_FG, 1800.0f - ws, 930.0f + dy, ab);
    }
  }
  return 1;
}

// ---- Musica (CB-11 u2h42; modal CB-12/13 em musicaui.c, M-07) ---------------
// A capa em foco, a faixa que toca (previa de 30 s, pelo album a partir dela),
// os controles ← → (Anterior, Pausar, Proxima, Ver faixas, Ouca no Apple
// Music) e "A seguir". A previa comeca com o foco parado $motion-dwell-ms;
// sair da secao para (detail_atualizar: foco.fileira deixa SEC_MUSICAS).
// Ouca no Apple Music: sem app da TV, o modal abre com o QR do album (CB-13).
#define CB_MU_CAPA ((GfxRect){ 120.0f, 356.0f, 480.0f, 480.0f })
static int   cbMuFoco = 1, cbMuFaixa, cbMuTentou;
static float cbMuPos, cbMuPosV;      // a fila "A seguir" rola por aqui
static int cbMuAlbum(MusAlbum *al) { return musEstadoAtual(al) == MUS_PRONTO && al->n > 0; }
static void cbMuTocar(int faixa) {
  static MusAlbum al;
  const CatItem *ci = cat_item(idx);
  if (!ci || !cbMuAlbum(&al)) return;
  if (faixa < 0) faixa = 0;
  if (faixa >= al.n) faixa = al.n - 1;
  cbMuFaixa = faixa;
  musicaui_preparar_previa();
  (void)musicaui_previa_album(&al, ci->imdb, musTemp(), faixa);
}
static void cbMuAbrirModal(int qr) {
  static MusAlbum al;
  const CatItem *ci = cat_item(idx);
  if (!ci || !cbMuAlbum(&al)) return;
  musicaui_origem(CB_MU_CAPA);
  musicaui_abrir(&al, ci->imdb, ci->titulo, atoi(ci->meta), musTemp());
  musicaui_estilo_cb(1);
  if (qr) musicaui_mostrar_qr();
}
static int cbMuTecla(SDL_Keycode k, int ok) {
  static MusAlbum al;
  int n = cbMuAlbum(&al) ? al.n : 0, atual = musicaui_previa_atual();
  if (k == SDLK_LEFT) { if (cbMuFoco > 0) { cbMuFoco--; return 1; } return 0; }
  if (k == SDLK_RIGHT) { if (cbMuFoco < 4) { cbMuFoco++; return 1; } return 0; }
  if (ok != 2) return ok ? 1 : 0;
  if (atual >= 0) cbMuFaixa = atual;
  cbMuTentou = 1;
  switch (cbMuFoco) {
    case 0: if (cbMuFaixa > 0) cbMuTocar(cbMuFaixa - 1); else cbMuTocar(0); break;
    case 1:
      if (atual >= 0) musicaui_previa_pausar(!musicaui_previa_pausada());
      else cbMuTocar(cbMuFaixa);
      break;
    case 2: if (cbMuFaixa + 1 < n) cbMuTocar(cbMuFaixa + 1); break;
    case 3: cbMuAbrirModal(0); break;
    case 4: cbMuAbrirModal(1); break;
  }
  return 1;
}
static void cbMuFundo(float a) {
  static MusAlbum al;
  static GLuint tex;
  static char de[600];
  static const GfxRect cx = { -60, 176, 840, 840 };
  static const float op = 0.75f;
  if (!cbMuAlbum(&al)) return;
  if (al.capa[0] && strcmp(de, al.capa) && cbCampoGerar(&tex, al.capa, &cx, &op, 1, 0)) snprintf(de, sizeof de, "%s", al.capa);
  if (tex && !strcmp(de, al.capa)) gfx_arte_cover((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, tex, 16.0f / 9.0f, 0, 0, a);
}
// Onda ilustrativa da previa: barras de 4 px a cada 8, alturas fixas por
// faixa (semente do nome), a parte tocada em $glass-fg e o resto em -32.
static void cbMuOnda(const char *semente, float f, float a) {
  static float barra[171];   // na troca de faixa as barras vao de uma onda a outra
  static unsigned visto;
  int nasce = anim_dt_quadro <= 0.0f || anim_quadro_id - visto > FOCO_VIVO_VAO;
  unsigned h = 2166136261u;
  const char *c;
  float x0 = 216.0f, w = 1368.0f, x;
  int i = 0;
  visto = anim_quadro_id;
  for (c = semente; c && *c; c++) h = (h ^ (unsigned char)*c) * 16777619u;
  for (x = x0; x + 4.0f <= x0 + w && i < 171; x += 8.0f, i++) {
    float r, alt;
    h = h * 1664525u + 1013904223u;
    r = (float)((h >> 8) & 0xFFFF) / 65535.0f;
    alt = 10.0f + 38.0f * r * (0.65f + 0.35f * sinf((float)i * 0.21f));
    if (alt > 48.0f) alt = 48.0f;
    alt = barra[i] = nasce ? alt : anim_mola(barra[i], alt, cbDt, NV_MOTION_GLIDE_W);
    gfx_cor((GfxRect){ x, 896.0f - alt * 0.5f, 4.0f, alt }, 2.0f / alt,
            GFX_TOK_RGB(x < x0 + w * f ? NV_C_GLASS_FG : NV_C_GLASS_FG_32),
            GFX_TOK_A(x < x0 + w * f ? NV_C_GLASS_FG : NV_C_GLASS_FG_32) * a);
  }
}
#define CB_MU_CTRL_Y 752.0f
static float cbMuF(int i) { return foco_vivo(&cbMuFoco, i, cbMuFoco == i); }
static void cbMuBotao(int i, const char *ico, float x, float y, float w, float t, float a) {
  GfxRect r = { x, y, w, 64.0f };
  cbCapsulaF(r, cbMuF(i), a);
  if (ico) cbIcone(ico, w > 64.0f ? x + 20.0f : x + (64.0f - t) * 0.5f, y + (64.0f - t) * 0.5f, t, cbTinta(cbMuF(i)), a);
}
static void cbMusica(float a) {
  static MusAlbum al;
  const CatItem *ci = cat_item(idx);
  int atual, i, toca;
  char lin[96];
  float x, f = 0.0f;
  GLuint capa;
  // CF-16: no filme o bloco da faixa fica 34 acima e a fila 23 acima da CB-11,
  // e Ver faixas usa o botao de 22.
  int filme = !ehSerie();
  float ySub = filme ? -34.0f : 0.0f, yFila = filme ? -23.0f : 0.0f, yC = CB_MU_CTRL_Y + ySub;
  if (!ci || !cbMuAlbum(&al)) return;
  // A previa comeca com o foco parado.
  if (!cbMuTentou && cbRelogio * 1000.0f >= (float)NV_MOTION_DWELL_MS && !musicaui_visivel()) {
    cbMuTentou = 1;
    cbMuTocar(cbMuFaixa);
  }
  atual = musicaui_previa_atual();
  if (atual >= 0) cbMuFaixa = atual;
  if (cbMuFaixa >= al.n) cbMuFaixa = 0;
  toca = atual >= 0 && !musicaui_previa_pausada();
  // Capa em foco.
  capa = tex_obter_larg(al.capa, 480.0f);
  if (!musicaui_visivel()) {
    gfx_sombra_caixa(CB_MU_CAPA, (float)NV_R_CARD, 0.0f, 16.0f, 40.0f, cbAlfa(NV_C_FLOW00_SHADOW, a));
    { float f = arteChega(al.capa, capa != 0);
      if (f < 1.0f || !capa) cbPlaca(CB_MU_CAPA, (float)NV_R_CARD, capa ? a * focoPassoA(0, f) : a);
      if (capa) gfx_arte_cover(CB_MU_CAPA, capa, 1.0f, (float)NV_R_CARD, 0, a * f); }
  }
  // Faixa: posicao e compositor, nome, album.
  x = 656.0f;
  snprintf(lin, sizeof lin, i18n("Faixa %d de %d"), cbMuFaixa + 1, al.n);
  cbIcone("aj_music", x, 581.0f + ySub, 32.0f, NV_C_GLASS_FG_88, a);
  { static CbTxt v; x += 42.0f + cbTextoVivo(&v, TXT_CB_24B, lin, NV_C_GLASS_FG_88, x + 42.0f, 583.0f + ySub, 0.0f, 0, a) + 24.0f; }
  { static CbTxt v;
    const char *art = al.faixa[cbMuFaixa].artista[0] ? al.faixa[cbMuFaixa].artista : al.artista;
    cbTextoVivo(&v, TXT_CB_24B, art, NV_C_GLASS_FG_62, x, 583.0f + ySub, 1369.0f - x, 0, a); }
  { static CbTroca tr = CB_TROCA_PRONTA;   // o nome encolhe para caber: guarda a faixa, nao o texto
    static int de = -1, na = -1;
    static unsigned visto;
    if (anim_dt_quadro <= 0.0f || anim_quadro_id - visto > FOCO_VIVO_VAO) { tr = (CbTroca)CB_TROCA_PRONTA; na = cbMuFaixa; cbMuPos = (float)cbMuFaixa; cbMuPosV = 0.0f; }
    else if (na != cbMuFaixa) { if (cbTrocaVai(&tr)) de = na; na = cbMuFaixa; }
    visto = anim_quadro_id;
    cbTrocaPasso(&tr, cbDt);
    cbMuPos = anim_mola2(&cbMuPosV, cbMuPos, (float)cbMuFaixa, cbDt, NV_MOTION_GLIDE_W);
    if (fabsf(cbMuPos - (float)cbMuFaixa) < 0.002f) cbMuPos = (float)cbMuFaixa;
    if (tr.sai > 0.0f && de >= 0 && de < al.n)
      txt_cabe_bruta(TXT_CB_52B, al.faixa[de].titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 656.0f, 623.0f + ySub - CB_TOPO(52.0f, 1.05f), 713.0f, 0.6f, a * tr.sai);
    txt_cabe_bruta(TXT_CB_52B, al.faixa[cbMuFaixa].titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 656.0f, 623.0f + ySub - CB_TOPO(52.0f, 1.05f), 713.0f, 0.6f, a * tr.ent); }
  // CB-11 (20/12): album a 688 em 24/500, controles a 752.
  cbIcone("aj_circle-dot", 656.0f, 688.0f + ySub, 32.0f, NV_C_GLASS_FG_88, a);
  { TxtLinha l = txt_linha_corta_bruta(TXT_CB_24M, al.titulo, GFX_TOK_BYTES(NV_C_GLASS_FG_88), 255, 671.0f);
    txt_desenhar_alpha(l, 698.0f, 690.0f + ySub, a * GFX_TOK_A(NV_C_GLASS_FG_88)); }
  // Controles.
  cbMuBotao(0, "aj_skip-back", 656.0f, yC, 64.0f, 28.0f, a);
  { float t = foco_vivo(&cbMuTentou, 0, toca);
    unsigned tinta = cbTinta(cbMuF(1));
    cbMuBotao(1, NULL, 736.0f, yC, 64.0f, 36.0f, a);
    cbIcone("aj_play", 750.0f, yC + 14.0f, 36.0f, tinta, a * (1.0f - t));
    cbIcone("aj_pause", 750.0f, yC + 14.0f, 36.0f, tinta, a * t); }
  cbMuBotao(2, "aj_skip-forward", 816.0f, yC, 64.0f, 28.0f, a);
  { float w;
    if (filme) w = cbAcaoP(896.0f, yC, "aj_list-music", i18n("Ver faixas"), cbMuF(3), a);
    else {
      w = 62.0f + cbTextoLarg(TXT_CB_24B, i18n("Ver faixas")) + 28.0f;
      cbMuBotao(3, "aj_list-music", 896.0f, yC, w, 32.0f, a);
      cbTexto(TXT_CB_24B, i18n("Ver faixas"), cbTinta(cbMuF(3)), 958.0f, yC + 18.0f, a);
    }
    { const char *m = extras_caminho_marca_nome("apple-music-ouca");
      GLuint t = m[0] ? tex_obter(m) : 0;
      float asp = t ? tex_aspecto(m) : 4.64f, bw = 40.0f * (asp > 0 ? asp : 4.64f), bx = 896.0f + w + 16.0f;
      if (tintafoco_contraste(NV_C_ACCENT_INK) >= 3.0f) cbMuBotao(4, NULL, bx, yC, bw + 46.0f, 0, a);
      else {   // o selo da Apple e branco: sobre acento claro o foco fica no aro
        GfxRect b = { bx, yC, bw + 46.0f, 64.0f };
        float ar, ag, ab;
        ajustes_acento(&ar, &ag, &ab);
        cbCapsula(b, NV_C_GLASS_CHIP, a);
        gfx_anel(b, 0.5f, NV_FOCUS_RING_W, ar, ag, ab, a * cbMuF(4));
      }
      if (t && a > 0.002f) {
        gfx_tex_aspect_atual = 0.0f;
        gfx_rect((GfxRect){ bx + 20.0f, yC + 12.0f, bw, 40.0f }, t, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, a);
      }
    } }
  // A seguir: as tres seguintes; a fila sobe quando a faixa anda.
  cbTexto(TXT_CB_24B, i18n("A seguir"), NV_C_GLASS_FG_88, 1440.0f, 606.0f + yFila, a * foco_vivo(&cbMuTentou, 1, cbMuFaixa + 1 < al.n));
  for (i = (int)floorf(cbMuPos); i < al.n && i <= (int)floorf(cbMuPos) + 4; i++) {
    static const float OP[4] = { 1.0f, 0.85f, 0.6f, 0.0f };
    float lugar = (float)i - cbMuPos - 1.0f;   // 0 = a primeira da fila
    int k = i, seg, q = (int)floorf(lugar);
    float y = 659.0f + yFila + 60.0f * lugar, ai, wd = 0.0f;
    if (k < 0 || lugar <= -1.0f || lugar >= 3.0f) continue;
    seg = al.faixa[k].dur;
    ai = a * (lugar < 0.0f ? anim_clamp(1.0f + lugar * 2.0f, 0.0f, 1.0f) : anim_mistura(OP[q], OP[q + 1], lugar - (float)q));
    char num[8], d[16] = "";
    { const char *ar = al.faixa[k].artista;
      if (ar[0] && strcmp(ar, al.artista)) y -= 8.0f; }   // a linha dupla sobe inteira (CF-16)
    snprintf(num, sizeof num, "%d", k + 1);
    cbTexto(TXT_CB_24M, num, NV_C_GLASS_FG_62, 1440.0f, y, ai);
    if (seg > 0) { snprintf(d, sizeof d, "%d:%02d", seg / 60, seg % 60); wd = cbTextoLarg(TXT_CB_24M, d);
                   cbTexto(TXT_CB_24M, d, NV_C_GLASS_FG_62, 1800.0f - wd, y, ai); }
    // CF-16: faixa de outro artista (Summer Wind, Frank Sinatra) leva o nome
    // dele embaixo, 22/500; o titulo sobe 8 para a linha dupla caber no passo.
    { const char *ar = al.faixa[k].artista;
      int outro = ar[0] && strcmp(ar, al.artista);
      TxtLinha l = txt_linha_corta_bruta(TXT_CB_24B, al.faixa[k].titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 1800.0f - wd - 16.0f - 1488.0f);
      txt_desenhar_alpha(l, 1488.0f, y, ai);
      if (outro) {
        TxtLinha la = txt_linha_corta_bruta(TXT_CB_22M, ar, GFX_TOK_BYTES(NV_C_GLASS_FG_88), 255, 1800.0f - 1488.0f);
        txt_desenhar_alpha(la, 1488.0f, y + 31.0f, ai * GFX_TOK_A(NV_C_GLASS_FG_88));
      } }
  }
  // Andamento da previa: tempo, onda, "Previa · 0:30".
  if (atual >= 0) { double p = musicaui_previa_pos(); f = anim_clamp((float)(p / 30.0), 0.0f, 1.0f); }
  snprintf(lin, sizeof lin, "%d:%02d", (int)(f * 30.0f) / 60, (int)(f * 30.0f) % 60);
  cbTexto(TXT_CB_24B, lin, NV_C_GLASS_FG, 120.0f, 879.0f, a);
  cbMuOnda(al.faixa[cbMuFaixa].titulo, f, a);
  { const char *pr = i18n("Prévia  ·  0:30");
    cbTexto(TXT_CB_24M, pr, NV_C_GLASS_FG_62, 1800.0f - cbTextoLarg(TXT_CB_24M, pr), 879.0f, a); }
}

// ---- acoes em capsula de vidro (Resenhas, Citacoes, Detalhes) ---------------
// 64 de altura: icone 32 a 20 da borda, rotulo 10 depois, 30 de folga no fim.
// Em foco $glass-seg-on, em repouso $glass-chip. `esc` afunda a capsula no OK.
static float cbAcaoW(const char *rot) { return 20.0f + 32.0f + 10.0f + cbTextoLarg(TXT_CB_24B, rot) + 30.0f; }
static float cbAcao(float x, float y, const char *ico, const char *rot, float foco, float esc, float a) {
  float w = cbAcaoW(rot), h = 64.0f;
  GfxRect b = { x + w * (1.0f - esc) * 0.5f, y + h * (1.0f - esc) * 0.5f, w * esc, h * esc };
  unsigned tinta = cbTinta(foco);
  if (a <= 0.002f) return w;
  cbCapsulaF(b, foco, a);
  cbIcone(ico, b.x + 20.0f * esc, b.y + 16.0f * esc, 32.0f * esc, tinta, a);
  if (esc > 0.995f) cbTexto(TXT_CB_24B, rot, tinta, b.x + 62.0f, b.y + 18.0f, a);
  return w;
}
// Botao 22/600 das pranchas de 20/12: 64 de alto, icone 28 a 26, rotulo a 66.
static float cbAcaoP(float x, float y, const char *ico, const char *rot, float foco, float a) {
  float w = 66.0f + cbTextoLarg(TXT_CB_22B, rot) + 32.0f;
  unsigned tinta = cbTinta(foco);
  if (a <= 0.002f) return w;
  cbCapsulaF((GfxRect){ x, y, w, 64.0f }, foco, a);
  cbIcone(ico, x + 26.0f, y + 18.0f, 28.0f, tinta, a);
  cbTexto(TXT_CB_22B, rot, tinta, x + 66.0f, y + 19.0f, a);
  return w;
}
// Tempo desde a troca de item, em segundos (Resenhas e Citacoes).
static float cbTrocaT(float *t) { *t += cbDt; return *t; }

// ---- Resenhas (CB-14, CF-17; CB-28 em lista) --------------------------------
// A resenha em foco no pe da cena: quem escreveu, a nota e a data; o trecho em
// 40/500; Ler resenha, Util, Escrever e Ver todas; a proxima, com o nome e a
// nota, na ponta direita. ← → andam nas acoes; OK na proxima troca de resenha, e
// Esquerda na primeira acao volta a anterior (M-08).
static int   cbReFoco, cbReAcao, cbReDe = -1, cbReDir;
static float cbReT = 10.0f, cbReX, cbReXV;
static CbTroca cbReTxt = CB_TROCA_PRONTA;
enum { CB_RE_LER, CB_RE_UTIL, CB_RE_ESCREVER, CB_RE_TODAS, CB_RE_PROXIMA };
static void cbReIr(int d);
enum { CB_RW_NADA = 0, CB_RW_LER, CB_RW_ESCREVER };
static void cbRwAbrir(int qual);
static void cbRwCurtir(int i);
static int cbRwCurtidas(int i);
static void cbFoAbrir(int qual);
static int cbVoltar(SDL_Keycode k, const SDL_Event *e);
// Outra resenha: o texto entra pelo lado da tecla (120 px) enquanto o antigo sai.
static void cbReIr(int d) {
  if (cbTrocaVai(&cbReTxt)) { cbReDe = cbReFoco; cbReX = (float)d * 120.0f; cbReXV = 0.0f; }
  cbReFoco += d; cbReDir = d; cbReT = 0.0f;
}
static int cbReTecla(SDL_Keycode k, int ok) {
  int n = extras_n_comentarios(), ult;
  if (n < 1) return 0;
  if (cbReFoco >= n) cbReFoco = n - 1;
  ult = n < 2 ? CB_RE_ESCREVER : cbReFoco + 1 < n ? CB_RE_PROXIMA : CB_RE_TODAS;
  if (cbReAcao > ult) cbReAcao = ult;
  if (k == SDLK_LEFT || k == SDLK_RIGHT) {
    int d = k == SDLK_RIGHT ? 1 : -1;
    if (cbReAcao + d >= 0 && cbReAcao + d <= ult) { cbReAcao += d; return 1; }
    if (d > 0 || cbReFoco < 1) return 0;   // limite: bate
    cbReIr(-1);
    return 1;
  }
  if (ok != 2) return ok ? 1 : 0;
  switch (cbReAcao) {
    case CB_RE_LER:      cbRwAbrir(CB_RW_LER); break;
    case CB_RE_UTIL:     cbRwCurtir(cbReFoco); break;
    case CB_RE_ESCREVER: cbRwAbrir(CB_RW_ESCREVER); break;
    case CB_RE_TODAS:    cbFoAbrir(CB_RESEN); break;
    default:             cbReIr(1); if (cbReFoco + 1 >= n) cbReAcao = CB_RE_TODAS;
  }
  return 1;
}
// O rosto que o Trakt nao da: a inicial num disco.
static void cbInicial(const char *quem, float x, float y, float d, TxtEstilo est, float a) {
  char ini[8] = "?";
  TxtLinha l;
  if (a <= 0.002f) return;
  if (quem && quem[0]) { int n = 1; while (n < 6 && ((unsigned char)quem[n] & 0xC0) == 0x80) n++; snprintf(ini, sizeof ini, "%.*s", n, quem); }
  if (ini[0] >= 'a' && ini[0] <= 'z') ini[0] = (char)(ini[0] - 'a' + 'A');
  gfx_cor((GfxRect){ x, y, d, d }, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_393D47), a);
  l = txt_linha_bruta(est, ini, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  txt_desenhar_alpha(l, x + (d - (float)l.w) * 0.5f, y + (d - (float)l.h) * 0.5f, a);
}
// "26 de abril de 2022 · em inglês".
static void cbReQuando(int i, char *dst, size_t n) {
  const char *ling = extras_comentario_lingua(i);
  char data[64], nome[48];
  desc_data_extenso(extras_comentario_data(0, i), data, sizeof data);
  snprintf(dst, n, "%s", data);
  if (ling && ling[0]) {
    size_t k = strlen(dst);
    snprintf(nome, sizeof nome, "%s", i18n(ling_nome(ling)));
    if (nome[0] >= 'A' && nome[0] <= 'Z') nome[0] = (char)(nome[0] - 'A' + 'a');
    if (k && k + 5 < n) { snprintf(dst + k, n - k, " \xc2\xb7 "); k = strlen(dst); }
    snprintf(dst + k, n - k, i18n("em %s"), nome);
  }
}
static void cbReMeta(int i, float y, float a) {
  char lin[96];
  const char *quem = extras_comentario_usuario(i);
  int nota = extras_comentario_nota(i);
  float x = 180.0f;
  TxtLinha l;
  if (a <= 0.002f) return;
  cbInicial(quem, 120.0f, y, 44.0f, TXT_CB_22B, a);
  l = txt_linha_corta_bruta(TXT_CB_24B, quem && quem[0] ? quem : "Trakt", GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 360.0f);
  txt_desenhar_alpha(l, x, y + 8.0f, a);
  x += (float)l.w + 18.0f;
  if (nota > 0) {
    snprintf(lin, sizeof lin, i18n("%d de %d"), nota, 10);
    x += cbTexto(TXT_CB_24B, lin, NV_C_GLASS_FG, x, y + 8.0f, a) + 23.0f;
  }
  cbReQuando(i, lin, sizeof lin);
  cbTexto(TXT_CB_24M, lin, NV_C_GLASS_FG_66, x, y + 8.0f, a);
}
// "Útil · 124": a chave da leitura (tres espacos em volta do ponto) apertada.
static void cbReUtil(int i, char *dst, size_t n) {
  char *o = dst;
  const char *p;
  snprintf(dst, n, i18n("Útil   ·   %d"), cbRwCurtidas(i));
  for (p = dst; *p; p++) if (*p != ' ' || (o > dst && o[-1] != ' ')) *o++ = *p;
  *o = 0;
}
// CB-14 e CF-17: o trecho em ate 2 linhas de 1400. O que nao cabe fecha em
// palavra inteira com " […]" dentro das aspas. Uma passada so, somando palavras;
// quatro guardados (na troca o que sai e o que entra; na lista, outra largura).
#define CB_RE_TRK  (-0.5f)
#define CB_RE_LH   53.0f
#define CB_RE_PE   880.0f
static const char *cbReTrechoTexto(const char *t, TxtEstilo est, float larg, float trk, int linhas) {
  static struct { char ent[1400], sai[700]; int est; float larg; } mem[4];
  static int vez;
  static const char FIM[] = " [\xe2\x80\xa6]\xe2\x80\x9d";
  char plano[1390];
  size_t i = 0, k = 0, corte = 0;
  int m, lin = 1, coube = 1;
  float x, esp, fim, asp, quebra = larg * 1.01f;   // a largura soma as letras sem o kerning
  for (m = 0; m < 4; m++)
    if (mem[m].ent[0] && mem[m].est == (int)est && mem[m].larg == larg && !strncmp(t, mem[m].ent, sizeof mem[m].ent - 1)) return mem[m].sai;
  m = vez; vez = (vez + 1) % 4;
  snprintf(mem[m].ent, sizeof mem[m].ent, "%s", t); mem[m].est = (int)est; mem[m].larg = larg;
  // O trecho corre em linhas seguidas; os paragrafos ficam na leitura.
  for (; t[i] && k + 1 < sizeof plano; i++) {
    int branco = (unsigned char)t[i] <= ' ';
    if (branco && (!k || plano[k - 1] == ' ')) continue;
    plano[k++] = branco ? ' ' : t[i];
  }
  while (k && plano[k - 1] == ' ') k--;
  plano[k] = 0;
  esp = cbTrkLarg(est, " ", trk) + 2.0f * trk;
  fim = cbTrkLarg(est, FIM, trk) + trk;
  asp = cbTrkLarg(est, "\xe2\x80\x9d", trk) + trk;
  x = asp;   // a aspa que abre
  for (i = 0; i < k; ) {
    size_t n = strcspn(plano + i, " ");
    char pal[128];
    float w;
    if (n >= sizeof pal) { coube = 0; break; }
    snprintf(pal, sizeof pal, "%.*s", (int)n, plano + i);
    w = cbTrkLarg(est, pal, trk);
    if (i && x + esp + w > quebra) { lin++; x = w; } else x += (i ? esp : 0.0f) + w;
    if (lin > linhas) { coube = 0; break; }
    i += n;
    if (lin < linhas || x + fim <= larg) corte = i;
    if (i >= k && x + asp > larg && lin == linhas) coube = 0;
    while (plano[i] == ' ') i++;
  }
  if (coube && k + 8 < sizeof mem[m].sai) snprintf(mem[m].sai, sizeof mem[m].sai, "\xe2\x80\x9c%s\xe2\x80\x9d", plano);
  else if (corte && corte + 16 < sizeof mem[m].sai) {
    while (corte && strchr(",;:-", plano[corte - 1])) corte--;
    snprintf(mem[m].sai, sizeof mem[m].sai, "\xe2\x80\x9c%.*s%s", (int)corte, plano, FIM);
  } else snprintf(mem[m].sai, sizeof mem[m].sai, "\xe2\x80\x9c%.660s\xe2\x80\x9d", plano);   // escrita sem espacos: o bloco corta
  return mem[m].sai;
}
// Altura do trecho (com a = 0 so mede).
static float cbReTrecho(int i, float x, float y, TxtEstilo est, float larg, float lh, float trk, int linhas, float a) {
  const char *t = extras_comentario_texto(i);
  if (!t) return 0.0f;
  if (extras_comentario_spoiler(0, i))
    return txt_bloco_corta_bruto(est, i18n("Esta resenha conta partes da história. Abra a leitura para revelar."),
                                 GFX_TOK_BYTES(NV_C_GLASS_FG_62), x, y, larg, lh, a, linhas);
  return cbTrkBloco(est, cbReTrechoTexto(t, est, larg, trk, linhas), NV_C_GLASS_FG, x, y, larg * 1.01f, lh, trk, a, linhas);
}
static void cbReBloco(int i, float dx, float aMeta, float aTxt, float dyMeta) {
  float h = cbReTrecho(i, 120.0f, 0.0f, TXT_CB_40M, 1400.0f, CB_RE_LH, CB_RE_TRK, 2, 0.0f), y = CB_RE_PE - h;
  cbReMeta(i, y - 64.0f + dyMeta, aMeta);
  cbReTrecho(i, 120.0f + dx, y - CB_TOPO(40.0f, 1.32f) - 4.4f, TXT_CB_40M, 1400.0f, CB_RE_LH, CB_RE_TRK, 2, aTxt);
}
// Capsula de 60 (CB-14): icone 23 e rotulo 22/600.
static float cbReBotao(float x, const char *ico, const char *rot, int q, CbTxt *v, float a) {
  float w = 62.0f + cbTextoLarg(TXT_CB_22B, rot) + 28.0f, f = foco_vivo(&cbReAcao, q, cbReAcao == q);
  unsigned tinta = cbTinta(f);
  if (f > 0.0f) gfx_sombra_caixa((GfxRect){ x, 924.0f, w, 60.0f }, 30.0f, 0.0f, 6.0f, 22.0f, cbAlfa(NV_C_FLOW00_SHADOW, a * f));
  cbCapsulaF((GfxRect){ x, 924.0f, w, 60.0f }, f, a);
  cbIcone(ico, x + 28.0f, 942.5f, 23.0f, tinta, a);
  if (v) cbTextoVivo(v, TXT_CB_22B, rot, tinta, x + 62.0f, 940.5f, 0.0f, 0, a);
  else cbTexto(TXT_CB_22B, rot, tinta, x + 62.0f, 940.5f, a);
  return w + 14.0f;
}
static void cbResenhas(float a) {
  int n = extras_n_comentarios(), i;
  char rot[96];
  float x = 120.0f;
  if (n < 1) return;
  if (cbReFoco >= n) cbReFoco = n - 1;
  i = cbReFoco;
  cbTrocaT(&cbReT);
  cbTrocaPasso(&cbReTxt, cbDt);
  cbReX = anim_mola2(&cbReXV, cbReX, 0.0f, cbDt, NV_MOTION_GLIDE_W);
  if (cbReTxt.sai > 0.0f && cbReDe >= 0 && cbReDe < n) {
    float k = cbReTxt.sai, fora = anim_politica_reduzida ? 0.0f : -(float)cbReDir * 60.0f * (1.0f - k);
    cbReBloco(cbReDe, fora, a * k, a * k, 0.0f);
  }
  { float e = cbTrocaLinha(&cbReTxt, 0);
    cbReBloco(i, anim_politica_reduzida ? 0.0f : cbReX, a * e, a * cbTrocaLinha(&cbReTxt, 1), cbTrocaDy(e)); }
  x += cbReBotao(x, "aj_book-open", i18n("Ler resenha"), CB_RE_LER, NULL, a);
  { static CbTxt v;
    cbReUtil(i, rot, sizeof rot);
    x += cbReBotao(x, "aj_thumbs-up", rot, CB_RE_UTIL, &v, a); }
  x += cbReBotao(x, "aj_pencil", i18n("Escrever"), CB_RE_ESCREVER, NULL, a);
  if (n < 2) return;
  snprintf(rot, sizeof rot, i18n("Ver todas · %d"), n);
  cbReBotao(x, "aj_list", rot, CB_RE_TODAS, NULL, a);
  // A proxima e onde estamos, na ponta direita.
  { static CbTxt v;
    int de = 0, ate = n, k;
    float w;
    snprintf(rot, sizeof rot, i18n("%d de %d"), i + 1, n);
    w = cbTextoLarg(TXT_CB_19M, rot);
    cbTextoVivo(&v, TXT_CB_19M, rot, NV_C_GLASS_FG_66, 1800.0f, 884.0f, 0.0f, 1, a);
    if (n > 15) { de = i - 7; if (de < 0) de = 0; if (de > n - 15) de = n - 15; ate = de + 15; }
    x = 1800.0f - w - 14.0f;
    for (k = ate - 1; k >= de; k--) {
      float f = foco_vivo(&cbReFoco, k, k == i), ws = anim_mistura(16.0f, 32.0f, f);
      x -= ws;
      gfx_cor((GfxRect){ x, 894.0f, ws, 4.0f }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), anim_mistura(0.32f, 1.0f, f) * a);
      x -= 6.0f;
    } }
  { static CbTxt vq, vn;
    static char dono;
    static float w, aP;
    int nx = i + 1, tem = nx < n, nt;
    const char *q = tem ? extras_comentario_usuario(nx) : NULL;
    char nota[16] = "";
    float f = foco_vivo(&dono, 0, tem && cbReAcao == CB_RE_PROXIMA), alvo, wq;
    unsigned tinta = cbTinta(f), fraca = f > 0.5f ? cbTinta(f) : NV_C_GLASS_FG_66;
    aP = cbRampa(aP, tem ? 1.0f : 0.0f, cbDt, 160.0f);
    if (aP <= 0.002f) return;
    if (!q || !q[0]) q = "Trakt";
    nt = tem ? extras_comentario_nota(nx) : 0;
    if (nt > 0) snprintf(nota, sizeof nota, "%d/10", nt);
    wq = fminf(cbTextoLarg(TXT_CB_22B, q), 260.0f);
    alvo = 62.0f + wq + (nota[0] ? 12.0f + cbTextoLarg(TXT_CB_22M, nota) : 0.0f) + 56.0f;
    w = w <= 0.0f || anim_dt_quadro <= 0.0f ? alvo : anim_mola(w, alvo, cbDt, NV_MOTION_FOCUS_K);
    x = 1800.0f - w;
    a *= aP;
    cbCapsulaF((GfxRect){ x, 924.0f, w, 60.0f }, f, a);
    cbInicial(q, x + 10.0f, 934.0f, 40.0f, TXT_CB_18S, a);
    cbTextoVivo(&vq, TXT_CB_22B, q, tinta, x + 62.0f, 940.5f, 260.0f, 0, a);
    if (nota[0]) cbTextoVivo(&vn, TXT_CB_22M, nota, fraca, x + 62.0f + wq + 12.0f, 940.5f, 0.0f, 0, a);
    cbIcone("aj_chevron-right", 1800.0f - 44.0f, 942.0f, 24.0f, tinta, a); }
}

// ---- Resenhas · leitura (CB-14b A8Tl2, CF-17b R9cy40) e escrever (CB-14c
// ogBNu, CF-17c n5m1P) --------------------------------------------------------
// Camadas sobre a secao, com a arte dela e o veu de leitura. A leitura troca o
// leitor generico (sinopse_comentario) pela linguagem do Cinema B: autoria e
// nota a esquerda, o texto rolando a direita, Util e a proxima embaixo. ↑ ↓
// rolam uma linha por toque, ← → trocam de resenha, OK marca util (Trakt:
// /comments/<id>/like). Escrever publica um comentario publico no Trakt
// (minimo de 5 palavras) pelo celular (QR) ou pelo teclado da TV; a nota e
// opcional e vai para as avaliacoes (trakt_avaliar). Pedido do dono em
// 20/12/2026. Abrir: o veu escurece por $motion-veil-k e a pagina sobe
// $motion-enter-dy em anim_mola2.
#include "teclado.h"
#include "celular.h"
#include "celbotao.h"
enum { CB_RW_Z_NOTA = 0, CB_RW_Z_SPOILER, CB_RW_Z_ACOES };
#define CB_RW_LH 38.0f            // 24/400 em 1060: 76 para duas linhas
#define CB_RW_TOPO 150.0f
#define CB_RW_ALTURA 740.0f
static int   cbRw, cbRwSaindo;    // camada aberta; a que esta saindo
static float cbRwE, cbRwEV;       // entrada 0..1
static float cbRwRol, cbRwRolV, cbRwRolAlvo, cbRwAltTexto;
static int   cbRwRevela;          // spoiler revelado nesta resenha
static unsigned char cbRwCurtiu[64];
static int   cbRwZona, cbRwAcao, cbRwNota, cbRwSpoiler, cbRwTeclado, cbRwPublicando;
static int   cbRwCurtindo = -1;   // resenha cuja curtida espera o Trakt
static float cbRwCurtirSai;       // a nota cruza ao trocar de resenha
static char  cbRwTexto[CEL_CORPO_MAX];
static int   pediuContas;         // sem Trakt: abrir Ajustes › Contas (app.c)

static int cbRwTraktOk(void) {
  if (trakt_ativo()) return 1;
  // Sem conta ligada, o botao leva ao pareamento antes (prancha CB-14c).
  ilha_avisar("cb-resenha", ILHA_INFO, "aj_circle-alert",
              i18n("Ligue o Trakt para escrever e marcar resenhas"), 3200, 0);
  pediuContas = 1;
  return 0;
}
static void cbRwCelular(void) {
  if (celular_disponivel()) celular_abrir_digitar(i18n("Escrever resenha"));
}
static void cbRwAbrir(int qual) {
  if (qual == CB_RW_ESCREVER && !cbRwTraktOk()) return;
  cbRw = qual; cbRwSaindo = 0;
  if (cbRwE < 0.02f) { cbRwE = 0.0f; cbRwEV = 0.0f; }   // reaberta no meio da saida, segue da pose atual
  cbRwRol = cbRwRolV = cbRwRolAlvo = 0.0f; cbRwRevela = 0;
  if (qual == CB_RW_ESCREVER) {
    cbRwTexto[0] = 0; cbRwNota = 0; cbRwSpoiler = 0; cbRwPublicando = 0;
    cbRwZona = CB_RW_Z_ACOES; cbRwAcao = 0;
    trakt_resenha_estado_limpar();
    cbRwCelular();
  }
}
static void cbRwFechar(void) {
  if (cbRw == CB_RW_ESCREVER) {
    celular_fechar();
    if (cbRwTeclado && teclado_aberto()) teclado_fechar_imediato();
    cbRwTeclado = 0;
    memset(cbRwTexto, 0, sizeof cbRwTexto);
  }
  cbRwSaindo = cbRw; cbRw = CB_RW_NADA;
}
static int cbRwAberta(void) { return cbRw != CB_RW_NADA; }
static int cbRwCurtidas(int i) {
  return extras_comentario_curtidas(i) + (i >= 0 && i < 64 && cbRwCurtiu[i] ? 1 : 0);
}
static void cbRwCurtir(int i) {
  long long id = extras_comentario_id(i);
  if (i < 0 || i >= 64 || id <= 0 || cbRwCurtindo >= 0 || !cbRwTraktOk()) { anim_borda_bater(&cbBorda, (float)NV_MOTION_SHAKE_PX); return; }
  if (!trakt_resenha_curtir(id, !cbRwCurtiu[i])) { anim_borda_bater(&cbBorda, (float)NV_MOTION_SHAKE_PX); return; }
  // Otimista: o +1 aparece ja; uma falha do Trakt desfaz (cbRwPasso).
  cbRwCurtiu[i] = (unsigned char)!cbRwCurtiu[i];
  cbRwCurtindo = i;
}
static void cbRwTrocar(int d) {
  int n = extras_n_comentarios();
  if (cbReFoco + d < 0 || cbReFoco + d >= n) { anim_borda_bater(&cbBorda, d * (float)NV_MOTION_SHAKE_PX); return; }
  cbReIr(d);
  cbRwRol = cbRwRolV = cbRwRolAlvo = 0.0f; cbRwRevela = 0; cbRwCurtirSai = 1.0f;
}
static void cbRwPublicar(void) {
  const CatItem *ci = cat_item(idx);
  if (!ci || trakt_resenha_palavras(cbRwTexto) < TRAKT_RESENHA_MIN_PALAVRAS || cbRwPublicando || cbRwCurtindo >= 0) {
    anim_borda_bater(&cbBorda, (float)NV_MOTION_SHAKE_PX); return;
  }
  if (!cbRwTraktOk()) return;
  if (!trakt_resenha_publicar(ci->imdb, ci->tipo, cbRwTexto, cbRwSpoiler)) {
    ilha_avisar("cb-resenha", ILHA_ERRO, NULL, i18n("Não deu para publicar a resenha"), 3200, 0);
    return;
  }
  cbRwPublicando = 1;   // a nota so vai depois de o comentario ser aceito
}
// Cada quadro: teclado da TV, texto do celular e a resposta do Trakt.
static void cbRwPasso(float dt) {
  if (cbRwCurtindo >= 0) {
    int st = trakt_resenha_estado();
    if (st == TK_RESENHA_FALHA && cbRwCurtindo < 64) {
      cbRwCurtiu[cbRwCurtindo] = (unsigned char)!cbRwCurtiu[cbRwCurtindo];
      ilha_avisar("cb-resenha", ILHA_ERRO, NULL, i18n("Não deu para marcar a resenha como útil"), 3200, 0);
    }
    if (st != TK_RESENHA_ENVIANDO) { cbRwCurtindo = -1; trakt_resenha_estado_limpar(); }
  }
  if (cbRw != CB_RW_ESCREVER) return;
  if (cbRwTeclado) {
    if (teclado_aberto()) teclado_atualizar(dt, SDL_GetTicks());
    else {
      if (teclado_resultado() == TECLADO_PRONTO) snprintf(cbRwTexto, sizeof cbRwTexto, "%s", teclado_texto());
      cbRwTeclado = 0;
    }
  }
  { char buf[CEL_CORPO_MAX];
    if (celular_pegar(buf, sizeof buf)) {
      snprintf(cbRwTexto, sizeof cbRwTexto, "%s", buf);
      memset(buf, 0, sizeof buf);
      cbRwCelular();   // o token e de uso unico: o QR segue valendo com outro
    } }
  if (cbRwPublicando) {
    int st = trakt_resenha_estado();
    if (st == TK_RESENHA_OK) {
      const CatItem *ci = cat_item(idx);
      cbRwPublicando = 0;
      if (ci && cbRwNota > 0) trakt_avaliar(ci->imdb, ci->tipo, cbRwNota);
      ilha_avisar("cb-resenha", ILHA_OK, "aj_circle-check", i18n("Resenha publicada no Trakt"), 3200, 0);
      cbRwFechar();
    } else if (st == TK_RESENHA_FALHA) {
      cbRwPublicando = 0;
      ilha_avisar("cb-resenha", ILHA_ERRO, NULL, i18n("Não deu para publicar a resenha"), 3200, 0);
    }
  }
}
// Devolve 1 quando a tecla foi da camada (ou do teclado da TV aberto por ela).
static int cbRwEvento(const SDL_Event *e) {
  SDL_Keycode k;
  int ok;
  if (cbRwTeclado && teclado_aberto()) { teclado_evento(e); return 1; }
  if (!cbRwAberta() || !cbAtivo()) return 0;
  if (e->type == SDL_KEYUP) return 1;
  if (e->type != SDL_KEYDOWN) return 0;
  k = e->key.keysym.sym;
  ok = (k == SDLK_RETURN || k == SDLK_KP_ENTER) && !e->key.repeat;
  if (cbVoltar(k, e)) { cbRwFechar(); return 1; }
  if (cbRw == CB_RW_LER) {
    int i = cbReFoco;
    if (k == SDLK_LEFT || k == SDLK_RIGHT) cbRwTrocar(k == SDLK_RIGHT ? 1 : -1);
    else if (k == SDLK_UP || k == SDLK_DOWN) {
      float max = fmaxf(0.0f, cbRwAltTexto - CB_RW_ALTURA);
      float alvo = cbRwRolAlvo + (k == SDLK_DOWN ? CB_RW_LH : -CB_RW_LH);
      if (alvo < 0.0f || alvo > max + CB_RW_LH - 1.0f) anim_borda_bater(&cbBorda, 0.0f), cbBorda.alvo = 0.0f;
      cbRwRolAlvo = anim_clamp(alvo, 0.0f, max);
    } else if (ok) {
      if (extras_comentario_spoiler(0, i) && !cbRwRevela) cbRwRevela = 1;
      else cbRwCurtir(i);
    }
    return 1;
  }
  // Escrever: nota, spoiler e acoes de cima para baixo.
  if (k == SDLK_UP && cbRwZona > CB_RW_Z_NOTA) { cbRwZona--; return 1; }
  if (k == SDLK_DOWN && cbRwZona < CB_RW_Z_ACOES) { cbRwZona++; return 1; }
  if (k == SDLK_UP || k == SDLK_DOWN) { anim_borda_bater(&cbBorda, 0.0f); cbBorda.alvo = 0.0f; return 1; }
  if (cbRwZona == CB_RW_Z_NOTA) {
    if (k == SDLK_LEFT) { if (cbRwNota > 1) cbRwNota--; else if (cbRwNota == 0) cbRwNota = 1; else anim_borda_bater(&cbBorda, -(float)NV_MOTION_SHAKE_PX); }
    else if (k == SDLK_RIGHT) { if (cbRwNota < 10) cbRwNota = cbRwNota ? cbRwNota + 1 : 1; else anim_borda_bater(&cbBorda, (float)NV_MOTION_SHAKE_PX); }
    else if (ok && cbRwNota) cbRwNota = 0;   // OK na nota marcada a desmarca: a nota e opcional
    return 1;
  }
  if (cbRwZona == CB_RW_Z_SPOILER) { if (ok) cbRwSpoiler = !cbRwSpoiler; return 1; }
  if (k == SDLK_LEFT || k == SDLK_RIGHT) {
    int d = k == SDLK_RIGHT ? 1 : -1;
    if (cbRwAcao + d < 0 || cbRwAcao + d > 2) anim_borda_bater(&cbBorda, d * (float)NV_MOTION_SHAKE_PX);
    else cbRwAcao += d;
    return 1;
  }
  if (ok) {
    if (cbRwAcao == 0) {
      teclado_abrir_f06(i18n("Escrever resenha"), "Publica na sua conta do Trakt, em público. Mínimo de 5 palavras.",
                        TECLADO_F06_CHARS_MAX, NULL, cbRwTexto);
      teclado_aceitar_utf8(1);
      cbRwTeclado = 1;
    } else if (cbRwAcao == 1) cbRwPublicar();
    else cbRwFechar();
  }
  return 1;
}

// Capsula de comando (22/600, icone 28, 26 a esquerda e 32 a direita).
static float cbRwBotaoW(const char *ico, const char *rot, int setaDepois) {
  return 26.0f + (ico ? 28.0f + (float)NV_SP_BUTTONS : 0.0f) + cbTextoLarg(TXT_CB_22B, rot) +
         (setaDepois ? (float)NV_SP_BUTTONS + 28.0f : 0.0f) + 32.0f;
}
static float cbRwBotao(float x, float y, const char *ico, const char *rot, int seta, float f, float op, float a) {
  float w = cbRwBotaoW(ico, rot, seta), tx = x + 26.0f;
  if (a <= 0.002f) return w;
  if (f > 0.0f) gfx_sombra_caixa((GfxRect){ x, y, w, 64.0f }, 32.0f, 0.0f, 6.0f, 22.0f, cbAlfa(NV_C_VEU_TELA_VIDRO, a * f));
  cbCapsulaF((GfxRect){ x, y, w, 64.0f }, f, a * op);
  { unsigned cor = tintaviva(NV_C_GLASS_FG, NV_C_ACCENT_INK, f);
    if (ico) { cbIcone(ico, tx, y + 18.0f, 28.0f, cor, a * op); tx += 28.0f + (float)NV_SP_BUTTONS; }
    tx += cbTexto(TXT_CB_22B, rot, cor, tx, y + 19.0f, a * op);
    if (seta) cbIcone("aj_chevron-right", tx + (float)NV_SP_BUTTONS, y + 18.0f, 28.0f, cor, a * op); }
  return w;
}
static float cbRwLinhaIcone(const char *ico, const char *txt, float y, float a) {
  cbIcone(ico, 120.0f, y, 28.0f, NV_C_GLASS_FG_62, a);
  cbTexto(TXT_CB_22M, txt, NV_C_GLASS_FG_88, 160.0f, y + 1.0f, a);
  return 28.0f;
}
// Autoria, data, idioma, nota, util e respostas (coluna de 400 em x 120).
static void cbRwAutoria(int i, float dy, float a) {
  const char *quem = extras_comentario_usuario(i), *ling = extras_comentario_lingua(i);
  char lin[128], ini[8] = "?";
  float y = CB_RW_TOPO + dy;
  int nota = extras_comentario_nota(i), resp = extras_comentario_respostas(0, i);
  if (a <= 0.002f) return;
  if (quem && quem[0]) { int n = 1; while (quem[n] && ((unsigned char)quem[n] & 0xC0) == 0x80) n++; snprintf(ini, sizeof ini, "%.*s", n, quem); }
  if (ini[0] >= 'a' && ini[0] <= 'z') ini[0] = (char)(ini[0] - 'a' + 'A');
  gfx_cor((GfxRect){ 120.0f, y, 72.0f, 72.0f }, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_393D47), a);
  cbTexto(TXT_CB_32B, ini, NV_C_GLASS_FG, 156.0f - cbTextoLarg(TXT_CB_32B, ini) * 0.5f, y + 17.0f, a);
  { TxtLinha l = txt_linha_corta_bruta(TXT_CB_24B, quem ? quem : "", GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 310.0f);
    txt_desenhar_alpha(l, 210.0f, y + 7.0f, a); }
  cbTexto(TXT_CB_22M, i18n("Resenha no Trakt"), NV_C_GLASS_FG_62, 210.0f, y + 38.0f, a);
  y += 72.0f + 20.0f + 8.0f;
  desc_data_extenso(extras_comentario_data(0, i), lin, sizeof lin);
  if (lin[0]) { cbRwLinhaIcone("aj_calendar", lin, y, a); y += 28.0f + 10.0f; }
  if (ling && ling[0]) {
    char nome[48];
    snprintf(nome, sizeof nome, "%s", i18n(ling_nome(ling)));
    if (nome[0] >= 'A' && nome[0] <= 'Z') nome[0] = (char)(nome[0] - 'A' + 'a');
    snprintf(lin, sizeof lin, i18n("Em %s, no original"), nome);
    cbRwLinhaIcone("aj_languages", lin, y, a); y += 28.0f + 10.0f;
  }
  y += 8.0f - 10.0f + 20.0f;
  gfx_cor((GfxRect){ 120.0f, y, 400.0f, 1.0f }, 0, GFX_TOK_RGB(NV_C_EO_CHIP_ON), GFX_TOK_A(NV_C_EO_CHIP_ON) * a);
  y += 1.0f + 20.0f;
  if (nota > 0) {
    char num[8];
    float wn;
    snprintf(num, sizeof num, "%d", nota);
    wn = cbTexto(TXT_CB_112B, num, NV_C_GLASS_FG, 120.0f, y - CB_TOPO(112.0f, 1.0f), a * (1.0f - cbRwCurtirSai));
    cbTexto(TXT_CB_32S, "/10", NV_C_GLASS_FG_62, 120.0f + wn + 4.0f, y + 61.0f, a * (1.0f - cbRwCurtirSai));
    y += 112.0f + 20.0f;
    snprintf(lin, sizeof lin, i18n("nota de %s"), quem ? quem : "");
    { TxtLinha l = txt_linha_corta_bruta(TXT_CB_22M, lin, GFX_TOK_BYTES(NV_C_GLASS_FG_62), 255, 400.0f);
      txt_desenhar_alpha(l, 120.0f, y, a * GFX_TOK_A(NV_C_GLASS_FG_62)); }
    y += 27.0f + 20.0f;
  }
  y += 12.0f;
  snprintf(lin, sizeof lin, i18n("%d acharam útil"), cbRwCurtidas(i));
  cbRwLinhaIcone("aj_thumbs-up", lin, y, a); y += 28.0f + 10.0f;
  if (resp > 0) {
    snprintf(lin, sizeof lin, resp == 1 ? i18n("1 resposta") : i18n("%d respostas"), resp);
    cbRwLinhaIcone("aj_message-circle", lin, y, a);
  }
}
// O texto da resenha em paragrafos (20 entre eles); devolve a altura total.
static float cbRwTextoDesenhar(int i, float x, float y, float a) {
  const char *t = extras_comentario_texto(i), *p;
  float y0 = y;
  char par[1600];
  if (!t) return 0.0f;
  for (p = t; *p;) {
    const char *f = strchr(p, '\n');
    size_t n = f ? (size_t)(f - p) : strlen(p);
    if (n >= sizeof par) n = sizeof par - 1;
    memcpy(par, p, n); par[n] = 0;
    { char *q = par; while (*q && (unsigned char)*q <= ' ') q++;
      if (*q) {
        float h = txt_bloco_bruto(TXT_CB_24R, q, GFX_TOK_BYTES(NV_C_GLASS_FG_88), x, y - CB_TOPO(24.0f, CB_RW_LH / 24.0f), 1060.0f, CB_RW_LH,
                                  a * GFX_TOK_A(NV_C_GLASS_FG_88), 400);
        y += h + 20.0f;
      } }
    if (!f) break;
    p = f + 1;
  }
  return y - y0 - 20.0f;
}
static void cbRwLeitura(float a, float dy) {
  int n = extras_n_comentarios(), i = cbReFoco, nx = i + 1;
  float max, xTroca, aTxt;
  char lin[96], prox[160];
  if (n < 1 || i >= n) return;
  // Rolagem: anim_mola, uma linha por toque (M-08, prancha CB-14b).
  cbRwRol = anim_politica_reduzida ? cbRwRolAlvo : anim_mola2(&cbRwRolV, cbRwRol, cbRwRolAlvo, cbDt, NV_MOTION_GLIDE_W);
  cbRwCurtirSai = cbRampa(cbRwCurtirSai, 0.0f, cbDt, (float)NV_MOTION_EXIT_MS);
  cbTrocaT(&cbReT);
  cbTrocaPasso(&cbReTxt, cbDt);
  cbReX = anim_mola2(&cbReXV, cbReX, 0.0f, cbDt, NV_MOTION_GLIDE_W);
  xTroca = anim_politica_reduzida ? 0.0f : cbReX;
  aTxt = a * cbTrocaLinha(&cbReTxt, 1);
  if (cbReTxt.sai > 0.0f && cbReDe >= 0 && cbReDe < n) cbRwAutoria(cbReDe, dy, a * cbReTxt.sai);
  cbRwAutoria(i, dy, a * cbTrocaLinha(&cbReTxt, 0));
  snprintf(lin, sizeof lin, i18n("Resenha %d de %d"), i + 1, n);
  { GfxRecorteAnt cr = gfx_recorte_dentro(600.0f, CB_RW_TOPO + dy, 1100.0f, CB_RW_ALTURA);
    float y = CB_RW_TOPO + dy - cbRwRol;
    cbTexto(TXT_CB_22B, lin, NV_C_GLASS_FG_62, 620.0f + xTroca, y, aTxt);
    if (extras_comentario_spoiler(0, i) && !cbRwRevela) {
      txt_bloco_corta_bruto(TXT_CB_24R, i18n("Esta resenha conta partes da história. OK revela o texto."),
                            GFX_TOK_BYTES(NV_C_GLASS_FG_62), 620.0f + xTroca, y + 47.0f, 1060.0f, CB_RW_LH, aTxt, 3);
      cbRwAltTexto = 47.0f + CB_RW_LH;
    } else cbRwAltTexto = 47.0f + cbRwTextoDesenhar(i, 620.0f + xTroca, y + 47.0f, aTxt);
    gfx_recorte_voltar(cr); }
  max = fmaxf(0.0f, cbRwAltTexto - CB_RW_ALTURA);
  if (max > 0.0f) {
    // Esmaecer do pe enquanto ha texto abaixo; trilho e posicao da rolagem.
    float pos[2] = { 0, 1 };
    unsigned cor[2] = { NV_C_BG_NEUTRAL & 0xFFFFFF00u, cbAlfa(NV_C_BG_NEUTRAL, a * anim_clamp((max - cbRwRol) / CB_RW_LH, 0, 1)) };
    float hPos = CB_RW_ALTURA * CB_RW_ALTURA / cbRwAltTexto;
    gfx_degrade((GfxRect){ 620.0f, 790.0f + dy, 1060.0f, 100.0f }, 0, 0, 2, pos, cor);
    gfx_cor((GfxRect){ 1736.0f, CB_RW_TOPO + dy, 4.0f, CB_RW_ALTURA }, 2.0f / CB_RW_ALTURA, GFX_TOK_RGB(NV_C_EO_CHIP_ON), GFX_TOK_A(NV_C_EO_CHIP_ON) * a);
    gfx_cor((GfxRect){ 1736.0f, CB_RW_TOPO + dy + (CB_RW_ALTURA - hPos) * cbRwRol / max, 4.0f, hPos }, 2.0f / hPos, 1, 1, 1, a);
  }
  // Comandos: Util em foco, a proxima resenha ao lado, as teclas a direita.
  { float x = 120.0f, y = 940.0f + dy;
    snprintf(lin, sizeof lin, i18n("Útil   ·   %d"), cbRwCurtidas(i));
    x += cbRwBotao(x, y, "aj_thumbs-up", lin, 0, 1, 1.0f, a) + 16.0f;
    if (nx < n) {
      const char *q = extras_comentario_usuario(nx);
      int nt = extras_comentario_nota(nx);
      if (nt > 0) snprintf(prox, sizeof prox, i18n("Próxima   ·   %s   ·   %d/10"), q ? q : "", nt);
      else snprintf(prox, sizeof prox, i18n("Próxima   ·   %s"), q ? q : "");
      cbRwBotao(x, y, NULL, prox, 1, 0, 1.0f, a);
    }
    { const char *dica = i18n("↑ ↓ rola o texto   ·   ← → outra resenha   ·   Voltar fecha");
      cbTexto(TXT_CB_22M, dica, NV_C_GLASS_FG_62, 1800.0f - cbTextoLarg(TXT_CB_22M, dica), y + 19.0f, a); } }
}
static void cbRwEscrita(float a, float dy) {
  const CatItem *ci = cat_item(idx);
  int pal = trakt_resenha_palavras(cbRwTexto), k, serie = ci && !strcmp(ci->tipo, "series");
  char lin[160];
  float x, y;
  // Titulo.
  snprintf(lin, sizeof lin, "%s   ·   %s", i18n("Resenhas"), ci ? tituloDe(idx) : "");
  cbTexto(TXT_CB_22B, lin, NV_C_GLASS_FG_62, 120.0f, 140.0f + dy, a);
  // CB-14c e CF-17c: 52/700 sem aperto (a Display do estilo ja vem apertada).
  txt_tracking(TXT_CB_52B, i18n("Escrever resenha"), GFX_TOK_BYTES(NV_C_GLASS_FG), 120.0f, 175.0f + dy, a, 0.9f);
  cbTexto(TXT_CB_22M, i18n("Publica na sua conta do Trakt, em público. Mínimo de 5 palavras."), NV_C_GLASS_FG_62, 120.0f, 246.0f + dy, a);
  // No celular (painel 620 x 600, raio 28).
  if (celular_disponivel()) {
    GfxRect p = { 120.0f, 330.0f + dy, 620.0f, 600.0f };
    const char *url = celular_url();
    gfx_cor(p, 28.0f / 600.0f, GFX_TOK_RGB(NV_C_GLASS_INFO), GFX_TOK_A(NV_C_GLASS_INFO) * a);
    gfx_anel(p, 28.0f / 600.0f, 1.0f, GFX_TOK_RGB(NV_C_GLASS_HIGHLIGHT), GFX_TOK_A(NV_C_GLASS_HIGHLIGHT) * a);
    cbTexto(TXT_CB_24B, i18n("No celular"), NV_C_GLASS_FG, 160.0f, 370.0f + dy, a);
    cbTexto(TXT_CB_22M, i18n("Mais rápido para texto longo"), NV_C_GLASS_FG_62, 160.0f, 423.0f + dy, a);
    if (url && url[0]) {
      gfx_cor((GfxRect){ 160.0f, 474.0f + dy, 300.0f, 300.0f }, 16.0f / 300.0f, 1, 1, 1, a);
      celb_qr_desenhar_placa(url, 174.0f, 488.0f + dy, 272.0f, 0.0f, a);
    } else cbIcone("aj_smartphone", 278.0f, 592.0f + dy, 64.0f, NV_C_GLASS_FG_62, a);
    cbTexto(TXT_CB_22M, i18n("1   Aponte a câmera"), NV_C_GLASS_FG_88, 488.0f, 568.0f + dy, a);
    cbTexto(TXT_CB_22M, i18n("2   Escreva e dê a nota"), NV_C_GLASS_FG_88, 488.0f, 611.0f + dy, a);
    cbTexto(TXT_CB_22M, i18n("3   Envie: aparece aqui"), NV_C_GLASS_FG_88, 488.0f, 654.0f + dy, a);
    { float ar, ag, ab; ajustes_acento(&ar, &ag, &ab);
      gfx_cor((GfxRect){ 160.0f, 806.0f + dy, 12.0f, 12.0f }, 0.5f, ar, ag, ab, a); }
    cbTexto(TXT_CB_22M, url && url[0] ? i18n("Aguardando o celular…") : i18n("Sem rede para o celular"),
            NV_C_GLASS_FG_62, 184.0f, 798.0f + dy, a);
  }
  // Ou na TV: o campo, a contagem, a nota, o spoiler e as acoes.
  x = 800.0f; y = 330.0f + dy;
  cbTexto(TXT_CB_24B, i18n("Ou na TV"), NV_C_GLASS_FG, x, y, a);
  { GfxRect c = { x, 387.0f + dy, 1000.0f, 200.0f };
    gfx_cor(c, 20.0f / 200.0f, GFX_TOK_RGB(NV_C_BIBLIO_KEY), GFX_TOK_A(NV_C_BIBLIO_KEY) * a);
    gfx_anel(c, 20.0f / 200.0f, 1.5f, GFX_TOK_RGB(NV_C_GLASS_SEG_ON), GFX_TOK_A(NV_C_GLASS_SEG_ON) * a);
    if (cbRwTexto[0]) txt_bloco_corta_bruto(TXT_CB_24R, cbRwTexto, GFX_TOK_BYTES(NV_C_GLASS_FG), x + 28.0f, c.y + 28.0f,
                                            944.0f, CB_RW_LH, a, 4);
    else cbTexto(TXT_CB_24R, serie ? i18n("Escreva o que achou da série…") : i18n("Escreva o que achou do filme…"),
                 0xFFFFFF66u, x + 28.0f, c.y + 28.0f, a); }
  if (pal >= TRAKT_RESENHA_MIN_PALAVRAS) snprintf(lin, sizeof lin, pal == 1 ? i18n("1 palavra") : i18n("%d palavras"), pal);
  else {
    char pa[48];
    snprintf(pa, sizeof pa, pal == 1 ? i18n("1 palavra") : i18n("%d palavras"), pal);
    snprintf(lin, sizeof lin, i18n("%s   ·   faltam %d para publicar"), pa, TRAKT_RESENHA_MIN_PALAVRAS - pal);
  }
  cbTexto(TXT_CB_22M, lin, NV_C_GLASS_FG_62, x, 615.0f + dy, a);
  cbTexto(TXT_CB_22B, i18n("Sua nota   ·   opcional"), NV_C_GLASS_FG_62, x, 670.0f + dy, a);
  for (k = 1; k <= 10; k++) {
    GfxRect b = { x + (float)(k - 1) * 74.0f, 711.0f + dy, 64.0f, 64.0f };
    int marc = k == cbRwNota;
    float fo = foco_vivo(&cbRwNota, k, cbRwZona == CB_RW_Z_NOTA && (cbRwNota ? marc : k == 1)), mk = foco_vivo(&cbRwZona, k, marc), on = fmaxf(fo, mk);
    char num[4];
    snprintf(num, sizeof num, "%d", k);
    if (fo < 1.0f) gfx_cor(b, 0.5f, GFX_TOK_RGB(NV_C_GLASS_SEG_ON), anim_mistura(GFX_TOK_A(NV_C_GLASS_INFO), GFX_TOK_A(NV_C_GLASS_SEG_ON), mk) * a);
    if (fo > 0.0f) cbCapsula(b, NV_C_GLASS_SEG_ON, a * fo);
    if (mk * (1.0f - fo) > 0.002f) gfx_anel(b, 0.5f, 2.0f, GFX_TOK_RGB(NV_C_GLASS_FG), a * mk * (1.0f - fo));
    { TxtEstilo en = on > 0.5f ? TXT_CB_22X : TXT_CB_22M;
      cbTexto(en, num, cbTinta(fo), b.x + (64.0f - cbTextoLarg(en, num)) * 0.5f, b.y + 19.0f, a * anim_mistura(GFX_TOK_A(NV_C_GLASS_FG_62), 1.0f, on)); }
  }
  { GfxRect t = { x, 803.0f + dy, 64.0f, 36.0f };
    float li = foco_vivo(&cbRwSpoiler, 0, cbRwSpoiler), fo = foco_vivo(&cbRwSpoiler, 1, cbRwZona == CB_RW_Z_SPOILER);
    float bx = t.x + anim_mistura(4.0f, 32.0f, li);
    if (fo > 0.0f) gfx_anel_fora(t, 0.5f, 4.0f, 3.0f, GFX_TOK_RGB(NV_C_GLASS_FG), a * fo);
    if (li < 1.0f) gfx_cor(t, 0.5f, GFX_TOK_RGB(NV_C_GLASS_SEG_ON), GFX_TOK_A(NV_C_GLASS_SEG_ON) * a);
    if (li > 0.0f) cbCapsula(t, NV_C_GLASS_SEG_ON, a * li);
    gfx_cor((GfxRect){ bx, t.y + 4.0f, 28.0f, 28.0f }, 0.5f, 1, 1, 1, a);
    cbTexto(TXT_CB_22M, i18n("Contém spoiler   ·   o texto fica borrado para quem não viu"), NV_C_GLASS_FG_88,
            x + 80.0f, 808.0f + dy, a); }
  { float bx = x, by = 868.0f + dy;
    int pode = pal >= TRAKT_RESENHA_MIN_PALAVRAS && !cbRwPublicando, acoes = cbRwZona == CB_RW_Z_ACOES;
    bx += cbRwBotao(bx, by, "aj_keyboard", i18n("Digitar na TV"), 0, foco_vivo(&cbRwAcao, 0, acoes && cbRwAcao == 0), 1.0f, a) + 16.0f;
    bx += cbRwBotao(bx, by, "aj_send", cbRwPublicando ? i18n("Publicando…") : i18n("Publicar"), 0,
                    foco_vivo(&cbRwAcao, 1, acoes && cbRwAcao == 1), pode || (acoes && cbRwAcao == 1) ? 1.0f : 0.45f, a) + 16.0f;
    cbRwBotao(bx, by, "aj_x", i18n("Cancelar"), 0, foco_vivo(&cbRwAcao, 2, acoes && cbRwAcao == 2), 1.0f, a); }
}
// Desenhada por cima da secao Resenhas (o fundo dela continua a arte).
static void cbRwDesenhar(float a0) {
  int qual = cbRw ? cbRw : cbRwSaindo;
  float alvo = cbRw ? 1.0f : 0.0f, dy, a;
  if (!qual) return;
  if (anim_politica_reduzida) cbRwE = cbRampa(cbRwE, alvo, cbDt, NV_MOTION_FADE_REDUCED_MS);
  else cbRwE = anim_mola2(&cbRwEV, cbRwE, alvo, cbDt, NV_MOTION_GLIDE_W);
  if (!cbRw && cbRwE < 0.01f) { cbRwE = 0.0f; cbRwSaindo = 0; return; }
  a = a0 * anim_clamp(cbRwE, 0, 1);
  dy = anim_politica_reduzida ? 0.0f : (1.0f - anim_clamp(cbRwE, 0, 1)) * (float)NV_MOTION_ENTER_DY;
  if (qual == CB_RW_LER) {
    static const CbDeg veu = { 3, { 0, .4f, 1 }, { 0x08090BB3u, 0x08090BE6u, 0x08090BF2u } };
    cbDegrade(&veu, 1, a);
    cbRwLeitura(a, dy);
  } else {
    gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, GFX_TOK_RGB(NV_C_FLOW00_HERO_SCRIM_90), GFX_TOK_A(NV_C_FLOW00_HERO_SCRIM_90) * a);
    cbRwEscrita(a, dy);
  }
}

// ---- Citacoes (CB-15 swaSq; M-09 k2iiqL) ------------------------------------
// A fala em destaque (Wikiquote), quem fala com o retrato do elenco, e Ver a
// cena / Salvar fala. ← → nas acoes; na ponta, outra fala. A fala cresce para
// cima: as acoes ficam no lugar da prancha.
static int   cbCiFoco, cbCiAcao, cbCiDe = -1;
static float cbCiT = 10.0f;
static CbTroca cbCiTxt = CB_TROCA_PRONTA;
static int cbCiTecla(SDL_Keycode k, int ok) {
  int n = seriefrases_n();
  if (n < 1) return 0;
  if (cbCiFoco >= n) cbCiFoco = n - 1;
  if (k == SDLK_LEFT || k == SDLK_RIGHT) {
    int d = k == SDLK_RIGHT ? 1 : -1;
    if (cbCiAcao + d >= 0 && cbCiAcao + d <= 1) { cbCiAcao += d; return 1; }
    if (cbCiFoco + d < 0 || cbCiFoco + d >= n) return 0;
    if (cbTrocaVai(&cbCiTxt)) cbCiDe = cbCiFoco;
    cbCiFoco += d; cbCiT = 0.0f;
    return 1;
  }
  // A fala nao traz o episodio: Ver a cena abre a fala no leitor (x22br) ate
  // haver a cena; Salvar fala espera o dono (CINEMA-B.md · divergencias).
  if (ok == 2 && cbCiAcao == 0) { fraseAbrirLeitor(cbCiFoco); return 1; }
  if (ok == 2) { anim_borda_bater(&cbBorda, (float)NV_MOTION_SHAKE_PX); return 1; }
  return ok ? 1 : 0;
}
static int cbCiAtor(const char *quem) {
  const CatItem *ci = cat_item(idx);
  int k;
  size_t n = quem ? strlen(quem) : 0;
  if (!ci || !n) return -1;
  // O papel pode vir entre aspas simples no TMDB ('K').
  for (k = 0; k < ci->nElenco; k++) {
    const char *p = ci->elenco[k].papel;
    size_t lp = strlen(p);
    if (lp >= 3 && p[0] == '\'' && p[lp - 1] == '\'') { p++; lp -= 2; }
    if (lp == n && !strncmp(p, quem, n)) return k;
  }
  // "Mark" na pagina, "Mark Scout" no elenco.
  for (k = 0; k < ci->nElenco; k++)
    if (!strncmp(ci->elenco[k].papel, quem, n) && (ci->elenco[k].papel[n] == ' ' || !ci->elenco[k].papel[n])) return k;
  return -1;
}
// CB-15 (20/12): o bloco parte do alto (posicao a 336, fala a 392); quem
// fala 24 abaixo da fala, as acoes 96 abaixo de quem fala.
static float cbCiAcYV, cbCiAcY = 650.0f, cbCiAcAlvo = 650.0f;
// A prancha pede -1,6 na Newsreader de titulo; o arquivo do app e o corte de
// 16 pt, mais largo: com -2,4 a fala quebra no mesmo ponto.
#define CB_CI_TRK (-2.4f)
static void cbCiFala(int i, int n, float e0, float e1, float e2, float a) {
  const CatItem *ci = cat_item(idx);
  const char *quem = seriefrases_quem(i);
  char buf[1200], lin[64];
  float h, topo, dy = anim_politica_reduzida ? 0.0f : NV_MOTION_ENTER_DY;
  // CF-18: no filme a fala e 52 (serie 64), mesma caixa de 700.
  int filme = !ehSerie();
  TxtEstilo est = filme ? TXT_CB_52M : TXT_CB_64M;
  float lh = filme ? 56.0f : 69.0f, larg;   // 52 / 64 x 1.08
  int linhas, nl = 0, k;
  const char *fl[CB_TRK_LIN];
  int ator = cbCiAtor(quem);
  if (a <= 0.002f) return;
  snprintf(buf, sizeof buf, "\xe2\x80\x9c%s\xe2\x80\x9d", seriefrases_texto(i));
  if (cbCiLatina(buf)) est = filme ? TXT_CB_52S : TXT_CB_64S;
  // Fala longa: o corpo de trecho (40) na mesma serifa e na mesma caixa.
  { int longa = strlen(buf) > 90;
    if (longa) { est = cbCiLatina(buf) ? TXT_CB_40S : TXT_CB_32L; lh = est == TXT_CB_40S ? 44.0f : 52.0f; }
    linhas = longa ? 6 : 3; larg = est == TXT_CB_32L ? 860.0f : 700.0f;
    if (est == TXT_CB_52S || est == TXT_CB_64S) nl = cbTrkQuebra(est, buf, larg, CB_CI_TRK, 3, fl);
    h = nl ? (float)nl * lh : txt_bloco_corta_bruto(est, buf, 255, 255, 255, 120.0f, 0.0f, larg, lh, 0.0f, linhas); }
  topo = 392.0f;
  if (i == cbCiFoco) cbCiAcAlvo = topo + h + 24.0f + (quem && quem[0] ? 96.0f : 0.0f);
  snprintf(lin, sizeof lin, i18n("Citação %d de %d"), i + 1, n);
  cbIcone("aj_quote", 120.0f, topo - 56.0f + (1.0f - e0) * dy, 32.0f, NV_C_GLASS_FG_88, a * e0);
  cbTexto(TXT_CB_24B, lin, NV_C_GLASS_FG_88, 162.0f, topo - 54.0f + (1.0f - e0) * dy, a * e0);
  for (k = 0; k < nl; k++)
    txt_tracking(est, fl[k], GFX_TOK_BYTES(NV_C_GLASS_FG), 120.0f, topo + lh * 0.075f + (float)k * lh + (1.0f - e1) * dy, a * e1, CB_CI_TRK);
  if (!nl) txt_bloco_corta_bruto(est, buf, GFX_TOK_BYTES(NV_C_GLASS_FG), 120.0f, topo + (1.0f - e1) * dy,
                        larg, lh, a * e1, linhas);
  if (quem && quem[0]) {
    float x = 120.0f, y = topo + h + 24.0f + (1.0f - e2) * dy;
    if (ator >= 0 && ci->elenco[ator].foto[0]) {
      cbRetrato(ci->elenco[ator].foto, (GfxRect){ x, y, 72.0f, 72.0f }, 36.0f, a * e2);
      x += 88.0f;
    }
    if (ator >= 0) {
      cbTexto(TXT_CB_24B, quem, NV_C_GLASS_FG, x, y + 5.0f, a * e2);
      cbTexto(TXT_CB_24M, ci->elenco[ator].nome, NV_C_GLASS_FG_88, x, y + 38.0f, a * e2);
    } else cbTexto(TXT_CB_24B, quem, NV_C_GLASS_FG, x, y + 19.0f, a * e2);
  }
}
static void cbCitacoes(float a) {
  int n = seriefrases_n();
  float t;
  if (n < 1) return;
  if (cbCiFoco >= n) cbCiFoco = n - 1;
  t = cbTrocaT(&cbCiT);
  if (cbCiDe < 0 || cbCiDe >= n) t = 10.0f;
  cbTrocaPasso(&cbCiTxt, cbDt);
  if (cbCiTxt.sai > 0.0f && cbCiDe >= 0 && cbCiDe < n) cbCiFala(cbCiDe, n, 1, 1, 1, a * cbCiTxt.sai);
  cbCiFala(cbCiFoco, n, cbTrocaLinha(&cbCiTxt, 0), cbTrocaLinha(&cbCiTxt, 1), cbTrocaLinha(&cbCiTxt, 2), a);
  // As acoes acompanham a altura da fala, deslizando entre uma e outra.
  cbCiAcY = anim_politica_reduzida || t >= 9.0f ? cbCiAcAlvo : anim_mola2(&cbCiAcYV, cbCiAcY, cbCiAcAlvo, cbDt, 18.0f);
  { float x = 120.0f;
    if (!ehSerie()) {   // CF-18: botoes 22/600
      x += cbAcaoP(x, cbCiAcY, "aj_play", i18n("Ver a cena"), foco_vivo(&cbCiAcao, 0, cbCiAcao == 0), a) + 16.0f;
      cbAcaoP(x, cbCiAcY, "aj_bookmark", i18n("Salvar fala"), foco_vivo(&cbCiAcao, 1, cbCiAcao == 1), a);
    } else {
      x += cbAcao(x, cbCiAcY, "aj_play", i18n("Ver a cena"), foco_vivo(&cbCiAcao, 0, cbCiAcao == 0), 1.0f, a) + 16.0f;
      cbAcao(x, cbCiAcY, "aj_bookmark", i18n("Salvar fala"), foco_vivo(&cbCiAcao, 1, cbCiAcao == 1), 1.0f, a);
    } }
}

// ---- Detalhes (CB-16 ftH4Y, CB-17 g3AyG8; M-10 PYVEk) ------------------------
// A ficha: rotulo a 120, valor a 456, a fonte no fim da linha so com "Origem
// dos dados" ligada (os valores nao se mexem). Canal e produtoras pela marca;
// sem logo, o nome. Linha sem valor nao entra.
#define CB_DE_MAX 10
typedef struct { const char *rot; char val[96], fonte[48]; int canal; } CbDeLinha;
static int   cbDeOrigem;
static float cbDeOT = 10.0f, cbDeAfunda;
// Canal e produtoras como placas de vidro focaveis (CF-19, CS-08): a rede
// primeiro, depois as produtoras. cbDeFoco < cbDeNp e uma placa; == cbDeNp,
// a capsula Origem dos dados.
#define CB_DE_PL_MAX 24
static int   cbDeFoco, cbDeNp, cbDePl[CB_DE_PL_MAX], cbDeUlt;
static float cbDePlAfunda;
static CbTroca cbDeNome = CB_TROCA_PRONTA;
static int   cbDeNomeDe = -1, cbDeNomeAnt = -1;
static int cbDeMontar(void) {
  int i, n = extras_n_estudios(), np = 0, passo;
  // Rede, produtoras com logo, produtoras so com o nome (as de texto fecham
  // a fileira, como na prancha).
  for (passo = 0; passo < 3; passo++)
    for (i = 0; i < n && np < CB_DE_PL_MAX; i++) {
      int rede = extras_estudio_rede(i) != 0, logo = extras_estudio_logo(i)[0] != 0;
      if (passo == 0 ? rede : passo == 1 ? (!rede && logo) : (!rede && !logo)) cbDePl[np++] = i;
    }
  cbDeNp = np;
  if (cbDeFoco > np) cbDeFoco = np;
  if (cbDeUlt >= np) cbDeUlt = np ? np - 1 : 0;
  return np;
}
static int cbDeTecla(SDL_Keycode k, int ok) {
  cbDeMontar();
  if (cbDeFoco < cbDeNp) {
    if (k == SDLK_LEFT) { if (cbDeFoco > 0) { cbDeFoco--; cbDeUlt = cbDeFoco; return 1; } return 0; }
    if (k == SDLK_RIGHT) { if (cbDeFoco + 1 < cbDeNp) { cbDeFoco++; cbDeUlt = cbDeFoco; return 1; } return 0; }
    if (ok == 1) { cbDePlAfunda = 1.0f; return 1; }
    if (ok == 2) { abrirEstudio(cbDePl[cbDeFoco]); return 1; }
    return 0;
  }
  if (ok == 1) { cbDeAfunda = 1.0f; return 1; }
  if (ok == 2) { cbDeOrigem = !cbDeOrigem; cbDeOT = 0.0f; return 1; }
  return 0;
}
// ↑ ↓ dentro de Detalhes: ↓ das placas vai a Origem; ↑ da Origem volta a
// placa de antes. Fora disso a tecla segue para o menu de secoes.
static int cbDeVertical(int s, SDL_Keycode k) {
  if (s != CB_DET) return 0;
  cbDeMontar();
  if (k == SDLK_DOWN && cbDeFoco < cbDeNp) { cbDeFoco = cbDeNp; return 1; }
  if (k == SDLK_UP && cbDeFoco == cbDeNp && cbDeNp > 0) { cbDeFoco = cbDeUlt; return 1; }
  return 0;
}
static int cbDeRede(void) {
  int i, n = extras_n_estudios();
  for (i = 0; i < n; i++) if (extras_estudio_rede(i)) return i;
  return -1;
}
// "US$ 150 milhões", "US$ 1,2 bilhão": valores do TMDB, que sao em dolar.
static void cbDinheiro(double v, char *dst, size_t n) {
  dst[0] = 0;
  if (v < 1000.0) return;
  if (v >= 1e9) {
    int d = (int)(v / 1e8 + 0.5);   // decimos de bilhao
    if (d % 10) snprintf(dst, n, i18n(d < 20 ? "US$ %d,%d bilhão" : "US$ %d,%d bilhões"), d / 10, d % 10);
    else snprintf(dst, n, i18n(d < 20 ? "US$ %d bilhão" : "US$ %d bilhões"), d / 10);
  } else if (v >= 1e6) {
    int m = (int)(v / 1e6 + 0.5);
    snprintf(dst, n, i18n(m < 2 ? "US$ %d milhão" : "US$ %d milhões"), m);
  } else snprintf(dst, n, i18n("US$ %d mil"), (int)(v / 1e3 + 0.5));
}
static int cbDeLinhas(CbDeLinha *l) {
  const CatItem *ci = cat_item(idx);
  int n = 0, serie = ehSerie();
  char tmp[96];
  #define CB_DE_POE(r, v, f) do { if ((v) && (v)[0] && n < CB_DE_MAX) { l[n].rot = (r); \
      snprintf(l[n].val, sizeof l[n].val, "%s", (v)); snprintf(l[n].fonte, sizeof l[n].fonte, "%s", (f)); \
      l[n].canal = 0; n++; } } while (0)
  if (!ci) return 0;
  // CF-19 e CB-16 (20/12): data curta, "17 de fev. de 2022", na serie tambem.
  cbDataCurta(extras_ficha_lancamento(), tmp, sizeof tmp);
  CB_DE_POE("Estreia", tmp, "TMDB");
  if (serie) { cbDataCurta(extras_agenda_data_ultimo(), tmp, sizeof tmp);
    CB_DE_POE("Episódio mais recente", tmp, "TMDB"); }
  if (serie) { const char *st = extras_ficha_status()[0] ? extras_ficha_status() : extras_agenda_status();
    const char *ch = desc_status_chave(st, serie);
    // CB-16 e CS-08: a serie que continua sai como "Em andamento".
    if (ch && !strcmp(ch, "Em exibição")) ch = "Em andamento";
    CB_DE_POE("Situação", ch ? i18n(ch) : st, "TMDB"); }
  if (serie) {
    int t, eps = 0, temps = extras_n_temporadas();   // sem os Especiais (temporada 0)
    for (t = 0; t < temps; t++) if (extras_temporada_numero(t) != 0) eps += extras_n_eps(t);
    temps = temporadasSemEspeciais();
    tmp[0] = 0;
    if (temps > 0) snprintf(tmp, sizeof tmp, i18n(temps == 1 ? "%d em %d temporada" : "%d em %d temporadas"), eps, temps);
    CB_DE_POE("Episódios", tmp, "TMDB");
    // Duracao media: a dos episodios que o Cinemeta informa.
    { int k, ne = cat_n_episodios(idx), soma = 0, c = 0;   // sem os Especiais
      for (k = 0; k < ne; k++) { const CatEp *e = cat_episodio(idx, k); int m = e && e->temporada ? atoi(e->duracao) : 0;
        if (m > 0) { soma += m; c++; } }
      tmp[0] = 0;
      if (c) cbDuracao((soma + c / 2) / c, tmp, sizeof tmp);
      CB_DE_POE("Duração média", tmp, "Cinemeta"); }
  } else {
    tmp[0] = 0;
    if (extras_ficha_duracao() > 0) duracaoEspacada(extras_ficha_duracao(), tmp, sizeof tmp);
    CB_DE_POE("Duração", tmp, "TMDB");
  }
  // Classificacao: a do TMDB (BR, senao US), senao a do catalogo.
  { const char *c = serie ? extras_ficha_classificacao_serie() : extras_ficha_classificacao();
    const char *pais = extras_ficha_classificacao_pais(), *f = "TMDB";
    char fonte[48];
    if (!c[0]) { c = ci->classificacao; f = "Catálogo"; pais = ""; }
    tmp[0] = 0;
    if (c[0]) {
      if (strspn(c, "0123456789") == strlen(c)) snprintf(tmp, sizeof tmp, i18n("%s anos"), c);
      else if (!strcmp(c, "L")) snprintf(tmp, sizeof tmp, "%s", i18n("Livre"));
      else snprintf(tmp, sizeof tmp, "%s", c);
    }
    if (!strcmp(pais, "BR")) snprintf(fonte, sizeof fonte, "TMDB \xc2\xb7 %s", i18n("Brasil"));
    else if (!strcmp(pais, "US")) snprintf(fonte, sizeof fonte, "TMDB \xc2\xb7 %s", i18n("Estados Unidos"));
    else snprintf(fonte, sizeof fonte, "%s", i18n(f));
    CB_DE_POE("Classificação", tmp, fonte); }
  desc_pais_txt(extras_ficha_paises(), tmp, sizeof tmp);
  CB_DE_POE(strchr(tmp, ',') ? "Países" : "País", tmp, "TMDB");
  if (extras_idioma_original()[0]) CB_DE_POE("Idioma original", i18n(ling_nome(extras_idioma_original())), "TMDB");
  // Filme (CF-19): orcamento, bilheteria e a colecao.
  if (!serie) {
    cbDinheiro(extras_ficha_orcamento(), tmp, sizeof tmp);
    CB_DE_POE("Orçamento", tmp, "TMDB");
    cbDinheiro(extras_ficha_bilheteria(), tmp, sizeof tmp);
    CB_DE_POE("Bilheteria", tmp, "TMDB");
    if (extras_n_colecao() > 1 && !extras_colecao_do_autor()) CB_DE_POE("Coleção", extras_colecao_nome(), "TMDB");
  }
  // O canal saiu da lista: e a primeira placa de Canal e produção (CS-08).
  #undef CB_DE_POE
  return n;
}
// Marca branca recortada (como os cartoes de estudio); com fundo proprio, ou
// clara e de varios tons (a foto dentro do logo da Alcon, CF-19), como veio.
// Devolve a largura usada; 0 sem textura.
static float cbDeMarca(const char *logo, float x, float y, float hMax, float wMax, float a) {
  GLuint t = logo && logo[0] && !tex_falhou(logo) ? tex_obter_larg(logo, wMax) : 0;
  float ap, w, h, fr, fg, fb;
  if (!t) return 0.0f;
  ap = tex_aspecto(logo); if (ap <= 0.0f) ap = 3.0f;
  h = hMax; w = h * ap;
  if (w > wMax) { w = wMax; h = w / ap; }
  gfx_tex_aspect_atual = 0.0f;
  if (tex_cor_fundo(logo, &fr, &fg, &fb) == 1)
    gfx_rect((GfxRect){ x, y + (hMax - h) * 0.5f, w, h }, t, GFX_ARTE, 0, 0, 0, 8.0f / h, 1, 1, 1, a);
  else if (tex_logo_tom_unico(logo) == 0 && tex_luminancia(logo) >= 80)
    gfx_rect((GfxRect){ x, y + (hMax - h) * 0.5f, w, h }, t, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, a);
  else gfx_rect((GfxRect){ x, y + (hMax - h) * 0.5f, w, h }, t, GFX_MARCA, 0, 0, 0, 0.0f, GFX_TOK_RGB(NV_C_GLASS_FG), a);
  return w;
}
// CF-19: cada logo no seu peso optico (a prancha: 84 de alto no estreito,
// 44 no largo); altura ~ 75 / aspecto^0.4, ate 84 x 174.
// CS-08 e CF-19: peso optico ajustado as medidas das pranchas; o canal em 40.
static float cbDeLogoH(const char *lg, int rede) {
  float ap = tex_aspecto(lg), h;
  if (ap <= 0.0f) ap = 3.0f;
  h = rede ? 40.0f : 67.0f / powf(ap, 0.25f);
  if (h > 84.0f) h = 84.0f;
  if (h < 36.0f) h = 36.0f;
  if (h * ap > 174.0f) h = 174.0f / ap;
  return h;
}
static void cbDetalhes(float a, float t) {
  CbDeLinha l[CB_DE_MAX];
  int n = cbDeLinhas(l), i, item = 1;
  float y = 233.0f, dy = anim_politica_reduzida ? 0.0f : NV_MOTION_ENTER_DY, ot, e;   // CB-16 (20/12): linhas de 45
  const char *rot;
  #define CB_DE_E(k) (anim_politica_reduzida ? anim_clamp(t * 1000.0f / NV_MOTION_FADE_REDUCED_MS, 0.0f, 1.0f) \
                                             : anim_atraso(t - 0.15f, (k), NV_MOTION_STAGGER_LG_MS, 450.0f))
  e = CB_DE_E(0);
  cbTexto(TXT_CB_52B, i18n(ehSerie() ? "Ficha da série" : "Ficha do filme"), NV_C_GLASS_FG, 120.0f, 150.0f - CB_TOPO(52.0f, 1.05f) + (1.0f - e) * dy, a * e);
  // Origem: entra uma a uma depois do OK; sai junto em $motion-exit-ms.
  cbDeOT += cbDt;
  ot = cbDeOT;
  for (i = 0; i < n; i++, item++) {
    float yy, fo;
    e = CB_DE_E(item);
    yy = y + (1.0f - e) * dy;
    cbTexto(TXT_CB_24M, i18n(l[i].rot), NV_C_GLASS_FG_62, 120.0f, yy + 3.0f, a * e);
    if (l[i].canal) {
      const char *logo = extras_estudio_logo(cbDeRede());
      if (!cbDeMarca(logo, 456.0f, yy, 40.0f, 200.0f, a * e))
        cbTexto(TXT_CB_24B, l[i].val, NV_C_GLASS_FG, 456.0f, yy + 2.0f, a * e);
    } else {
      TxtLinha tl = txt_linha_corta_bruta(TXT_CB_24B, l[i].val, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 484.0f);
      txt_desenhar_alpha(tl, 456.0f, yy + 2.0f, a * e);
    }
    if (cbDeOrigem) fo = anim_politica_reduzida ? anim_clamp(ot * 1000.0f / NV_MOTION_FADE_REDUCED_MS, 0.0f, 1.0f)
                                                : anim_atraso(ot - 0.40f, i, NV_MOTION_STAGGER_MS, 400.0f);
    else fo = 1.0f - anim_clamp(ot * 1000.0f / NV_MOTION_EXIT_MS, 0.0f, 1.0f);
    if (fo > 0.002f) {
      const char *f = l[i].fonte;
      cbTexto(TXT_CB_22B, f, NV_C_GLASS_FG_88, 940.0f - cbTextoLarg(TXT_CB_22B, f), yy + 4.0f, a * e * fo);
    }
    y += l[i].canal ? 54.0f : 45.0f;
  }
  // Canal e produção (CF-19, CS-08): rotulo, o nome e o total do item em
  // foco, e as placas de vidro (logo, ou o nome quando nao ha logo) que
  // quebram em 940. O foco acende em cada placa, no lugar (M-17).
  cbDeMontar();
  if (cbDeNp > 0) {
    GfxRect pr[CB_DE_PL_MAX];
    int temLogo[CB_DE_PL_MAX], k, ini = 0, nf = cbDeFoco < cbDeNp ? cbDeFoco : cbDeUlt;
    float x = 120.0f, yl, ey;
    const char *rotP = i18n(extras_estudio_rede(cbDePl[0]) ? "Canal e produção" : "Produção");
    e = CB_DE_E(item);
    ey = (1.0f - e) * dy;
    // Nome e total trocam com o foco.
    if (nf != cbDeNomeDe) { if (cbDeNomeDe >= 0 && cbTrocaVai(&cbDeNome)) cbDeNomeAnt = cbDeNomeDe; cbDeNomeDe = nf; }
    cbTrocaPasso(&cbDeNome, cbDt);
    cbTexto(TXT_CB_24M, rotP, NV_C_GLASS_FG_62, 120.0f, y + 12.0f + ey, a * e);
    { float nx = 120.0f + cbTextoLarg(TXT_CB_24M, rotP) + 22.0f;
      int lado;
      for (lado = 0; lado < 2; lado++) {
        int j = lado ? cbDeNomeDe : cbDeNomeAnt;
        float an = lado ? cbDeNome.ent : cbDeNome.sai;
        char tot[64] = "";
        if (j < 0 || j >= cbDeNp || an <= 0.002f) continue;
        { int ei = cbDePl[j], tt = desc_estudio_total(extras_estudio_tmdb(ei), extras_estudio_rede(ei), ehSerie());
          const char *nm = extras_estudio_nome(ei);
          float w = cbTextoLarg(TXT_CB_24B, nm);
          if (tt > 0) snprintf(tot, sizeof tot, i18n(tt == 1 ? "%d título" : "%d títulos"), tt);
          cbTexto(TXT_CB_24B, nm, NV_C_GLASS_FG, nx, y + 12.0f + ey, a * e * an);
          if (tot[0]) {
            cbTexto(TXT_CB_24B, "\xc2\xb7", NV_C_GLASS_FG_88, nx + w + 18.0f, y + 12.0f + ey, a * e * an);
            cbTexto(TXT_CB_24B, tot, NV_C_GLASS_FG, nx + w + 44.0f, y + 12.0f + ey, a * e * an);
          } } } }
    // Medida: placa de logo 100 de altura (logo no peso optico, ate 84 x 174,
    // 16 de cada lado, minimo 76); placa de texto 64. Linha com logo tem 100.
    yl = y + 55.0f;
    for (k = 0; k < cbDeNp; k++) {
      int ei = cbDePl[k];
      const char *lg = extras_estudio_logo(ei);
      GLuint t = lg && lg[0] && !tex_falhou(lg) ? tex_obter_larg(lg, 174.0f) : 0;
      float w;
      temLogo[k] = t != 0;
      if (t) { float ap = tex_aspecto(lg), lw, lh = cbDeLogoH(lg, extras_estudio_rede(ei));
        if (ap <= 0.0f) ap = 3.0f;
        lw = lh * ap; if (lw > 174.0f) lw = 174.0f;
        w = lw + 32.0f; if (w < 76.0f) w = 76.0f; }
      else w = cbTextoLarg(TXT_CB_24B, extras_estudio_nome(ei)) + 48.0f;
      if (x > 120.0f && x + w > 940.0f) {
        // fecha a linha: altura dela, e as placas de texto no meio
        float hl = 64.0f; int q;
        for (q = ini; q < k; q++) if (temLogo[q]) hl = 100.0f;
        for (q = ini; q < k; q++) { pr[q].y = yl + (hl - pr[q].h) * 0.5f; }
        yl += hl + 14.0f; x = 120.0f; ini = k;
      }
      pr[k] = (GfxRect){ x, 0.0f, w, temLogo[k] ? 100.0f : 64.0f };
      x += w + 8.0f;
    }
    { float hl = 64.0f; int q;
      for (q = ini; q < cbDeNp; q++) if (temLogo[q]) hl = 100.0f;
      for (q = ini; q < cbDeNp; q++) pr[q].y = yl + (hl - pr[q].h) * 0.5f;
      yl += hl; }
    cbDePlAfunda = anim_rampa(cbDePlAfunda, 0.0f, cbDt, 160.0f);
    { GfxRect rr[CB_DE_PL_MAX];
      float ak_[CB_DE_PL_MAX], es_[CB_DE_PL_MAX];
      for (k = 0; k < cbDeNp; k++) {
        float ek = CB_DE_E(item + (k < 6 ? k : 6)), esc = 1.0f;
        GfxRect r = pr[k];
        r.y += (1.0f - ek) * dy;
        if (k == cbDeFoco) { esc = 1.0f - (1.0f - NV_MOTION_SHEET_SCALE) * cbDePlAfunda; }
        if (esc != 1.0f) { float nw = r.w * esc, nh = r.h * esc; r.x += (r.w - nw) * 0.5f; r.y += (r.h - nh) * 0.5f; r.w = nw; r.h = nh; }
        rr[k] = r; ak_[k] = a * ek; es_[k] = esc;
        if (ajustes_vidro()) gfx_vidro_chip(r, (float)NV_R_CONTAINER / r.h, 0.0f, ak_[k]);
        gfx_cor(r, (float)NV_R_CONTAINER / r.h, GFX_TOK_RGB(NV_C_GLASS_CHIP), GFX_TOK_A(NV_C_GLASS_CHIP) * ak_[k]);
        { float f = foco_vivo(cbDePl, k, k == cbDeFoco);
          if (f > 0.0f) gfx_cor(r, (float)NV_R_CONTAINER / r.h, GFX_TOK_RGB(NV_C_GLASS_SEG_ON), GFX_TOK_A(NV_C_GLASS_SEG_ON) * ak_[k] * f); }
      }
      for (k = 0; k < cbDeNp; k++) {
        int ei = cbDePl[k];
        GfxRect r = rr[k];
        if (temLogo[k]) {
          float lh = cbDeLogoH(extras_estudio_logo(ei), extras_estudio_rede(ei)) * es_[k], wMax = r.w - 32.0f * es_[k];
          float lw = cbDeMarca(extras_estudio_logo(ei), 0.0f, -10000.0f, lh, wMax, 0.0f);
          cbDeMarca(extras_estudio_logo(ei), r.x + (r.w - lw) * 0.5f, r.y + (r.h - lh) * 0.5f, lh, wMax, ak_[k]);
        } else
          cbTexto(TXT_CB_24B, extras_estudio_nome(ei), NV_C_GLASS_FG, r.x + 24.0f * es_[k], r.y + (r.h - 34.0f) * 0.5f, ak_[k]);
      } }
    item += 2;
    y = yl;
  }
  y += 32.0f;
  // A capsula afunda no OK e troca o rotulo.
  e = CB_DE_E(item + 1);
  cbDeAfunda = anim_rampa(cbDeAfunda, 0.0f, cbDt, 160.0f);
  rot = i18n(cbDeOrigem ? "Ocultar origem" : "Origem dos dados");
  { float esc = 1.0f - (1.0f - NV_MOTION_SHEET_SCALE) * cbDeAfunda, w = 66.0f + cbTextoLarg(TXT_CB_22B, rot) + 32.0f;
    float yb = y + (1.0f - e) * dy;
    if (esc < 0.999f) gfx_transformar(120.0f + w * 0.5f, yb + 32.0f, esc, 0, 0);
    cbAcaoP(120.0f, yb, "aj_database", rot, foco_vivo(cbDePl, -1, cbDeFoco >= cbDeNp), a * e);
    if (esc < 0.999f) gfx_sem_transformar(); }
  cbPeY[CB_DET] = y + 64.0f;
  #undef CB_DE_E
}

// ---- Listas na folha da Ilha (CB-27 Episodios, CB-28 e CF-22 Resenhas) ------
// "Lista" e "Ver todas" crescem da Ilha numa folha de 740 a direita; a cena abre
// atras. A linha em foco cresce no lugar com as acoes dela; ↑ ↓ andam, ← → vao
// de uma acao a outra, Voltar (ou "Cartões") recolhe a folha.
#define CB_FO_X   1132.0f
#define CB_FO_Y   31.0f
#define CB_FO_W   740.0f
#define CB_FO_XT  (CB_FO_X + 32.0f)
#define CB_FO_DIR (CB_FO_X + CB_FO_W - 32.0f)
enum { CB_FO_EPI = 1, CB_FO_RESEN };
static int   cbFo, cbFoUlt, cbFoZona, cbFoAcao;   // zona 0: linhas; 1: temporadas ou rodape
static float cbFoEV, cbFoP, cbFoPV, cbFoAfunda;
static float cbFoVis(void) { return anim_clamp(1.0f - 2.2f * cbFoE, 0.0f, 1.0f); }
static void cbFoAbrir(int qual) {
  cbFo = cbFoUlt = qual == CB_EPI ? CB_FO_EPI : CB_FO_RESEN; cbFoZona = cbFoAcao = 0;
  cbFoP = (float)(qual == CB_EPI ? cbEpCol : cbReFoco); cbFoPV = 0.0f;
}
static void cbFoFechar(void) {
  if (cbFo == CB_FO_EPI) cbEpNaTemp = 0;
  cbFo = 0;
}
static void cbFoBate(float d) { anim_borda_bater(&cbBorda, d); if (d == 0.0f) cbBorda.alvo = 0.0f; }
static int cbFoEvento(const SDL_Event *e) {
  SDL_Keycode k = e->key.keysym.sym;
  int d = k == SDLK_DOWN || k == SDLK_RIGHT ? 1 : -1, ok = (k == SDLK_RETURN || k == SDLK_KP_ENTER) && !e->key.repeat;
  int epi = cbFo == CB_FO_EPI, n = epi ? epVisiveis() : extras_n_comentarios();
  const CatItem *ci = cat_item(idx);
  if (e->type != SDL_KEYDOWN) return 1;
  if (cbVoltar(k, e)) { cbFoFechar(); return 1; }
  if (n < 1) return 1;
  if (k == SDLK_UP || k == SDLK_DOWN) {
    int cur = epi ? cbEpCol : cbReFoco;
    if (cbFoZona) {
      if ((d > 0) == (epi != 0)) { cbFoZona = 0; cbFoAcao = 0; } else cbFoBate(0.0f);
    } else if (cur + d >= 0 && cur + d < n) {
      if (epi) { cbEpTrocar(cur + d); cbCenaDx = 0.0f; cbCenaDy = (float)d; }
      else { cbReDe = -1; cbReFoco += d; cbReTxt = (CbTroca)CB_TROCA_PRONTA; }
      cbFoAcao = 0;
    } else if (d < 0 && epi) { cbFoZona = 1; cbFoAcao = 0; }
    else if (d > 0 && !epi) { cbFoZona = 1; cbFoAcao = 0; }
    else cbFoBate(0.0f);
    return 1;
  }
  if (k == SDLK_LEFT || k == SDLK_RIGHT) {
    if (epi && cbFoZona) {   // temporadas; depois da ultima, "Cartões"
      int nt = ci && ci->nTemporadas > 0 ? ci->nTemporadas : 1;
      if (cbFoAcao) { if (d < 0) cbFoAcao = 0; else cbFoBate((float)NV_MOTION_SHAKE_PX); }
      else if (temporada + d >= nt) cbFoAcao = 1;
      else if (temporada + d < 0) cbFoBate(-(float)NV_MOTION_SHAKE_PX);
      else { cbEpTemporadaIr(d); cbFoP = (float)cbEpCol; cbFoPV = 0.0f; }
    } else if (!cbFoZona && cbFoAcao + d >= 0 && cbFoAcao + d <= (epi ? 2 : 1)) cbFoAcao += d;
    else cbFoBate((float)d * (float)NV_MOTION_SHAKE_PX);
    return 1;
  }
  if (!ok) return 1;
  cbFoAfunda = 1.0f;
  if (epi) {
    const CatEp *ep = cbEp(cbEpCol);
    if (cbFoZona) { if (cbFoAcao) cbFoFechar(); else cbFoZona = 0; }
    else if (ep && cbFoAcao == 0) { detail_selecionar_episodio(ep->temporada, ep->episodio); pedReproduzir = 1; pedReproduzirExterno = 0; }
    else if (ep && cbFoAcao == 1) episodios_marcar_episodio(idx, ep->temporada, ep->episodio, !cbEpVisto(ep));
    else if (ep) episodios_menu_visto(idx, ep->temporada, ep->episodio, epOculto(ep) ? "" : ep->nome);
    return 1;
  }
  if (cbFoZona) { cbFo = 0; cbRwAbrir(CB_RW_ESCREVER); }
  else if (cbFoAcao == 0) { cbFo = 0; cbRwAbrir(CB_RW_LER); }
  else cbRwCurtir(cbReFoco);
  return 1;
}
// Botao da folha: em foco branco, com a letra escura (o material de dentro da Ilha).
static float cbFoBotao(float x, float y, float h, const char *ico, const char *rot, float f, float a) {
  float w = rot ? 56.0f + cbTextoLarg(TXT_CB_22B, rot) + 24.0f : h, s = 1.0f - 0.05f * cbFoAfunda * f;
  GfxRect r = { x + w * (1.0f - s) * 0.5f, y + h * (1.0f - s) * 0.5f, w * s, h * s };
  float c = anim_mistura(GFX_TOK_R(NV_C_GLASS_FG), 0.07f, f);
  if (a <= 0.002f) return w;
  if (f < 1.0f) gfx_cor(r, 0.5f, 1, 1, 1, 0.08f * a * (1.0f - f));
  if (f > 0.0f) gfx_cor(r, 0.5f, 0.97f, 0.975f, 0.98f, a * f);
  if (ico) gfx_icone((GfxRect){ rot ? x + 24.0f : x + (w - 22.0f) * 0.5f, y + (h - 22.0f) * 0.5f, 22.0f, 22.0f }, ico, c, c, c, a);
  if (rot) txt_desenhar_tom(txt_linha_bruta(TXT_CB_22B, rot, 255, 255, 255, 255), x + 56.0f, y + (h - 27.0f) * 0.5f, c, c, c, a);
  return w;
}
static void cbFoCena(const char *url, GfxRect r, float raio, float a, const CatEp *e) {
  const char *u = url && url[0] ? cbUrlTam(url, "w300") : NULL;
  GLuint t = u && !tex_falhou(u) ? tex_obter(u) : 0;
  if (t && e && epOculto(e)) t = gfx_desfocado(t, u);
  if (t) gfx_arte_cover_pb(r, t, tex_aspecto(u), raio, 0, 0.0f, a);
  else gfx_cor(r, raio / r.h, 1, 1, 1, 0.08f * a);
}
static void cbFoLinhaEp(int c, float y, float g, float a) {
  const CatEp *e = cbEp(c);
  char t1[160], t2[96], dur[32] = "";
  int visto, pct, min;
  float x = CB_FO_XT - 8.0f, wm = anim_mistura(150.0f, 300.0f, g), hm = wm * 169.0f / 300.0f, xt, fim = CB_FO_DIR + 8.0f, ap;
  GfxRect m = { x, y + 12.0f * g, wm, hm };
  if (!e || a <= 0.002f) return;
  visto = cbEpVisto(e); pct = cbEpPct(e); min = minutosDe(e->duracao);
  if (min > 0) cbDuracao(min, dur, sizeof dur);
  cbFoCena(e->thumb, m, anim_mistura(12.0f, 18.0f, g), a * (1.0f), e);
  if (pct > 0) {
    GfxRect tr = { m.x + 12.0f, m.y + m.h - 19.0f, m.w - 24.0f, 5.0f };
    gfx_cor(tr, 0.5f, 1, 1, 1, 0.3f * a); tr.w *= (float)pct / 100.0f;
    gfx_cor(tr, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), a);
  }
  cbEpRecuo(m, anim_mistura(12.0f, 18.0f, g), 30.0f, -(e->temporada * 1000 + e->episodio), visto && pct <= 0, 1.0f - g, a, a);
  // Em repouso: numero e nome, duracao embaixo.
  ap = a * anim_clamp(1.0f - 3.0f * g, 0, 1);
  if (ap > 0.002f) {
    TxtLinha l;
    snprintf(t1, sizeof t1, "%d  %s", e->episodio, epOculto(e) ? i18n("Sem spoilers") : e->nome);
    l = txt_linha_corta_bruta(TXT_CB_24B, t1, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 460.0f);
    txt_desenhar_alpha(l, x + 172.0f, y + 11.0f, ap * (visto && pct <= 0 ? 0.62f : 1.0f));
    cbTexto(TXT_CB_19M, dur, NV_C_GLASS_FG_66, x + 172.0f, y + 45.0f, ap);
  }
  // Em foco: titulo, sinopse, quanto falta e as acoes.
  ap = a * anim_clamp((g - 0.72f) / 0.28f, 0, 1);
  if (ap <= 0.002f) return;
  xt = x + 322.0f;
  snprintf(t1, sizeof t1, i18n("Episódio %d"), e->episodio);
  cbTexto(TXT_CB_19M, t1, NV_C_GLASS_FG_66, xt, y + 14.0f, ap);
  txt_cabe_bruta(TXT_CB_32B, epOculto(e) ? i18n("Sem spoilers") : e->nome, GFX_TOK_BYTES(NV_C_GLASS_FG), xt, y + 38.0f, fim - xt - 12.0f, 0.7f, ap);
  { const char *sin = epOculto(e) ? "" : e->sinopse;
    if (sin[0]) txt_bloco_corta_bruto(TXT_CB_22R, sin, GFX_TOK_BYTES(NV_C_GLASS_FG_88), xt, y + 84.0f, fim - xt - 12.0f, 29.0f, ap * GFX_TOK_A(NV_C_GLASS_FG_88), 2); }
  if (pct > 0 && min > 0) { char a1[32];
    if (min < 60) snprintf(a1, sizeof a1, "%d", min * pct / 100); else cbDuracao(min * pct / 100, a1, sizeof a1);   // "27 de 54 min"
    snprintf(t2, sizeof t2, i18n("%s de %s"), a1, dur); }
  else snprintf(t2, sizeof t2, visto && dur[0] ? "%s \xc2\xb7 %s" : "%s%s", visto ? i18n("Visto") : "", dur);
  cbTexto(TXT_CB_19M, t2, NV_C_GLASS_FG_66, xt, y + 155.0f, ap);
  { static char dono;
    float bx = x;
    int q = !cbFoZona ? cbFoAcao : -1;
    bx += cbFoBotao(bx, y + 199.0f, 56.0f, visto && pct <= 0 ? "aj_rotate-ccw" : "aj_play", pct > 0 ? i18n("Continuar") : visto ? i18n("Reassistir") : i18n("Assistir"), foco_vivo(&dono, 0, q == 0), ap) + 9.0f;
    bx += cbFoBotao(bx, y + 199.0f, 56.0f, visto ? "aj_circle-check" : "aj_check", NULL, foco_vivo(&dono, 1, q == 1), ap) + 9.0f;
    cbFoBotao(bx, y + 199.0f, 56.0f, "aj_ellipsis", NULL, foco_vivo(&dono, 2, q == 2), ap); }
}
static void cbFoLinhaRe(int i, float y, float g, float a) {
  const char *q = extras_comentario_usuario(i);
  int nt = extras_comentario_nota(i);
  char lin[96];
  float ap, x = CB_FO_XT, w;
  TxtLinha l;
  if (a <= 0.002f) return;
  cbInicial(q, x, y + 22.0f, 48.0f, TXT_CB_22B, a);
  l = txt_linha_corta_bruta(TXT_CB_24B, q && q[0] ? q : "Trakt", GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 420.0f);
  txt_desenhar_alpha(l, x + 64.0f, y + anim_mistura(31.0f, 19.0f, g), a);
  if (nt > 0) {
    snprintf(lin, sizeof lin, "%d/10", nt);
    w = cbTextoLarg(TXT_CB_32B, lin);
    cbTexto(TXT_CB_32B, lin, NV_C_GLASS_FG, CB_FO_DIR - w, y + anim_mistura(27.0f, 22.0f, g), a * anim_mistura(0.72f, 1.0f, g));
  }
  ap = a * anim_clamp((g - 0.72f) / 0.28f, 0, 1);
  if (ap <= 0.002f) return;
  cbReQuando(i, lin, sizeof lin);
  cbTexto(TXT_CB_19M, lin, NV_C_GLASS_FG_66, x + 64.0f, y + 49.0f, ap);
  cbReTrecho(i, x, y + 92.0f, TXT_CB_28M, 676.0f, 41.0f, -0.2f, 4, ap);
  { static char dono;
    int qa = !cbFoZona ? cbFoAcao : -1;
    float bx = x - 8.0f, by = y + 278.0f;
    bx += cbFoBotao(bx, by, 56.0f, "aj_book-open", i18n("Ler resenha"), foco_vivo(&dono, 0, qa == 0), ap) + 8.0f;
    cbReUtil(i, lin, sizeof lin);
    cbFoBotao(bx, by, 56.0f, "aj_thumbs-up", lin, foco_vivo(&dono, 1, qa == 1), ap); }
}
static void cbFoDesenhar(int s, float a) {
  int epi, n, c;
  float k, H, topo, fundo, passo, alta, y0, ai;
  GfxRect r;
  if (cbFo && (s != (cbFo == CB_FO_EPI ? CB_EPI : CB_RESEN) || cbSecao() != s)) cbFo = 0;
  if (anim_politica_reduzida) { cbFoE = cbRampa(cbFoE, cbFo ? 1.0f : 0.0f, cbDt, 120.0f); cbFoEV = 0.0f; }
  else cbFoE = anim_mola2(&cbFoEV, cbFoE, cbFo ? 1.0f : 0.0f, cbDt, cbFo ? 15.0f : 20.0f);
  if (cbFoE < 0.003f && !cbFo) { cbFoE = cbFoEV = 0.0f; return; }
  if (cbFoE > 0.997f && cbFo) { cbFoE = 1.0f; cbFoEV = 0.0f; }
  cbFoAfunda = anim_rampa(cbFoAfunda, 0.0f, cbDt, 160.0f);
  epi = cbFoUlt == CB_FO_EPI;
  n = epi ? epVisiveis() : extras_n_comentarios();
  if (n < 1) return;
  passo = epi ? 100.0f : 94.0f; alta = epi ? 276.0f : 356.0f;
  H = epi ? 1018.0f : fminf(1018.0f, 234.0f + alta + 22.0f + 94.0f * (float)(n < 6 ? n - 1 : 5));
  k = anim_politica_reduzida ? 1.0f : cbFoE;
  r = (GfxRect){ anim_mistura(1717.0f, CB_FO_X, k), CB_FO_Y, anim_mistura(155.0f, CB_FO_W, k), anim_mistura(64.0f, H, k) };
  a *= anim_politica_reduzida ? cbFoE : anim_clamp(cbFoE * 6.0f, 0, 1);
  plrui_material(r, anim_mistura(32.0f, 36.0f, k), 1, a);
  ai = a * anim_clamp((cbFoE - 0.35f) / 0.6f, 0, 1);
  if (ai <= 0.002f) return;
  topo = CB_FO_Y + (epi ? 142.0f : 88.0f); fundo = CB_FO_Y + H - (epi ? 0.0f : 102.0f);
  { GfxRecorteAnt cr = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
    static CbTxt vc;
    char lin[64];
    cbTexto(TXT_CB_32B, i18n(CB_NOME[epi ? CB_EPI : CB_RESEN]), NV_C_GLASS_FG, CB_FO_XT, CB_FO_Y + 24.0f, ai);
    if (epi) {
      static char dT, dF, dC;
      const CatItem *ci = cat_item(idx);
      int nt = ci && ci->nTemporadas > 0 ? ci->nTemporadas : 1, ini = temporada > 1 ? temporada - 1 : 0;
      const char *rc = i18n("Cartões");
      float wc = 48.0f + cbTextoLarg(TXT_CB_22B, rc) + 18.0f, x = CB_FO_XT - 12.0f, f = foco_vivo(&dC, 0, cbFoZona && cbFoAcao), c1;
      for (c = ini; c < nt; c++) {
        char nome[48];
        float w, at = foco_vivo(&dT, c, c == temporada), ff = foco_vivo(&dF, c, c == temporada && cbFoZona && !cbFoAcao), q;
        cbTemporadaNome(c, nome, sizeof nome);
        w = cbTextoLarg(TXT_CB_22B, nome) + 36.0f;
        if (x + w > CB_FO_DIR + 5.0f - wc - 8.0f) break;
        gfx_cor((GfxRect){ x, CB_FO_Y + 84.0f, w, 44.0f }, 0.5f, 1, 1, 1, ai * anim_mistura(0.12f * at, 0.97f, ff));
        q = anim_mistura(GFX_TOK_R(NV_C_GLASS_FG), 0.07f, ff);
        txt_desenhar_tom(txt_linha_bruta(TXT_CB_22B, nome, 255, 255, 255, 255), x + 18.0f, CB_FO_Y + 92.5f, q, q, q, ai * anim_mistura(0.66f, 1.0f, at));
        x += w + 4.0f;
      }
      x = CB_FO_DIR + 5.0f - wc; c1 = anim_mistura(GFX_TOK_R(NV_C_GLASS_FG), 0.07f, f);
      gfx_cor((GfxRect){ x, CB_FO_Y + 84.0f, wc, 44.0f }, 0.5f, 1, 1, 1, ai * anim_mistura(0.08f, 0.97f, f));
      gfx_icone((GfxRect){ x + 18.0f, CB_FO_Y + 95.5f, 21.0f, 21.0f }, "aj_gallery-horizontal", c1, c1, c1, ai);
      txt_desenhar_tom(txt_linha_bruta(TXT_CB_22B, rc, 255, 255, 255, 255), x + 48.0f, CB_FO_Y + 92.5f, c1, c1, c1, ai);
    } else {
      static char dE;
      gfx_cor((GfxRect){ CB_FO_XT, fundo, 676.0f, 1.0f }, 0, 1, 1, 1, 0.12f * ai);
      cbFoBotao(CB_FO_XT - 8.0f, fundo + 22.0f, 56.0f, "aj_pencil", i18n("Escrever resenha"), foco_vivo(&dE, 0, cbFoZona), ai);
      snprintf(lin, sizeof lin, i18n("%d de %d"), cbReFoco + 1, n);
      cbTextoVivo(&vc, TXT_CB_19M, lin, NV_C_GLASS_FG_66, CB_FO_DIR, fundo + 38.0f, 0.0f, 1, ai);
    }
    gfx_recorte_voltar(cr); }
  // As linhas: a em foco mora na segunda vaga; a primeira mostra a de tras.
  { float alvo = (float)(epi ? cbEpCol : cbReFoco), p, volta;
    GfxRecorteAnt cr = gfx_recorte_dentro(r.x, topo, r.w, fminf(fundo, r.y + r.h) - topo);
    if (anim_politica_reduzida) { cbFoP = alvo; cbFoPV = 0.0f; }
    else cbFoP = anim_mola2(&cbFoPV, cbFoP, alvo, cbDt, 14.0f);
    p = cbFoP; volta = fminf(p, 1.0f);
    y0 = topo + 8.0f + (epi ? 104.0f : 94.0f) * volta;   // o alto da linha em foco
    gfx_cor((GfxRect){ CB_FO_X + 12.0f, y0, CB_FO_W - 24.0f, alta }, 26.0f / alta, 1, 1, 1, 0.12f * ai * (cbFoZona ? 0.5f : 1.0f));
    for (c = (int)floorf(p) - 2; c <= (int)floorf(p) + 8; c++) {
      float d = (float)c - p, g = anim_clamp(1.0f - fabsf(d), 0, 1), y;
      if (c < 0 || c >= n) continue;
      if (d <= 0.0f) y = y0 + (d < -1.0f ? -(epi ? 104.0f : 94.0f) + (d + 1.0f) * passo : d * (epi ? 104.0f : 94.0f));
      else y = d < 1.0f ? y0 + d * (alta + 24.0f) : y0 + alta + 24.0f + (d - 1.0f) * passo;
      if (y > fundo || y + alta < topo) continue;
      if (epi) cbFoLinhaEp(c, y, g, ai * anim_clamp((fundo - y - 12.0f) / 110.0f, 0, 1));   // a ultima some no pe da folha
      else { cbFoLinhaRe(c, y, g, ai);
        if (c + 1 < n && g < 0.5f) gfx_cor((GfxRect){ CB_FO_XT, y + 93.0f, 676.0f, 1.0f }, 0, 1, 1, 1, 0.08f * ai * (1.0f - 2.0f * g)); }
    }
    gfx_recorte_voltar(cr); }
}

static void cbZerarSecoes(void) {
  cbFo = 0; cbFoE = cbFoEV = 0.0f; cbEpSobe = cbEpSobeV = cbEpSobeDe = 0.0f;
  if (cbRwAberta()) cbRwFechar();
  cbRwSaindo = 0; cbRwE = 0.0f; memset(cbRwCurtiu, 0, sizeof cbRwCurtiu); cbRwCurtindo = -1;
  cbEpCol = -1; cbEpTxtDe = -1; cbEpTxt = (CbTroca)CB_TROCA_PRONTA; cbEpSinA = 0.0f; cbEpSinAbs = -1;
  cbReaFoco = -1; memset(cbReaW, 0, sizeof cbReaW); memset(cbReaRot, 0, sizeof cbReaRot);
  cbElFoco = 0; cbElPos = cbElPosV = 0.0f; cbElDe = -1; cbElT = 10.0f; cbElTxt = (CbTroca)CB_TROCA_PRONTA;
  cbTrFechar();
  cbMuFoco = 1; cbMuFaixa = 0; cbMuTentou = 0;
  cbReFoco = cbReAcao = 0; cbReDe = -1; cbReT = 10.0f; cbReTxt = (CbTroca)CB_TROCA_PRONTA; cbReX = cbReXV = 0.0f;
  cbCiFoco = cbCiAcao = 0; cbCiDe = -1; cbCiT = 10.0f; cbCiTxt = (CbTroca)CB_TROCA_PRONTA;
  cbDeOrigem = 0; cbDeOT = 10.0f; cbDeAfunda = 0.0f;
  cbDeFoco = cbDeUlt = 0; cbDePlAfunda = 0.0f;
  cbDeNomeDe = cbDeNomeAnt = -1; cbDeNome = (CbTroca)CB_TROCA_PRONTA;
  memset(cbPeY, 0, sizeof cbPeY);
  cbRelZona = cbRelFoco = 0; cbRelRec = cbRelRecV = cbRelX = cbRelXV = 0.0f;
  cbTrFoco = 0; cbTrTxtDe = -1; cbTrTxt = (CbTroca)CB_TROCA_PRONTA; cbTrPos = cbTrPosV = 0.0f; cbTrTempo = 0.0f; cbTrTentou = 0; cbTrFade = 0.0f; cbTrVolta = 1.0f;
}
// Dono, 20/12/2026: as pranchas novas (CB-06, CB-16, CF-04, CF-19) poem o
// bloco no alto; a descida ate CB_PE_Y de 17/12 saiu. cbPeY segue medido.
static float cbDescer(int s) { (void)s; return 0.0f; }
static void cbConteudo(int s, float a, float t) {
  switch (s) {
    case CB_EPI:  cbEpisodios(a); break;
    case CB_PROG: cbProgresso(a); break;
    case CB_AVAL: cbAvaliacoes(a, t); break;
    case CB_SOBRE: cbSobre(a); break;
    case CB_ELENCO: cbElenco(a); break;
    case CB_COL: cbColecao(a); break;
    case CB_TRAIL: cbTrailers(a); break;
    case CB_MUSICA: cbMusica(a); break;
    case CB_RESEN: cbResenhas(a * (1.0f - anim_clamp(cbRwE, 0, 1))); break;
    case CB_CIT: cbCitacoes(a); break;
    case CB_DET: cbDetalhes(a, t); break;
    default: break;
  }
}
// Devolve 1 quando a secao usou a tecla. `ok`: 1 desceu, 2 subiu.
static int cbTeclaSecao(int s, SDL_Keycode k, int ok) {
  switch (s) {
    case CB_EPI: return cbEpTecla(k);
    case CB_AVAL: return cbReaTecla(k, ok);
    case CB_ELENCO: return cbElTecla(k, ok);
    case CB_COL: return cbColTecla(k, ok);
    case CB_TRAIL: return cbTrTecla(k, ok);
    case CB_MUSICA: return cbMuTecla(k, ok);
    case CB_RESEN: return cbReTecla(k, ok);
    case CB_CIT: return cbCiTecla(k, ok);
    case CB_DET: return cbDeTecla(k, ok);
    default: return 0;
  }
}

// ---- quadro -----------------------------------------------------------------
// Resolver a secao antes de desenhar o hero: so uma secao que realmente
// vai pintar o fundo opaco pode dispensar as camadas de baixo.
static int cbIniciarQuadro(void) {
  Uint32 agora = SDL_GetTicks();
  float dt = cbQuadroEm ? (float)(agora - cbQuadroEm) / 1000.0f : 0.0f;
  int s;
  if (dt > 0.1f) dt = 0.1f;
  cbQuadroEm = agora;
  cbDt = dt;
  cbEntraT += dt;
  cbConferirTitulo();
  cbMontar();
  cbVis = cbFunde(cbVis, nivel ? 1.0f : 0.0f, dt, NV_MOTION_VEIL_K);
  if (fabsf(cbVis - (nivel ? 1.0f : 0.0f)) < 0.004f) cbVis = nivel ? 1.0f : 0.0f;
  if (nivel) cbRev = 1.0f; else cbRev = cbRampa(cbRev, 1.0f, dt, CB_REV_MS);
  if (cbVis <= 0.002f && cbRev >= 1.0f) { cbVeuSec = -2; cbArteEntra = 1; return -1; }
  s = cbSecao();
  if (s < 0 && cbDe >= 0 && cbDe <= cbN) s = cbLista[cbDe];   // voltando ao hero
  return s;
}
static void cbDesenhar(int s) {
  if (s < 0) return;
  float a = cbVis, dt = cbDt, dx = 0.0f;
  int sai;
  cbCenaT += dt;
  if (s == CB_TRAIL && cbSecao() == CB_TRAIL) cbTrPasso();
  else if (cbTrDono && !trailer_cheia()) cbTrFechar();
  cbFundo(s, a, dt);
  // O texto do hero vive ate cbVis .62 (detail.c): o da secao so acende depois.
  a = anim_politica_reduzida ? cbMeia(a) : anim_clamp(1.6f * a - 0.6f, 0.0f, 1.0f);
  if (nivel) cbPreCarregar();   // a volta ao hero ja pediu na dica
  if (nivel && ehSerie()) {
    const CatItem *ci = cat_item(idx);
    if (ci && ci->nElenco > 0) extras_elenco_eps_pedir(ci->imdb, ci->tmdb);
  }
  if (anim_borda_passo(&cbBorda, dt, anim_politica_reduzida)) dx = cbBorda.x;
  // O que sai apaga seguindo a tecla enquanto o novo entra: um movimento so,
  // sem a tela vazia no meio (MOVIMENTO.md, regra 5).
  sai = cbSaida > 0.0f && cbDe > 0 && cbDe <= cbN && cbLista[cbDe] != s;
  if (sai) {
    cbSaida = cbRampa(cbSaida, 0.0f, dt, CB_SAI_MS);
    if (cbSaida > 0.002f) {
      float dy = cbDescer(cbLista[cbDe]) - (anim_politica_reduzida ? 0.0f : (float)cbDir * (float)NV_MOTION_ENTER_DY * (1.0f - cbSaida));
      if (dy != 0.0f) gfx_transformar(0, 0, 1, 0, dy);
      // Uma troca rapida nao pode fazer a nota saltar para o valor final nem
      // revelar barras que ainda nao haviam entrado.
      cbConteudo(cbLista[cbDe], a * (anim_politica_reduzida ? cbMeia(cbSaida) : anim_suave(cbSaida)), cbRelogioSaida);
      if (dy != 0.0f) gfx_sem_transformar();
    }
  } else cbSaida = 0.0f;
  cbChegaT += dt;
  if (cbChegaT >= 0.0f) {
    float dy = cbDescer(s);   // Sobre e Ficha: o pe do bloco em CB_PE_Y
    cbRelogio += dt;
    cbChegaA = cbRampa(cbChegaA, 1.0f, dt, 240.0f);
    cbChegaDy = anim_mola(cbChegaDy, 0.0f, dt, NV_MOTION_GLIDE_W);
    if (fabsf(cbChegaDy) < 0.2f) cbChegaDy = 0.0f;
    dy += cbChegaDy;
    // Voltando ao hero: a secao desce $motion-enter-dy enquanto apaga.
    if (!nivel && !anim_politica_reduzida) dy += (float)NV_MOTION_ENTER_DY * (1.0f - a);
    // M-20: o novo entra pelo lado de onde a tecla o traz e assenta em
    // cascata, do topo ao pe (gfx_cascata atrasa cada desenho pela altura).
    if (cbChegaT < CB_CHEGA_S && !anim_politica_reduzida)
      gfx_cascata((float)cbDir * 2.0f * (float)NV_MOTION_ENTER_DY, cbChegaT, CB_CHEGA_CASC, CB_CHEGA_DUR);
    if (dx != 0.0f || dy != 0.0f) gfx_transformar(0, 0, 1, dx, dy);   // sacode na horizontal (borda de ← →)
    cbConteudo(s, a * cbMeia(cbChegaA) * cbFoVis(), cbRelogio);
    if (dx != 0.0f || dy != 0.0f) gfx_sem_transformar();
    gfx_cascata(0, 0, 0, 1);
  }
  // Leitura e escrita da resenha (CB-14b, CB-14c) por cima da secao.
  if (s == CB_RESEN && cbSecao() == CB_RESEN) { cbRwPasso(dt); cbRwDesenhar(a); }
  else if (cbRwCurtindo >= 0) cbRwPasso(dt);
  else if (cbRwAberta() || cbRwSaindo) { cbRwFechar(); cbRwSaindo = 0; cbRwE = 0.0f; }
  cbFoDesenhar(s, a);
  cbLsSai = cbRampa(cbLsSai, colListaAberta ? 1.0f : 0.0f, dt, (float)NV_MOTION_EXIT_MS);
  { float sai = colListaAberta ? cbLsSai : fminf(cbLsSai, colListaEntrada);
    cbLogo(a * (1.0f - sai));   // a leitura e a escrita mantem o logo (A8Tl2, ogBNu)
    cbMenu(a * cbFoVis() * (1.0f - fmaxf(sai, anim_clamp(cbRwE, 0, 1))), dt); }
  // CF-12: com o trilho Mais como este espiando no pe da Colecao, ele ja diz o que vem;
  // no Elenco (CB-07) e com o trilho em foco (CS-07, CF-14) a dica aparece.
  // Dono, 20/12/2026: Episodios, Progresso, Avaliacoes e Sobre sem a dica de
  // baixo (CB-02 a CB-06 nao a tem).
  if (!(cbRelHost(s) && s == CB_COL && !cbRelZona) && s != CB_EPI && s != CB_PROG && s != CB_AVAL && s != CB_SOBRE && s != CB_RESEN)
    cbDica(cbProximaNome(), a * (1.0f - anim_clamp(cbRwE, 0, 1)));
}

// ---- teclas -----------------------------------------------------------------
static void cbIrPara(int pos) {
  if (pos == cbAt) return;
  cbVoltaSecPendente = -2;
  cbTrFechar();
  cbFo = 0;
  cbTrTempo = 0.0f; cbTrTentou = 0;
  if (pos == cbDe && cbSaida > 0.0f) {
    // Inverteu no meio: as duas trocam de papel a partir da pose atual.
    float o = cbSaida, r = cbRelogioSaida;
    cbChegaDy = -(float)cbDir * (float)NV_MOTION_ENTER_DY * (1.0f - o);
    cbSaida = cbChegaA; cbRelogioSaida = cbRelogio;
    cbChegaA = o; cbRelogio = r; cbChegaT = CB_CHEGA_S;
    cbDe = cbAt;
  } else {
    // Com a tecla presa as secoes do caminho nem aparecem: sai a que estava.
    if (cbAt > 0 && cbChegaA >= cbSaida) { cbDe = cbAt; cbSaida = cbChegaA; cbRelogioSaida = cbRelogio; }
    else if (cbAt <= 0) { cbDe = cbAt; cbSaida = 0.0f; }
    cbChegaA = cbChegaDy = 0.0f; cbRelogio = 0.0f;
    cbChegaT = cbDe > 0 && !anim_politica_reduzida ? -CB_CHEGA_ESPERA : 0.0f;
  }
  cbDir = pos > cbAt ? 1 : -1;
  cbAt = pos;
  cbCenaT = CB_CENA_ESPERA_S - CB_CORTINA_ESPERA_S;
  cbCenaDx = 0.0f; cbCenaDy = (float)cbDir; cbTrilhoT = 0.0f;
  cbEpNaTemp = 0;
  cbUltTecla = SDL_GetTicks();
  // Episodios usa o foco da pagina (OK, segurar OK, comentarios do episodio
  // seguem foco.fileira); as outras secoes deixam a fileira fora da tira.
  if (cbSecao() == CB_EPI) { cbEpTempo = 0.0f; cbEpTxt = (CbTroca)CB_TROCA_PRONTA; cbEpSinA = 0.0f; cbEpSincronizar(); }
  else if (foco.fileira == SEC_EPISODIOS) foco.fileira = SEC_DETALHES;
  // Musica: a previa embutida vive enquanto a fileira e SEC_MUSICAS
  // (detail_atualizar); sair da secao a para.
  cbMuTentou = 0;
  if (cbSecao() == CB_MUSICA) foco.fileira = SEC_MUSICAS;
  else if (foco.fileira == SEC_MUSICAS) foco.fileira = SEC_DETALHES;
}
static void cbEntrar(void) {
  cbConferirTitulo();
  cbMontar();
  if (cbN < 1) return;
  { // Descendo de novo antes de a secao apagar: ela volta de onde estava.
    float viva = cbVis > 0.02f && cbDe == 1 ? cbChegaA : 0.0f;
    cbIrPara(1);
    cbChegaA = viva;
    if (viva > 0.0f) cbChegaT = CB_CHEGA_S; }
  cbSaida = 0.0f;
  cbEntraT = 0.0f;
  nivel = 1;
}
static void cbVoltarHero(void) {
  cbVoltaSecPendente = -2;
  cbEpNaTemp = 0;
  cbTrFechar();
  cbRelZona = 0;
  if (foco.fileira == SEC_MUSICAS) foco.fileira = SEC_DETALHES;
  cbDe = cbAt;
  cbAt = 0; cbSaida = 0.0f;
  nivel = 0;
  botao = 0;
  cbRev = anim_politica_reduzida || cbVis < 0.5f ? 1.0f : 0.0f;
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
    // No cartao do carrossel (CB-23) o primeiro Baixo so estica o cartao.
    if (e->type == SDL_KEYDOWN && k == SDLK_DOWN && cbN >= 1 && !(carro && !carCheia)) { cbEntrar(); return 1; }
    return 0;
  }
  s = cbSecao();
  if (s < 0) { cbVoltarHero(); return 1; }
  if (cbFo) return cbFoEvento(e);
  // OK no episodio e o da pagina: tocar, segurar para o menu, revelar.
  // Na linha das temporadas o OK devolve o foco a tira (nao toca nada).
  if (s == CB_EPI && cbEpNaTemp && (k == SDLK_RETURN || k == SDLK_KP_ENTER)) {
    if (e->type == SDL_KEYUP) { if (cbEpNaTemp == 2) cbFoAbrir(CB_EPI); else { cbEpTempAplicar(); cbEpNaTemp = 0; } }
    return 1;
  }
  if (s == CB_EPI && (k == SDLK_RETURN || k == SDLK_KP_ENTER)) { cbEpSincronizar(); return 0; }
  if (e->type == SDL_KEYUP) {
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER) cbTeclaSecao(s, k, 2);
    return 1;
  }
  cbUltTecla = SDL_GetTicks();
  if (cbVoltar(k, e)) { cbVoltarHero(); return 1; }
  if ((k == SDLK_UP || k == SDLK_DOWN) && (cbRelVertical(s, k) || cbDeVertical(s, k))) return 1;
  // Episodios com mais de uma temporada: Cima para primeiro na linha das
  // temporadas; outro Cima segue para a secao anterior. Baixo volta a tira.
  if (s == CB_EPI && (k == SDLK_UP || k == SDLK_DOWN)) {
    const CatItem *ci = cat_item(idx);
    if (cbEpNaTemp) { cbEpTempAplicar(); cbEpNaTemp = 0; if (k == SDLK_DOWN) return 1; }
    else if (k == SDLK_UP) { cbEpNaTemp = ci && ci->nTemporadas > 1 ? 1 : 2; cbEpTempAlvo = temporada; return 1; }
  }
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
