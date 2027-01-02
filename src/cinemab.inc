#include <limits.h>
#include "pessoa.h"
#include "folhaplr.h"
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
#include "dados.h"
#include "equipe.h"
#include "qrtex.h"
#include "detail_troca.inc"
#include "capitulos_titulo.h"
#include "corviva.h"

// Pagina corrida (corrida.inc): o que o motor chama antes de inclui-la.
static int  cbCorComposta(int s);
static int  cbCorTemColecao(void);
static void cbCorZerar(void);
static void cbCorEntrar(int s, int dir);
static int  cbCorVertical(int s, SDL_Keycode k);
static int  cbCorTecla(int s, SDL_Keycode k, int ok);
static int  cbCorConteudo(int s, float a, float t);
static void cbCorFundo(float a);
static int  cbCorItem(int s);
static void cbCorVolta(int s, int item);

enum { CB_EPI, CB_PROG, CB_AVAL, CB_SOBRE, CB_ELENCO, CB_COL, CB_TRAIL, CB_MUSICA, CB_RESEN, CB_CIT,
       CB_DET, CB_REL, CB_NSEC };
static const char *const CB_NOME[CB_NSEC] = {
  "Episódios", "Progresso", "Avaliações", "Sobre", "Elenco", "Coleção", "Trailers", "Música",
  "Resenhas", "Citações", "Detalhes", "Mais como este" };
static int parteAtualColecao(void);
static const char *cbUrlTam(const char *u, const char *tam);
static void cartazColecao(GfxRect r, const char *po, float a);

// ---- medidas das pranchas (CB-02 a7mk1, CB-18 I8mxJ) ----------------------
// Tamanho da interface: as medidas abaixo sao da prancha de 1920x1080. Cada ajuda
// prende a medida a uma borda da tela virtual, com a margem no mesmo pixel real:
// esquerda (120), direita (120), pe e topo (35, a capsula do relogio). A 100% devolvem v.
#define CB_XE(v) ((v) + (ANC(120.0f) - 120.0f))
#define CB_XD(v) ((v) + (NV_TELA_W - ANC(120.0f) - 1800.0f))
#define CB_Y(v)  ((v) + (NV_TELA_H - NV_TELA_BASE_H))
#define CB_TP(v) ((v) + (ANC(35.0f) - 35.0f))
#define CB_LARG  (CB_XD(1800.0f) - CB_XE(120.0f))   // 1680
#define CB_MARGEM      CB_XE(120.0f)
#define CB_TRILHO_DIR  (NV_TELA_W - ANC(48.0f))  // borda direita do trilho de secoes (a da Ilha)
#define CB_TRILHO_TXT  (CB_TRILHO_DIR - 48.0f)  // borda direita dos nomes
#define CB_TRILHO_Y    CB_TP(136.0f)   // primeira marca em repouso; de 20 em 20
#define CB_TRILHO_PASSO 20.0f
#define CB_TRILHO_AY   CB_TP(140.0f)   // aberto, com os nomes: de 36 em 36, acima de "Lista"
#define CB_TRILHO_APASSO 36.0f
#define CB_TRILHO_FICA_S 1.6f    // aberto por este tempo depois de trocar de secao
#define CB_LOGO_X      CB_XE(120.0f)
#define CB_LOGO_Y      CB_TP(44.0f)
#define CB_LOGO_H      36.0f
#define CB_LOGO_WMAX   356.0f
#define CB_DICA_Y      CB_Y(968.0f)   // "⌄ Citações": rotulo 26/600 em y 972
#define CB_DICA_ICONE  26.0f
#define CB_DICA_VAO    8.0f
#define CB_IMAGENS     6        // secoes de arte escolhida (Avaliacoes..Detalhes)

// ---- estado ----------------------------------------------------------------
static int   cbLista[CB_NSEC + 1], cbN;   // [0] = Visao geral (-1); 1..cbN secoes
static int   cbAt, cbDe = -1;             // posicao atual e a que esta saindo
static VeuMola cbMov;
static float cbVis;                       // 0 hero .. 1 secoes
static float cbSaida;                     // opacidade do conteudo que sai
static float cbChegaA = 1.0f, cbChegaDy;  // a do que entra, e o que falta andar ao inverter
static float cbRelogio;                   // segundos desde que o conteudo novo entrou
static float cbRelogioSaida;              // preservar o ponto da animacao ao sair
static Uint32 cbUltTecla, cbQuadroEm;
static float cbMenuW;                      // trilho: 0 so as marcas .. 1 com os nomes (rampa)
static float cbTrilhoT = 9.0f;             // segundos desde a ultima troca de secao
static float cbFoE;                        // folha de lista aberta (0..1)
enum { CB_FO_EPI = 1, CB_FO_RESEN, CB_FO_ELENCO, CB_FO_REL, CB_FO_TRAIL, CB_FO_MUSICA };
static int   cbFo, cbFoQr;                 // qual lista; na Musica, o QR do album no lugar das faixas
static void cbLfEpNumero(int num, float a);
static int cbFolhaVitrine(int q) {
  return q >= CB_FO_EPI && q <= CB_FO_TRAIL;
}
static float cbLfA(void);
static void  cbLfRelFundo(float a);
static int   cbFoAba, cbFoCur;             // Elenco: 0 elenco, 1.. grupos da equipe; linha em foco (Elenco, Faixas)
static float cbFoVis(void);
static void cbFoAbrir(int s);
static int  cbFoUlt;
static float cbVitT;
static int  cbFoLado(int acao);            // cinemablista.inc: a acao `acao`, ao lado da lista, tem o foco
static float cbLiParado;
static void cbTodos(float y, int foco, float a);
static float cbEpTempX = 120.0f;   // margem da linha "Ver todos · temporadas"
static float cbTodosW(void);
static void cbGrande(GfxRect r, const char *url, float raio);
static void cbGrandeOculto(int o);
static int  cbGrandeParado(void);
static void cbTrFechar(void);
static float cbDeMarca(const char *logo, float x, float y, float hMax, float wMax, float a);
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
static int   cbEpNaTemp, cbEpTrocaDir, cbEpLinhaUlt;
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

// Has the person watched any episode of this show, by the app's own marks? They
// come from every source (Simkl, the Nuvio account, this device), while
// extras_progresso_serie only has an answer after Trakt's. Counted like the
// section itself (cbProgDados): episodes of the list, without the specials.
// Asked on every frame, so it is looked up again only when something changed.
static int cbEpVisto(const CatEp *e);
static int cbAlgumVisto(void) {
  static char rId[64];
  static unsigned rCat, rEps, rVisto, rCiclo;
  static int rIdx = -1, sim;
  const CatItem *ci = cat_item(idx);
  unsigned c = cat_revisao(), e = cat_versao_episodios(), v = vistoep_revisao();
  int i, n, mesma = rCiclo == ciclo && rId[0] && idbase_mesmo(rId, idxImdb);
  // The catalog is replaced by another thread, also while this page is being
  // drawn: until revalidarIdx runs, another title, or none, is in this place.
  if (!ci || !idxImdb[0] || !idbase_mesmo(ci->imdb, idxImdb)) return mesma && sim;
  if (mesma && rIdx == idx && rCat == c && rEps == e && rVisto == v) return sim;
  n = cat_n_episodios(idx);
  // Continue watching rebuilt with the page open leaves the show without its
  // episodes for some frames: the answer stays, and so does who is on the section.
  if (mesma && n < 1) return sim;
  idbase_copiar(ci->imdb, rId, sizeof rId);
  rIdx = idx; rCiclo = ciclo; rCat = c; rEps = e; rVisto = v; sim = 0;
  if (!vistoep_contar(ci->imdb)) return 0;
  for (i = 0; i < n && !sim; i++) {
    const CatEp *ep = cat_episodio(idx, i);
    sim = ep && ep->temporada > 0 && cbEpVisto(ep);
  }
  return sim;
}
// Quais secoes tem dado. Pular as vazias e regra do contrato de navegacao.
static int cbTem(int s) {
  const CatItem *ci = cat_item(idx);
  if (!ci) return 0;
  switch (s) {
    // Temporada sem episodio na lista nao leva a secao embora: a linha das
    // temporadas e o caminho de volta para as outras.
    case CB_EPI:    return ehSerie() && (secaoN(SEC_EPISODIOS) > 0 || (nTemporadasReais() > 1 && cat_n_episodios(idx) > 0));
    case CB_PROG: {
      // Serie: algum episodio visto ou um comecado (o ponto salvo ja conta).
      if (ehSerie()) {
        int v = 0, t = 0;
        extras_progresso_serie(&v, &t);
        return (t > 0 && v > 0) || (ci->progresso > 0 && ci->temporada > 0) || cbAlgumVisto();
      }
      return ci->progresso > 0;
    }
    case CB_AVAL:   return 1;
    case CB_SOBRE:  { const char *s0 = sinopseDe(idx); return s0 && s0[0]; }
    // Na pagina corrida o elenco mora na tela do Sobre; sem sinopse, fica a sua.
    case CB_ELENCO: return ci->nElenco > 0 && !(ajustes_pagina_corrida() && sinopseDe(idx) && sinopseDe(idx)[0]);
    // Filme numa colecao com mais de uma parte (CF-12; SEC_COLECAO).
    // Pagina corrida: Colecao (ou Temporadas) e Trailers sao uma tela so.
    case CB_COL:    return ajustes_pagina_corrida() ? cbCorTemColecao() || extras_n_trailers() > 0
                          : !ehSerie() && extras_n_colecao() > 1 && !extras_colecao_do_autor();
    case CB_TRAIL:  return !ajustes_pagina_corrida() && extras_n_trailers() > 0;
    case CB_MUSICA: return secaoN(SEC_MUSICAS) > 0 || (ajustes_pagina_corrida() && extras_n_comentarios() > 0);
    case CB_RESEN:  return !ajustes_pagina_corrida() && extras_n_comentarios() > 0;
    case CB_CIT:    return secaoN(SEC_FRASES) > 0;
    case CB_DET:    return 1;
    case CB_REL:    return !ajustes_pagina_corrida() && extras_n_relacionados() > 0;
  }
  return 0;
}
static int cbVoltaSecPendente = -2, cbVoltaItem, cbVoltaAba;
static int cbRelFoco, cbElFoco, cbColFoco;   // as secoes de onde se abre outro titulo
static float cbRelPos, cbElPos, cbColPos;
static int cbModo(void);
static int cbFoTem(int s);
static void cbEpSincronizar(void);
static int cbItemSecao(void) {
  int s = cbSecao();
  if (s == CB_ELENCO && cbFo && cbFoAba) return cbFoCur;   // a pessoa da equipe, na aba dela
  if (ajustes_pagina_corrida() && (s == CB_SOBRE || s == CB_DET)) return cbCorItem(s);
  return s == CB_REL ? cbRelFoco : s == CB_ELENCO ? cbElFoco : s == CB_COL ? cbColFoco : 0;
}
static int cbAbaSecao(void) { return cbSecao() == CB_ELENCO && cbFo ? cbFoAba : 0; }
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
      // O item de onde a pessoa saiu, e a lista se era nela que estava (cbIrPara).
      if (cbSecao() == CB_REL) cbRelPos = (float)(cbRelFoco = cbVoltaItem);
      else if (cbSecao() == CB_ELENCO && !cbVoltaAba) cbElPos = (float)(cbElFoco = cbVoltaItem);
      else if (cbSecao() == CB_COL) cbColPos = (float)(cbColFoco = cbVoltaItem);
      else if (ajustes_pagina_corrida() && (cbSecao() == CB_SOBRE || cbSecao() == CB_DET)) cbCorVolta(cbSecao(), cbVoltaItem);
      else if (cbSecao() == CB_EPI) cbEpSincronizar();
      if ((cbModo() || cbVoltaAba) && cbFoTem(cbSecao())) cbFoAbrir(cbSecao());
      if (cbVoltaAba && cbFo) { cbFoAba = cbVoltaAba; cbFoCur = cbVoltaItem; cbVoltaAba = 0; }
    }
  }
  if (cbAt > cbN) cbAt = cbN;
}
static void cbPrepararVolta(int sec, int item, int aba) { cbVoltaSecPendente = sec; cbVoltaItem = item; cbVoltaAba = aba; }
static void cbReiniciar(void) {
  const CatItem *ci = cat_item(idx);
  int voltaSec = cbVoltaSecPendente;
  cbVoltaSecPendente = -2;
  memset(cbFoco, 0, sizeof cbFoco);
  cbZerarSecoes();
  cbCorZerar();
  cbAt = 0; cbDe = -1; cbMov=(VeuMola){0}; cbVis = 0.0f; cbRev = 1.0f; cbSaida = 0.0f; cbRelogio = 0.0f;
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
    case CB_MUSICA: ordem = 7; break;
    case CB_REL:    ordem = 8; break;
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
#define CB_VB(al) ((NV_C_BG_NEUTRAL & NV_C_CORRIDA_C_FFFFFF_00) | (al))
static const CbDeg CB_V_EPI   = { 7, { 0, .17f, .33f, .58f, .75f, .998f, 1 },
                                  { CB_VB(0x80u), CB_S00, CB_S00, CB_VB(0xB8u), CB_VB(0xF2u), CB_SBG, CB_SBG } };
// Horizontais (da esquerda) e de base (de baixo para cima, ja virados).
// Radiais do canto esquerdo (Pencil "R c=0,cy s=2rx x 2ry"). Antes viravam um
// degrade de baixo para cima e apagavam a arte inteira na base (a direita
// tambem); na prancha so escurecem atras do texto.
// CF-12 (Colecao) e CF-17 (Resenhas do filme): as rampas proprias das pranchas.

// CS-07 e CF-14: com o trilho Mais como este em foco a secao recolhe e a arte
// volta no alto; a base fecha antes, atras dos cartazes.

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
// Os mesmos veus escritos com paradas correspondentes (pontos extras em cima da
// reta), para um poder virar o outro parada a parada: a troca de secao desenha
// UM par de veus, e nao dois sobrepostos.
#define CB_VC(al) ((NV_C_BG_NEUTRAL & NV_C_CORRIDA_C_FFFFFF_00) | (al))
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
// Um veu so para todas as paginas (26/12): o texto mora embaixo em todas, e a luz
// da base nao pisca na troca de cena.
static CbVeu cbVeuDaSecao(int s) { CbVeu r = { CB_V_EPI, CB_N_NADA, 1 }; (void)s; return r; }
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
  // O alfa sobre o plano de video (Trailers) fica nas passadas originais.
  if (s != CB_TRAIL && emTransicao && gfx_veus_cb(&CB_V_EPI, &CB_N_NADA, 1, a)) return;
  cbDegrade(&CB_V_EPI, 0, a);
}

// Fundo da secao: $bg-neutral, a arte que sai e a que entra por opacidade
// ($motion-veil-k). A troca so comeca com a textura nova pronta; ate la fica
// a anterior (cinema-b.md · Artes, carga e memoria).
static float cbTrFade;   // previa do trailer na tela (secao Trailers)
// A curva da cortina: parte macia e assenta sem repique.
static float cbCortina(float p) { return anim_suave(p * 0.55f + anim_saida(p) * 0.45f); }
// Nenhuma pagina amplia a arte desde 26/12; o enquadramento fica para o futuro.
static float cbArteZoom(int s) { (void)s; return 1.0f; }
static void cbArteFundo(GLuint tex, float aspecto, float z, float a) {
  dethero_fundo_em((GfxRect){ 0, z > 1.0f ? -0.1f * NV_TELA_H : 0.0f, NV_TELA_W * z, NV_TELA_H * z }, tex, aspecto, a);
}
static void cbFundoFixo(GLuint tex, float aspecto, int s) {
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
      s != CB_TRAIL && s != CB_PROG && gfx_fundo_fixo(tn, tex_aspecto(cbArte), CB_EPI, cbFundoFixo)) return;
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
  // Previa do trailer tocando atras da pagina: o furo, e a arte se apaga por
  // cima dele; os veus continuam por cima, com alfa (como no hero).
  if (s == CB_TRAIL && cbTrFade > 0.005f) {
    gfx_furo(tela);
    if (cbTrFade < 0.995f && tn) cbArteFundo(tn, tex_aspecto(cbArte), cbArteZ, a * (1.0f - cbTrFade));
  }
  if (cbFoE > 0.0f && cbFoUlt == CB_FO_REL) cbLfRelFundo(a * cbLfA());   // o titulo em foco toma a cena
  if (cbFoE > 0.0f) cbVeuPintar(&cbVeuAgora, a);   // com a lista, o item continua a esquerda sobre o mesmo veu
  else if (veuAnda) cbVeuPintar(&cbVeuAgora, a);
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
  if (tex && ajustes_pagina_corrida()) {
    // Pagina corrida: mesmo peso para todo logo (11.000 px2, ate 280 x 72), na
    // margem e na linha do relogio.
    float asp = tex_aspecto(arq), h, w, fr, fg, fb;
    if (asp <= 0.0f) asp = 1.0f;
    h = sqrtf(11000.0f / asp); w = h * asp;
    if (h > 72.0f) { h = 72.0f; w = h * asp; }
    if (w > 280.0f) { w = 280.0f; h = w / asp; }
    gfx_tex_aspect_atual = 0.0f;
    gfx_rect((GfxRect){ ANC(96.0f), CB_TP(63.0f) - h * 0.5f, w, h }, tex,
             tex_logo_tom_unico(arq) == 1 || (tex_cor_fundo(arq, &fr, &fg, &fb) == 2 && tex_luminancia(arq) < 80) ? GFX_MARCA : GFX_TEXTO, 0, 0, 0, 0.0f,
             GFX_TOK_RGB(NV_C_GLASS_FG), a);
    return;
  }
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
// O lugar de uma imagem que ainda nao chegou, ou que nao existe, com o canto da
// propria peca: em capsula, um retrato 2:3 virava um oval com pontas.
static void cbPlaca(GfxRect r, float raioPx, float a) {
  float raio = raioPx / r.h;
  if (a <= 0.002f || r.w <= 0) return;
  if (ajustes_vidro()) gfx_vidro_chip(r, raio, 0.0f, a);
  gfx_cor(r, raio, GFX_TOK_RGB(NV_C_GLASS_CHIP), GFX_TOK_A(NV_C_GLASS_CHIP) * a);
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
  gfx_degrade_radial((GfxRect){ NV_TELA_W - 640.0f, 0.0f, 640.0f, 560.0f + 200.0f * o }, 1.0f, 0.32f, 0.75f, 0.75f, 3, vp, vc);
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
  x = CB_XD(1800.0f) - w;   // CB-01: na ponta direita, na linha de base do Hero
  gfx_icone((GfxRect){ x, CB_DICA_Y + 3.0f, CB_DICA_ICONE, CB_DICA_ICONE }, "aj_chevron-down",
            GFX_TOK_RGB(NV_C_GLASS_FG_66), GFX_TOK_A(NV_C_GLASS_FG_66) * a);
  txt_desenhar_alpha(l, x + CB_DICA_ICONE + CB_DICA_VAO, CB_DICA_Y + (31.0f - (float)l.h) * 0.5f,
                     a * GFX_TOK_A(NV_C_GLASS_FG_88));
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
  if (a > 0.002f) linhaPintar(l, cor, x, y - txt_degrau_sobe(est), a);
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
static float cbEpTempY = CB_EP_TEMP_Y;   // a pagina corrida poe a linha no alto
static float cbTempY(void) { return cbEpTempY != CB_EP_TEMP_Y ? cbEpTempY : CB_Y(CB_EP_TEMP_Y); }
static float cbTempX(void) { return cbEpTempY != CB_EP_TEMP_Y ? cbEpTempX : CB_XE(120.0f); }
#define CB_EP_TXT_X    CB_XE(792.0f)
#define CB_EP_META_Y   CB_Y(860.0f)    // sem sinopse; ela empurra as duas para cima
#define CB_EP_TIT_Y    CB_Y(904.0f - CB_TOPO(52.0f, 1.05f))
#define CB_EP_SIN_PE   CB_Y(959.0f)    // pe do bloco de texto
#define CB_EP_SIN_W    640.0f
#define CB_EP_SIN_LEAD 35.0f
#define CB_EP_DATA_Y   CB_Y(997.0f)
static const float CB_EP_SX[6] = { -528, -204, 120, 1464, 1788, 2112 };
static const float CB_EP_SO[6] = { 0, 0.4f, 1, 1, 0.4f, 0 };
static int   cbEpCol = -1, cbEpTxtDe = -1;   // cbEpTxtDe: indice absoluto do texto que sai
static float cbEpPos, cbEpPosV, cbEpTempo;
static CbTroca cbEpTxt = CB_TROCA_PRONTA;
static int   cbEpSinAbs = -1;                // sinopse na tela
static float cbEpSinA;
static float cbEpSobe, cbEpSobeV, cbEpSobeDe;   // quanto a sinopse levanta o titulo (e o do texto que sai)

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
  // On the hero the row follows Play's episode (sincronizarEpisodioPadrao),
  // which can still change: the next section's artwork is asked for before the
  // watched marks arrive, and kept the column of the first answer.
  if (cbEpCol < 0 || cbEpCol >= n || (!nivel && cbEpCol != foco.colunaLembrada[SEC_EPISODIOS])) {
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
  desc_episodios(idx, temporadaEm(temporada));   // ausente ou cortada pelo teto da lista (#787)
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
    if (e && e->temporada == ci->temporada && e->episodio == ci->episodio && ci->progresso > 0 && ci->progresso < 90) { cbEpCol = c; break; }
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
  // Antes da primeira temporada fica "Ver todos" (cbEpNaTemp 2).
  if (cbEpNaTemp && (k == SDLK_LEFT || k == SDLK_RIGHT)) {
    int d = k == SDLK_RIGHT ? 1 : -1;
    if (cbEpNaTemp == 2) { if (d < 0 || nt < 2) return 0; cbEpNaTemp = 1; cbEpTempAlvo = temporada; cbEpTempT = 0.0f; return 1; }
    if (cbEpTempAlvo + d < 0) { cbEpTempAplicar(); cbEpNaTemp = 2; return 1; }
    if (cbEpTempAlvo + d >= nt) return 0;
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
    *r = (GfxRect){ CB_XE(x), CB_Y(anim_mistura(812.0f, 621.0f, g)), w, w * 9.0f / 16.0f }; }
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
  cap = (GfxRect){ c.x + 24.0f, pe - BT_FINO, bt_larg("aj_play", rot, NULL, BT_FINO), BT_FINO };
  if (fim) {
    const char *sv = i18n("Visto");
    static const float FUNDO[3] = { 0.051f, 0.067f, 0.086f };
    float w1 = 43.0f + cbTextoLarg(TXT_CB_20M, sv) + 14.0f;
    GfxRect v = { cap.x, pe - BT_FINO - 4.0f, w1 + cap.w + 4.0f, BT_FINO + 8.0f };
    gfx_cor(v, 0.5f, FUNDO[0], FUNDO[1], FUNDO[2], 0.78f * a);
    movfoco_fio(v, 0.17f, a);
    cbIcone("aj_check", v.x + 18.0f, v.y + 16.0f, 20.0f, NV_C_GLASS_FG, a);
    cbTexto(TXT_CB_20M, sv, NV_C_GLASS_FG, v.x + 45.0f, v.y + 14.0f, a);
    cap.x += w1; cap.y = v.y + 4.0f;
  }
  // O foco mora no botao do cartao; na linha das temporadas ele volta a vidro.
  { static char dono;
    bt(cap.x, cap.y, BT_FINO, fim ? "aj_rotate-ccw" : "aj_play", rot, NULL, 1.0f, NULL, foco_vivo(&dono, 0, !cbEpNaTemp && !cbFo), BT_PAGINA, a); }
  if (pct > 0 && min > 0) {
    char t[32], lin[64];
    cbDuracao((min * (100 - pct) + 99) / 100, t, sizeof t);
    snprintf(lin, sizeof lin, i18n("%s restantes"), t);
    cbTexto(TXT_CB_22M, lin, NV_C_GLASS_FG_88, dir - cbTextoLarg(TXT_CB_22M, lin), cap.y + 8.5f, a);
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
  float x = CB_XE(120.0f), y = CB_EP_DATA_Y, k, h, dy;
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
  float x0 = cbTempX() + cbTodosW() + 30.0f, x = x0, y = cbTempY();
  const int reta = cbEpTempY != CB_EP_TEMP_Y;   // pagina corrida: todos os rotulos na mesma linha de base
  int n = epVisiveis(), c, min = 0;
  int nt = ci && ci->nTemporadas > 0 ? ci->nTemporadas : 1, k;
  int nasce = anim_dt_quadro <= 0.0f || anim_politica_reduzida || anim_quadro_id - visto > FOCO_VIVO_VAO;
  visto = anim_quadro_id;
  int marca = cbEpNaTemp == 1 ? cbEpTempAlvo : temporada;   // a do destaque, antes de a tira trocar
  if (nt > CB_EP_TEMPS) nt = CB_EP_TEMPS;
  if (nt > 1) {
    // A anterior, a atual e as seguintes ate caber. A selecionada conserva a cor.
    // A mola e o reflexo so entram quando o foco sobe para a aba.
    int ini = marca > 0 ? marca - 1 : 0, cortou = 0;
    float rit = 1.0f - expf(-(float)NV_MOTION_FOCUS_K * cbDt);
    if (ini > 0) x += 32.0f;
    for (k = 0; k < nt; k++) {
      float w = 0.0f, alvo = 0.0f, atual = foco_vivo(&dono, k, k == marca), f = foco_vivo(&donoF, k, cbEpNaTemp == 1 && k == marca);
      if (k < ini) x = x0 - 40.0f * (float)(ini - k);
      if (k >= ini && !cortou) {
        cbTemporadaNome(k, nome, sizeof nome);
        w = cbTextoLarg(TXT_CB_24B, nome);
        if (k > marca && x + w > CB_XD(1240.0f)) { cortou = 1; if (nasce || aDir <= 0.01f) xDir = x; }
        else alvo = 1.0f;
      }
      if (nasce) { tx[k] = x; tv[k] = 0.0f; ta[k] = alvo; }
      else {
        if (ta[k] <= 0.002f && alvo > 0.0f && fabsf(tx[k] - x) > 260.0f) { tx[k] = x + (tx[k] < x ? -120.0f : 120.0f); tv[k] = 0.0f; }
        tx[k] = anim_mola2(&tv[k], tx[k], x, cbDt, NV_MOTION_GLIDE_W);
        ta[k] += (alvo - ta[k]) * rit;
      }
      if (ta[k] > 0.004f) {
        float al = a * ta[k], yk = y + (reta ? 3.0f : 3.0f * (1.0f - atual));
        if (w <= 0.0f) { cbTemporadaNome(k, nome, sizeof nome); w = cbTextoLarg(TXT_CB_24B, nome); }
        GfxRect aba = { tx[k] - 18.0f, y - 5.0f, w + 36.0f, BT_FINO };
        // So a transformacao depende do foco. Pinte a capsula uma vez, mesmo durante a troca.
        BtAntes ant = bt_fundo(aba, BT_FINO * 0.5f, 0, f, BT_PAGINA | BT_ABA, 0.0f);
        if (atual > 0.004f) movfoco_acetinado(aba, cbEpNaTemp == 1 ? bt_mola(f)->idade : 9.0f, 1.0f, al * atual * anim_mistura(0.84f, 1.0f, f));
        cbTexto(TXT_CB_24B, nome, bt_tinta(atual, BT_PAGINA, 1.0f), tx[k], yk, al * anim_mistura(0.91f, 1.0f, atual));
        bt_fim(ant);
      }
      if (k == ini - 1) x = x0 + 32.0f;
      else if (k >= ini && !cortou) x += w + 44.0f + (k == marca ? 26.0f : 0.0f);   // CB-02: a atual guarda 26 a mais
    }
    if (nasce) { aEsq = ini > 0; aDir = (float)cortou; }
    else { aEsq += ((ini > 0 ? 1.0f : 0.0f) - aEsq) * rit; aDir += ((float)cortou - aDir) * rit; }
    if (cortou) { xDir = nasce ? x : xDir + (x - xDir) * rit; x += 32.0f + 44.0f; }
    cbIcone("aj_chevron-left", x0, y + 3.0f, 28.0f, NV_C_GLASS_FG_62, a * aEsq);
    cbIcone("aj_chevron-right", xDir, y + 3.0f, 28.0f, NV_C_GLASS_FG_62, a * aDir);
    x -= 44.0f;
  } else {
    cbTemporadaNome(temporada, nome, sizeof nome);
    x += cbTexto(TXT_CB_24B, nome, NV_C_GLASS_FG, x, y + (reta ? 3.0f : 0.0f), a);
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
    cbIcone("aj_clock", x, y + 6.0f, 24.0f, NV_C_GLASS_FG_88, a);
    x += 32.0f;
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
// O EPISODIO AO LADO DA LISTA: o cartao no mesmo lugar e tamanho dos Trailers, o texto e
// as acoes ao lado, com o pe em 1000.
static void cbEpLadoTexto(int abs, const CbTroca *tr, float sai, float a) {
  const CatEp *e = cat_episodio(idx, abs);
  char l1[120], d[32] = "", n[16];
  float e0 = tr ? cbTrocaLinha(tr, 0) : sai, e1 = tr ? cbTrocaLinha(tr, 1) : sai, e2 = tr ? cbTrocaLinha(tr, 2) : sai, x = CB_XE(636.0f), w = 456.0f;
  const char *sin;
  int min, pct;
  if (!e || a <= 0.002f) return;
  min = minutosDe(e->duracao); pct = cbEpPct(e);
  snprintf(l1, sizeof l1, i18n("Episódio %d"), e->episodio);
  if (min > 0) { cbDuracao(min, d, sizeof d); snprintf(l1 + strlen(l1), sizeof l1 - strlen(l1), "  \xc2\xb7  %s", d); }
  if (e->nota > 0) { badge_nota_texto(n, sizeof n, e->nota); snprintf(l1 + strlen(l1), sizeof l1 - strlen(l1), "  \xc2\xb7  TMDB %s", n); }
  txt_desenhar_alpha(txt_linha_corta_bruta(TXT_CB_22M, l1, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, w), x, CB_Y(734.0f) + (tr ? cbTrocaDy(e0) : 0), a * e0 * 0.74f);
  txt_cabe_bruta(TXT_CB_40B, epOculto(e) ? i18n("Sem spoilers") : e->nome, GFX_TOK_BYTES(NV_C_GLASS_FG), x, CB_Y(764.0f) + (tr ? cbTrocaDy(e1) : 0), w, 0.72f, a * e1);
  sin = epOculto(e) ? i18n("Segure OK para revelar") : e->sinopse;
  if (sin && sin[0]) txt_bloco_corta_bruto(TXT_CB_22R, sin, GFX_TOK_BYTES(NV_C_GLASS_FG_88), x, CB_Y(824.0f) + (tr ? cbTrocaDy(e2) : 0), w, 31.0f, a * e2 * GFX_TOK_A(NV_C_GLASS_FG_88), 3);
  (void)pct;
}
static void cbEpLado(float a) {
  static CbTroca tr = CB_TROCA_PRONTA;
  static int cur = -1, ant = -1;
  static char url[600], dono;
  static int oculto;
  static CbTxt vb;
  int abs = epAbsoluto(cbEpCol);
  const CatEp *e = cbEp(cbEpCol);
  if (!e) return;
  if (abs != cur) { if (cbTrocaVai(&tr)) ant = cur; cur = abs; }
  cbTrocaPasso(&tr, cbDt);
  // Com a tecla presa so a lista anda; a foto espera o foco parar.
  if (!url[0] || cbLiParado > 0.07f) { snprintf(url, sizeof url, "%s", e->thumb[0] ? cbUrlTam(e->thumb, "w780") : ""); oculto = epOculto(e); }
  cbGrande(cbFo ? (GfxRect){ CB_XE(120.0f), CB_Y(730.0f), 480.0f, 270.0f } : (GfxRect){ CB_XE(120.0f), CB_Y(621.0f), 640.0f, 360.0f }, url, 22.0f);
  cbGrandeOculto(oculto);
  if (cbFoE > 0.0f && cbFoUlt == CB_FO_EPI && cbFolhaVitrine(cbFoUlt)) cbLfEpNumero(e->episodio, a * cbLfA());   // o cartao e desenhado depois, por cima
  a *= cbFo ? anim_clamp((cbFoE - 0.82f) * 7.0f, 0, 1) : anim_clamp(2.2f * cbFoE - 1.2f, 0, 1);   // depois que o cartao encolheu
  if (tr.sai > 0.0f && ant >= 0) cbEpLadoTexto(ant, NULL, tr.sai, a);
  cbEpLadoTexto(cur, &tr, 1.0f, a);
  { int pct = cbEpPct(e), visto = cbEpVisto(e) && pct <= 0;
    float x = CB_XE(636.0f);
    x += bt(x, CB_Y(944.0f), BT_ACAO, visto ? "aj_rotate-ccw" : "aj_play", i18n(pct > 0 ? "Continuar" : visto ? "Reassistir" : "Assistir"), NULL, 0, &vb, foco_vivo(&dono, 0, cbFoLado(0)), BT_PAGINA, a) + 12.0f;
    x += bt(x, CB_Y(944.0f), BT_ACAO, visto ? "aj_circle-check" : "aj_check", NULL, NULL, 0, NULL, foco_vivo(&dono, 1, cbFoLado(1)), BT_PAGINA, a) + 12.0f;
    bt(x, CB_Y(944.0f), BT_ACAO, "aj_ellipsis", NULL, NULL, 0, NULL, foco_vivo(&dono, 2, cbFoLado(2)), BT_PAGINA, a); }
}
static void cbEpLadoLinha(float a) {   // quanto ja foi visto, no pe do cartao
  const CatEp *e = cbEp(cbEpCol);
  int pct = e ? cbEpPct(e) : 0;
  const Acetinado *m = cbAcet();
  GfxRect t = { CB_XE(140.0f), CB_Y(974.0f), 440.0f, 6.0f };
  if (!e || !cbFo || !cbGrandeParado()) return;
  if (pct <= 0) return;
  gfx_cor(t, 0.5f, 1, 1, 1, 0.32f * a); t.w *= (float)pct / 100.0f; gfx_cor(t, 0.5f, m->cima[0], m->cima[1], m->cima[2], a);
}
static void cbEpisodios(float a) {
  int c, c0;
  float q, longe;
  cbEpSincronizar();
  cbEpTempo += cbDt; cbEpTrocaT += cbDt;
  if ((cbEpTempT += cbDt) >= CB_EP_TEMP_PARA_S) cbEpTempAplicar();
  if (epVisiveis() < 1) {   // a lista desta temporada ainda nao chegou (ou nao existe): ficam as outras
    a *= cbFoE > 0.0f ? cbFoVis() : 1.0f;
    cbEpTemporadas(a);
    cbTexto(TXT_CB_24M, i18n(desc_episodios_carregando(idx) ? "Carregando episódios…" : "Esta temporada ainda não tem episódios"), NV_C_GLASS_FG_88, CB_XE(120.0f), CB_Y(621.0f), a);
    return;
  }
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
  if (cbFoE > 0.0f) {   // a lista aberta: a fila sai e o episodio fica ao lado
    cbEpLado(a);
    if (cbFo) { cbEpPos = (float)cbEpCol; cbEpPosV = 0.0f; cbEpTxt = (CbTroca)CB_TROCA_PRONTA; }
    a *= cbFoVis();
    if (a <= 0.002f) return;
  }
  cbEpTemporadas(a);
  cbTodos(CB_Y(542.0f), cbEpNaTemp == 2, a);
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

// PAGINAS DO CINEMA B, desenho de 26/12/2026 (fluxo10.pen, secao 11b). O texto
// mora embaixo, com o pe em 1000, e a cena fica aberta em cima. As paginas de
// cartoes (Elenco, Colecao, Mais como este, Trailers, Musica) dividem uma
// estrutura so: o cartao grande na base, a esquerda; o texto ao lado; a fila
// atras; as acoes na ponta direita, com "Lista". Incluido por cinemab.inc.

static void cbRetrato(const char *url, GfxRect r, float raio, float a) {
  GLuint tex = url && url[0] && !tex_falhou(url) ? tex_obter(url) : 0;
  float f = url && url[0] ? arteChega(url, tex != 0) : 0.0f;
  if (f < 1.0f || !tex) cbPlaca(r, raio, tex ? a * focoPassoA(0, f) : a);
  if (tex) gfx_arte_cover_pb(r, tex, tex_aspecto(url), raio, 0, 0.0f, a * f);
}
static int cbFoElPessoa(int i, EquipePessoa *p, char *sub, size_t ns);
static const char *const CB_EQ_NOME[EQ_N + 1];
static float cbLsSai;          // logo e trilho saem com a lista da saga em $motion-exit-ms (M-16)
#include "listaslado.inc"
// ---- pecas comuns -----------------------------------------------------------
#define CB_PE      CB_Y(1000.0f)
#define CB_TX      CB_XE(464.0f)     // coluna do texto ao lado do cartao grande
// As tres linhas ao lado do cartao grande: apoio, nome e detalhe.
static void cbTrio(float x, float y, const char *l1, const char *l2, const char *l3, float larg, const CbTroca *tr, float a) {
  float e0 = tr ? cbTrocaLinha(tr, 0) : 1.0f, e1 = tr ? cbTrocaLinha(tr, 1) : 1.0f, e2 = tr ? cbTrocaLinha(tr, 2) : 1.0f;
  if (a <= 0.002f) return;
  if (l1 && l1[0]) { TxtLinha l = txt_linha_corta_bruta(TXT_CB_24M, l1, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, larg);
    txt_desenhar_alpha(l, x, y + cbTrocaDy(e0), a * e0 * 0.74f); }
  if (l2 && l2[0]) txt_cabe_bruta(TXT_CB_52B, l2, GFX_TOK_BYTES(NV_C_GLASS_FG), x, y + 32.0f + cbTrocaDy(e1), larg, 0.6f, a * e1);
  if (l3 && l3[0]) { TxtLinha l = txt_linha_corta_bruta(TXT_CB_24M, l3, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, larg);
    txt_desenhar_alpha(l, x, y + 100.0f + cbTrocaDy(e2), a * e2 * 0.86f); }
}
// ACOES A DIREITA. ↑ na pagina leva o foco a "Lista" (cbAcZ); outro ↑ segue para
// a pagina anterior e ↓ devolve o foco ao cartao, dono da acao principal.
static int cbAcZ;
static int cbTemLista(int s) { return s == CB_ELENCO || s == CB_REL || s == CB_TRAIL || s == CB_COL; }
static int cbAcVertical(int s, SDL_Keycode k) {
  if (!cbTemLista(s)) { cbAcZ = 0; return 0; }
  if (k == SDLK_UP && !cbAcZ) { cbAcZ = 1; return 1; }
  if (k == SDLK_DOWN && cbAcZ) { cbAcZ = 0; return 1; }
  cbAcZ = 0;
  return 0;
}
// "Ver todos" fica logo acima do cartao em foco, a esquerda: ↑ chega nele e OK abre a
// lista, igual em todas as paginas. A acao do item fica na ponta direita.
static void cbTodos(float y, int foco, float a) {
  static char dono;
  bt(cbTempX(), y, BT_FINO, "aj_list", i18n("Ver todos"), NULL, 0, NULL, foco_vivo(&dono, 0, foco && !cbFo), BT_PAGINA, a);
}
static float cbTodosW(void) { return bt_larg("aj_list", i18n("Ver todos"), NULL, BT_FINO); }
static void cbAcoes(float y, float h, const char *ico, const char *rot, float a) {
  static char dono;
  bt(CB_XD(1800.0f) - bt_larg(ico, rot, NULL, h), y, h, ico, rot, NULL, 0, NULL, foco_vivo(&dono, 0, !cbAcZ && !cbFo), BT_PAGINA, a);
}
// A pagina com a lista aberta: a fila sai e o texto desce para o pe, ao lado do cartao.
static float cbLd(int q, float de, float ate) { return q != cbFoUlt ? de : anim_mistura(de, ate, anim_clamp(cbFoE, 0.0f, 1.0f)); }
static int cbFoLado(int acao);
static float cbFoVis(void);
static void cbLadoBotao(const char *ico, const char *rot, float a) {
  static char dono;
  float v = a * anim_clamp(2.2f * cbFoE - 1.2f, 0, 1);
  bt(cbLd(CB_FO_REL, CB_TX, CB_XE(120.0f)), CB_Y(944.0f), BT_ACAO, ico, rot, NULL, 0, NULL, foco_vivo(&dono, 0, cbFoLado(0)), BT_PAGINA, v);
}

// ---- o cartao grande --------------------------------------------------------
// UM OBJETO SO entre as paginas de cartoes: ao trocar de pagina ele nao some, muda
// de forma (retrato -> trailer -> disco) com o pe parado em 1000, e a imagem cruza
// dentro dele. Cada pagina diz onde o quer e com que imagem; quem desenha e
// cbDesenhar, depois do conteudo.
static struct { GfxRect r, v, quer; float raio, a, t; char url[600], ant[600]; int pediu, vivo, oculto, ocultoAnt; } cbGd = { .t = 1.0f };
static int cbSaindoConteudo;   // desenhando a pagina que sai: ela nao manda no cartao
static void cbGrandeOculto(int o) { cbGd.oculto = o; }
static void cbGrande(GfxRect r, const char *url, float raio) {
  if (cbSaindoConteudo) return;
  cbGd.quer = r; cbGd.raio = raio; cbGd.pediu = 1;
  if (!url) url = "";
  if (strcmp(url, cbGd.url)) {
    cbGd.ocultoAnt = cbGd.oculto; cbGd.oculto = 0;   // quem esconde (cbEpLado, cbFoAbrir) marca logo depois
    if (cbGd.vivo) { snprintf(cbGd.ant, sizeof cbGd.ant, "%s", cbGd.url); cbGd.t = 0.0f; } else { cbGd.ant[0] = 0; cbGd.t = 1.0f; }
    snprintf(cbGd.url, sizeof cbGd.url, "%s", url);
  }
}
static int cbGrandeParado(void) {
  return cbGd.vivo && cbGd.t >= 1.0f && fabsf(cbGd.r.w - cbGd.quer.w) < 0.5f && fabsf(cbGd.r.h - cbGd.quer.h) < 0.5f;
}
static void cbGrandeImg(const char *u, int oculto, GfxRect r, float a) {
  GLuint t = u[0] && !tex_falhou(u) ? tex_obter(u) : 0;
  if (t && oculto) t = gfx_desfocado(t, u);   // sem spoilers: sem o desfoque pronto, nao mostra
  if (a <= 0.002f) return;
  if (t) gfx_arte_cover_pb(r, t, tex_aspecto(u), cbGd.raio, 0, 0.0f, a * arteChega(u, 1));
}
static void cbGrandeDesenhar(float a) {
  float dt = cbDt;
  if (!cbGd.pediu) {
    cbGd.a = cbRampa(cbGd.a, 0.0f, dt, 120.0f);
    if (cbGd.a <= 0.0f) { cbGd.vivo = 0; return; }
  } else {
    if (!cbGd.vivo || anim_politica_reduzida) { if (!cbGd.vivo) cbGd.a = 0.0f; cbGd.r = cbGd.quer; cbGd.v = (GfxRect){ 0, 0, 0, 0 }; cbGd.vivo = 1; }
    cbGd.a = cbRampa(cbGd.a, 1.0f, dt, 260.0f);
    cbGd.r.x = anim_mola2(&cbGd.v.x, cbGd.r.x, cbGd.quer.x, dt, 12.5f);
    cbGd.r.w = anim_mola2(&cbGd.v.w, cbGd.r.w, cbGd.quer.w, dt, 12.5f);
    cbGd.r.h = anim_mola2(&cbGd.v.h, cbGd.r.h, cbGd.quer.h, dt, 12.5f);
    cbGd.r.y = cbGd.quer.y + cbGd.quer.h - cbGd.r.h;   // o pe nao anda
  }
  cbGd.pediu = 0;
  cbGd.t = cbRampa(cbGd.t, 1.0f, dt, cbFoE > 0.5f ? 200.0f : 340.0f);   // na lista a troca e mais curta: ela se repete
  a *= anim_suave(cbGd.a);
  if (a <= 0.002f) return;
  gfx_sombra_caixa(cbGd.r, cbGd.raio, 0.0f, 18.0f, 44.0f, cbAlfa(NV_C_FLOW00_SHADOW, a));
  if (cbGd.t < 1.0f || !cbGd.url[0] || !tex_obter(cbGd.url)) gfx_cor(cbGd.r, cbGd.raio / cbGd.r.h, GFX_TOK_RGB(NV_C_HOME21_C_131417), a);
  // Uma apaga, a outra acende: nem aqui duas imagens se somam.
  if (cbFoE > 0.5f) {   // na lista a foto nova cobre a antiga, no mesmo quadro: sem passar pelo escuro
    static float espera;
    int nada = !cbGd.url[0] || tex_falhou(cbGd.url), pronta = !nada && tex_obter(cbGd.url);
    espera = pronta || nada ? 0.0f : espera + dt;
    // A antiga so segura o lugar enquanto a nova esta chegando, nunca o de quem nao tem foto.
    if (!pronta && !nada && espera < 0.45f && cbGd.t < 1.0f) cbGd.t = 0.0f;
    if (cbGd.t < 1.0f) cbGrandeImg(cbGd.ant, cbGd.ocultoAnt, cbGd.r, nada ? a * (1.0f - anim_suave(cbGd.t)) : a);
    if (pronta) cbGrandeImg(cbGd.url, cbGd.oculto, cbGd.r, a * anim_suave(cbGd.t));
    else if (nada) cbIcone("aj_user", cbGd.r.x + cbGd.r.w * 0.5f - 44.0f, cbGd.r.y + cbGd.r.h * 0.5f - 44.0f, 88.0f, NV_C_GLASS_FG_32, a * anim_suave(cbGd.t) * (cbFoUlt == CB_FO_ELENCO));
  } else if (cbGd.t < 0.5f) cbGrandeImg(cbGd.ant, cbGd.ocultoAnt, cbGd.r, a * (1.0f - cbGd.t * 2.0f));
  else cbGrandeImg(cbGd.url, cbGd.oculto, cbGd.r, a * anim_suave(cbGd.t * 2.0f - 1.0f));
}

// ---- a fila -----------------------------------------------------------------
// Os seguintes, na base. O primeiro cresce e viaja para o lugar do cartao grande;
// o que estava la desliza e apaga. `pos` e a mola do foco.
typedef struct { GfxRect g, s; float passo, raioG, raioS; } CbFila;
// As filas sao medidas da prancha: aqui ganham a margem esquerda e o pe da tela.
static const CbFila *cbFilaAnc(const CbFila *f) {
  static CbFila v[4];
  static int k;
  CbFila *d = &v[k++ & 3];
  *d = *f;
  d->g.x = CB_XE(f->g.x); d->g.y = CB_Y(f->g.y);
  d->s.x = CB_XE(f->s.x); d->s.y = CB_Y(f->s.y);
  return d;
}
typedef struct { const char *url, *nome; } CbItem;
typedef void (*CbItemFn)(int i, CbItem *out);
static void cbFila(const CbFila *f, int n, float pos, int foco, CbItemFn item, float larg, float a) {
  int i, ini = (int)floorf(pos) - 1;
  if (ini < 0) ini = 0;
  for (i = n - 1 < ini + 14 ? n - 1 : ini + 14; i >= ini; i--) {
    float d = (float)i - pos, op = 1.0f, raio;
    CbItem it = { NULL, NULL };
    GfxRect r;
    if (d <= -1.0f) continue;
    if (d < 0.0f) { r = f->g; r.x += d * 220.0f; op = anim_clamp(1.0f + d * 2.2f, 0.0f, 1.0f); raio = f->raioG; }
    else if (d < 1.0f) {
      r.x = anim_mistura(f->g.x, f->s.x, d); r.w = anim_mistura(f->g.w, f->s.w, d); r.h = anim_mistura(f->g.h, f->s.h, d);
      r.y = anim_mistura(f->g.y, f->s.y, d); raio = anim_mistura(f->raioG, f->raioS, d);
    } else { r = f->s; r.x += (d - 1.0f) * f->passo; raio = f->raioS; }
    op *= anim_clamp((CB_XD(1800.0f) + f->passo * 0.5f - (r.x + r.w)) / (f->passo * 0.5f), 0.0f, 1.0f);   // some ao passar da margem
    if (op <= 0.002f || (i == foco && fabsf(d) < 0.002f)) continue;   // parado, o grande e do cartao comum
    item(i, &it);
    if (d < 0.5f) gfx_sombra_caixa(r, raio, 0.0f, 18.0f, 44.0f, cbAlfa(NV_C_FLOW00_SHADOW, a * op * (1.0f - 2.0f * fmaxf(d, 0.0f))));
    cbRetrato(it.url, r, raio, a * op);
    if (it.nome && it.nome[0] && d > 0.5f) {
      TxtLinha l = txt_linha_corta_bruta(TXT_CB_22B, it.nome, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, larg);
      txt_desenhar_alpha(l, r.x, r.y + r.h + 9.0f, a * op * (d * 2.0f - 1.0f > 1.0f ? 1.0f : d * 2.0f - 1.0f));
    }
  }
}
// A mola do foco de uma fila; devolve quanto do texto ja pode aparecer (o cartao
// que viaja passa por cima dele).
static float cbFilaPasso(float *pos, float *v, int foco) {
  if (anim_politica_reduzida) { *pos = (float)foco; *v = 0.0f; return 1.0f; }
  *pos = anim_mola2(v, *pos, (float)foco, cbDt, NV_MOTION_GLIDE_W);
  if (fabsf(*pos - (float)foco) < 0.002f && fabsf(*v) < 0.02f) { *pos = (float)foco; *v = 0.0f; }
  return 1.0f - anim_suave(anim_clamp((fabsf((float)foco - *pos) - 0.06f) / 0.22f, 0.0f, 1.0f));
}

// ---- Progresso (CB-04 gKbVc) -----------------------------------------------
// Leitura, sem foco: a arte do titulo em cor ate o ponto onde a pessoa esta e
// sem cor no que falta; quanto da serie foi visto (por tempo), quanto falta,
// onde parou e a regua com um segmento por episodio.
#define CB_PR_REGUA_Y  CB_Y(948.0f)
#define CB_PR_VAO      6.0f
#define CB_PR_VAO_TEMP 23.0f
#define CB_PR_MIN      2.0f       // an episode narrower than this does not fit the bar
#define CB_PR_FOCO_MIN 8.0f
#define CB_PR_VIZ      12        // neighbours of the one in focus that may still be going down
#define CB_PR_MAX      CAT_EP_MAX // no show is cut: one with 1100 episodes was at 100% by its first 400
typedef struct {
  int n, min[CB_PR_MAX], visto[CB_PR_MAX], temp[CB_PR_MAX], abs[CB_PR_MAX];
  int junto;   // bar without gaps between episodes (cbProgX)
  int total, vistoMin, faltaEp, atual, atualPct;
} CbProg;
// Not aired yet, by the rule of Play's episode (proximoDosVistosContar): the date
// of the episode itself. One without a date has aired, unless one still to air
// (`futuro`, the first of them after the last one watched) comes before it. Never
// by extras_agenda_*: TMDB keeps some anime as one long season, and its next
// episode would take away the seasons this list has.
static int cbProgNaoEstreou(const CatEp *e, const CatEp *futuro, long long agora) {
  long long estreia = prox_episodio_data_ms(e);
  return estreia == PROX_SEM_DATA ? futuro && epAntes(futuro, e) : estreia > agora;
}
static const CatEp *cbProgFuturo(long long agora) {
  const CatEp *futuro = NULL, *ultimo = NULL;
  int i, n = cat_n_episodios(idx);
  // From the end: the order is asked first, so few marks are looked up.
  for (i = n - 1; i >= 0; i--) {
    const CatEp *e = cat_episodio(idx, i);
    if (e && e->temporada > 0 && (!ultimo || epAntes(ultimo, e)) && cbEpVisto(e)) ultimo = e;
  }
  for (i = 0; i < n; i++) {
    const CatEp *e = cat_episodio(idx, i);
    long long estreia = e && e->temporada > 0 ? prox_episodio_data_ms(e) : PROX_SEM_DATA;
    // Watched past it, its date is wrong or says nothing about the next ones.
    if (estreia == PROX_SEM_DATA || estreia <= agora || (ultimo && !epAntes(ultimo, e))) continue;
    if (!futuro || epAntes(e, futuro)) futuro = e;
  }
  return futuro;
}
// Out of the count. Not aired yet: nothing to watch there, and who is up to date
// is at 100%. Watched or started, it counts all the same: the date may be wrong.
static int cbProgFora(const CatEp *e, const CatEp *futuro, long long agora) {
  return cbProgNaoEstreou(e, futuro, agora) && !cbEpVisto(e) && cbEpPct(e) <= 0;
}
// 100% is for who has nothing left, and 0% for who has not started: with hundreds
// of episodes the rounding alone gave them to others. `comecou`: an episode was
// watched or stopped halfway, maybe before its first whole minute.
static int cbProgPct(int visto, int total, int faltaEp, int comecou) {
  int pct = total > 0 ? (visto * 100 + total / 2) / total : 0;
  if (faltaEp > 0 && pct > 99) return 99;
  return comecou && pct < 1 ? 1 : pct;
}
static void cbProgDados(CbProg *p) {
  int i, n = cat_n_episodios(idx), soma = 0, conhecidos = 0, media;
  long long agora = (long long)time(NULL) * 1000LL;
  const CatEp *futuro = cbProgFuturo(agora);
  memset(p, 0, sizeof *p);
  p->atual = -1;
  for (i = 0; i < n && p->n < CB_PR_MAX; i++) {
    const CatEp *e = cat_episodio(idx, i);
    if (!e || e->temporada <= 0) continue;   // especiais fora da conta
    if (cbProgFora(e, futuro, agora)) continue;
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
static int cbProgPctSerie(const CbProg *p) {
  return cbProgPct(p->vistoMin, p->total, p->faltaEp, p->vistoMin > 0 || p->atualPct > 0);
}
// x da regua onde a pessoa esta (o marcador e a divisa).
static float cbProgX(CbProg *p, float *segX, float *segW) {
  float escala, x = CB_XE(120.0f), mx = CB_XD(1800.0f), vao = CB_PR_VAO, vaoTemp = CB_PR_VAO_TEMP;
  int i, trocas = 0;
  // CB-04 (20/12): 6 entre episodios e 23 entre temporadas (T1 E9 acaba em 888,
  // T2 E1 comeca em 911, sob o rotulo "Temporada 2").
  for (i = 1; i < p->n; i++) trocas += p->temp[i] != p->temp[i - 1];
  // Hundreds of episodes: the gaps alone are wider than the bar. Only the seasons
  // keep one, and the episodes between them are drawn as blocks (cbPrBlocos).
  p->junto = CB_LARG - vao * (float)(p->n - 1 - trocas) - vaoTemp * (float)trocas < CB_PR_MIN * (float)p->n;
  if (p->junto) { vao = 0.0f; vaoTemp = trocas ? fminf(CB_PR_VAO, CB_LARG * 0.25f / (float)trocas) : 0.0f; }
  escala = p->total > 0 ? (CB_LARG - vao * (float)(p->n - 1 - trocas) - vaoTemp * (float)trocas) /
                          (float)p->total : 0.0f;
  for (i = 0; i < p->n; i++) {
    if (i && p->temp[i] != p->temp[i - 1]) x += vaoTemp - vao;
    segX[i] = x; segW[i] = (float)p->min[i] * escala;
    x += segW[i] + vao;
  }
  if (p->atual >= 0) mx = segX[p->atual] + segW[p->atual] * (float)p->atualPct / 100.0f;
  return mx;
}
// ---- Progresso (CB-04, CB-29, CF-02) ----------------------------------------
// A cena e o medidor: em cores ate a porcentagem vista e, dali para a direita, a
// cor se apaga devagar (dono, 26/12: a linha dura cortava a pessoa). "Continuar"
// tem o foco; ← → entram na regua e mostram cada episodio.
static int cbPrFoco = -1;       // episodio da regua em foco; -1 = onde a pessoa parou
static float cbPrRegua, cbPrReguaV;
static void cbPrFaixas(GLuint tex, float aspecto, int pct, float a) {
  GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  float x0 = NV_TELA_W * anim_clamp((float)pct / 100.0f, 0.02f, 0.97f), lar = 440.0f, x;
  gfx_recorte(0, 0, floorf(x0 / 20.0f) * 20.0f, NV_TELA_H);   // a parte vista, em cores, sob o mesmo veu
  gfx_arte_cover_pb(tela, tex, aspecto, 0.0f, 0, 0.0f, a);
  for (x = floorf(x0 / 20.0f) * 20.0f; x < NV_TELA_W; x += 20.0f) {   // faixas finas: a perda de cor e gradual
    float k = anim_suave((x + 10.0f - x0) / lar), w = 20.0f;
    if (k >= 0.999f) w = NV_TELA_W - x;
    gfx_recorte(x, 0, w, NV_TELA_H);
    gfx_arte_cover_pb(tela, tex, aspecto, 0.0f, 0, k, a);
    if (w > 20.0f) break;
  }
  gfx_sem_recorte();
  { float p[3] = { 0.0f, 1.0f, 1.0f }; unsigned c[3] = { cbAlfa(NV_C_BG_NEUTRAL, 0.0f), cbAlfa(NV_C_BG_NEUTRAL, 0.5f * a), cbAlfa(NV_C_BG_NEUTRAL, 0.5f * a) };
    gfx_degrade((GfxRect){ x0, 0, lar, NV_TELA_H }, 0, 1, 2, p, c);
    if (x0 + lar < NV_TELA_W) gfx_cor((GfxRect){ x0 + lar, 0, NV_TELA_W - x0 - lar, NV_TELA_H }, 0, GFX_TOK_RGB(NV_C_BG_NEUTRAL), 0.5f * a); }
}
static void cbPrFixo(GLuint tex, float aspecto, int pct) {
  cbPrFaixas(tex, aspecto, pct, 1.0f);
}
static void cbPrCompor(GLuint tex, float aspecto, int pct, float a) {
  // So as faixas opacas e o escurecimento sao fixos. A porcentagem muda
  // o corte mesmo com a mesma arte; o veu da secao continua por cima.
  if (a == 1.0f && !cbSaindoConteudo && cbChegaT >= CB_CHEGA_S &&
      gfx_fundo_fixo(tex, aspecto, pct, cbPrFixo)) return;
  cbPrFaixas(tex, aspecto, pct, a);
}
static void cbPrFundo(int pct, float a) {
  const char *u = arteDe(idx);
  GLuint tex = u && !tex_falhou(u) ? tex_obter_hero(u) : 0;
  if (!tex || a <= 0.002f) return;
  cbPrCompor(tex, tex_aspecto(u), pct, a);
}
static void cbDireita(TxtEstilo est, const char *s, unsigned cor, float y, float a) { cbTexto(est, s, cor, CB_XD(1800.0f) - cbTextoLarg(est, s), y, a); }
static void cbPrMarcador(float x, float a) {
  GfxRect m = { x - 10.0f, CB_PR_REGUA_Y - 6.0f, 20.0f, 20.0f };
  gfx_sombra_caixa(m, 10.0f, 0.0f, 3.0f, 10.0f, cbAlfa(NV_C_FLOW00_SHADOW, a));
  gfx_cor(m, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), a);
}
static void cbProgFilme(float a) {
  const CatItem *ci = cat_item(idx);
  int total = filmeMinTotal(), resta, visto, pct;
  char l[96], t1[32], t2[32];
  float mx;
  const Acetinado *m = cbAcet();
  if (!ci || total <= 0 || ci->progresso <= 0) return;
  pct = ci->progresso > 100 ? 100 : ci->progresso;
  double pos = filmePosSeg(total * 60.0, ci->restanteMin, pct);
  visto = (int)(pos / 60.0 + 0.5);
  resta = total - visto;
  pct = (int)(pos * 100.0 / (total * 60.0) + 0.5);
  mx = CB_XE(120.0f) + CB_LARG * (float)(pos / (total * 60.0));
  { GfxTransforma tr = gfx_transforma_ler();   // o fundo nao chega com o texto: ele ja esta la
    float cg = gfx_cascata_grupo(-2.0f);
    gfx_sem_transformar();
    cbPrFundo(pct, a); cbVeuPintar(&cbVeuAgora, a);
    gfx_transforma_por(tr); gfx_cascata_grupo(cg); }
  cbTexto(TXT_CB_24M, i18n("Você parou em"), NV_C_GLASS_FG_66, CB_XE(120.0f), CB_Y(722.0f), a);
  cbDuracao(visto, t1, sizeof t1); cbDuracao(total, t2, sizeof t2);
  snprintf(l, sizeof l, i18n("%s de %s"), t1, t2);
  cbTexto(TXT_CB_52B, l, NV_C_GLASS_FG, CB_XE(120.0f), CB_Y(752.0f), a);
  { float w = bt(CB_XE(120.0f), CB_Y(838.0f), BT_ACAO, "aj_play", i18n("Continuar"), NULL, 0, NULL, 1.0f, BT_PAGINA, a);
    char h[16]; time_t t = time(NULL) + (time_t)resta * 60; struct tm lf;
    localtime_r(&t, &lf); hora_tela(h, sizeof h, &lf);
    snprintf(l, sizeof l, i18n("termina \xc3\xa0s %s"), h);
    cbTexto(TXT_CB_22M, l, NV_C_GLASS_FG_66, CB_XE(120.0f) + w + 31.0f, CB_Y(852.0f), a); }
  snprintf(l, sizeof l, "%d%%", pct); cbDireita(TXT_CB_112B, l, NV_C_GLASS_FG, CB_Y(694.0f), a);
  cbDuracao(resta, t1, sizeof t1); snprintf(l, sizeof l, i18n("faltam %s"), t1);
  cbDireita(TXT_CB_24M, l, NV_C_GLASS_FG_88, CB_Y(836.0f), a);
  { GfxRect tr = { CB_XE(120.0f), CB_PR_REGUA_Y, CB_LARG, 8.0f };
    gfx_cor(tr, 0.5f, 1, 1, 1, 0.3f * a); tr.w = mx - CB_XE(120.0f);
    gfx_cor(tr, 0.5f, m->cima[0], m->cima[1], m->cima[2], a); cbPrMarcador(mx, a); }
}
// The bar of a show that does not fit one piece per episode: one block for the
// neighbours in the same state.
static void cbPrBlocos(const CbProg *p, const float *segX, const float *segW, float a) {
  int i, ini = 0;
  for (i = 0; i < p->n; i++) {
    int v = p->visto[i] && i != p->atual;
    if (i + 1 < p->n && p->temp[i + 1] == p->temp[i] && (p->visto[i + 1] && i + 1 != p->atual) == v) continue;
    gfx_cor((GfxRect){ segX[ini], CB_PR_REGUA_Y, segX[i] + segW[i] - segX[ini], 8.0f }, 0.5f, 1, 1, 1, a * (v ? 0.95f : 0.3f));
    ini = i + 1;
  }
}
// The episode in focus (`foco`, or the one that had it, still going down) over
// those blocks and over the marker, which would hide the ones next to it.
static void cbPrBlocoFoco(const CbProg *p, const float *segX, const float *segW, int foco, const void *dono, float a) {
  const Acetinado *m = cbAcet();
  int i;
  for (i = foco - CB_PR_VIZ < 0 ? 0 : foco - CB_PR_VIZ; i < p->n && i <= foco + CB_PR_VIZ; i++) {
    float fo = foco_vivo(dono, i, i == cbPrFoco), w = fmaxf(segW[i], CB_PR_FOCO_MIN), h = 8.0f + 20.0f * fo;
    if (fo <= 0.002f) continue;
    gfx_cor((GfxRect){ anim_clamp(segX[i] + (segW[i] - w) * 0.5f, CB_XE(120.0f), CB_XD(1800.0f) - w),
                       CB_PR_REGUA_Y + 4.0f - h * 0.5f, w, h }, 0.5f * fminf(1.0f, w / h), m->cima[0], m->cima[1], m->cima[2], a * fo);
  }
}
// "One a night" is written on the right, under the bar: the names of the seasons
// stop before it, and go to the end of the bar when it is not there.
static int cbPrUmPorNoite(const CbProg *p) { return p->faltaEp > 1 && p->faltaEp <= 31; }
static float cbPrNomesAte(const CbProg *p) { return cbPrUmPorNoite(p) ? CB_XD(1240.0f) : CB_XD(1800.0f); }
static CbProg cbPrD;
static int cbPrTecla(SDL_Keycode k, int ok) {
  if (!ehSerie()) { if (ok == 2) { pedReproduzir = 1; pedReproduzirExterno = 0; } return ok ? 1 : 0; }
  if (k == SDLK_LEFT || k == SDLK_RIGHT) {
    // At rest the place is the episode to watch or, with none left, the end of the
    // bar, where the marker is: back from there is the last episode.
    int d = k == SDLK_RIGHT ? 1 : -1, repouso = cbPrD.atual < 0 ? cbPrD.n : cbPrD.atual;
    int novo = (cbPrFoco < 0 ? repouso : cbPrFoco) + d;
    if (cbPrD.n < 1 || novo < 0 || (novo >= cbPrD.n && novo != repouso)) return 0;
    cbPrFoco = novo == repouso ? -1 : novo;
    return 1;
  }
  if (ok == 2) {
    int i = cbPrFoco < 0 ? cbPrD.atual : cbPrFoco;
    const CatEp *e = i >= 0 ? cat_episodio(idx, cbPrD.abs[i]) : NULL;
    if (e) { detail_selecionar_episodio(e->temporada, e->episodio); pedReproduzir = 1; pedReproduzirExterno = 0; }
  }
  return ok ? 1 : 0;
}
static void cbProgresso(float a) {
  static float segX[CB_PR_MAX], segW[CB_PR_MAX];
  static int ult = -1;
  CbProg *p = &cbPrD;
  const Acetinado *m = cbAcet();
  float mx, k, aR, aF;
  char l[128], t[32], t2[48];
  int i, pct, falta;
  if (!ehSerie()) { cbProgFilme(a); return; }
  cbProgDados(p);
  if (p->n < 1) return;
  if (cbPrFoco >= p->n) cbPrFoco = -1;
  mx = cbProgX(p, segX, segW);
  pct = cbProgPctSerie(p);
  cbPrRegua = anim_politica_reduzida ? (cbPrFoco >= 0) : anim_mola2(&cbPrReguaV, cbPrRegua, cbPrFoco >= 0 ? 1.0f : 0.0f, cbDt, 15.0f);
  if (cbPrFoco >= 0) ult = cbPrFoco;
  k = anim_clamp(cbPrRegua, 0.0f, 1.0f); aR = a * anim_clamp(1.0f - 2.0f * k, 0, 1); aF = a * anim_clamp(2.0f * k - 1.0f, 0, 1);
  { GfxTransforma tr = gfx_transforma_ler();   // o fundo nao chega com o texto: ele ja esta la
    float cg = gfx_cascata_grupo(-2.0f);
    gfx_sem_transformar();
    cbPrFundo(pct, a); cbVeuPintar(&cbVeuAgora, a);
    gfx_transforma_por(tr); gfx_cascata_grupo(cg); }
  falta = p->total - p->vistoMin;
  // Em repouso: onde parou, o botao e a porcentagem.
  if (aR > 0.002f && p->atual >= 0) {
    const CatEp *e = cat_episodio(idx, p->abs[p->atual]);
    float w;
    if (e) {
      snprintf(l, sizeof l, i18n("Temporada %d   ·   Episódio %d"), e->temporada, e->episodio);
      cbTexto(TXT_CB_24M, l, NV_C_GLASS_FG_66, CB_XE(120.0f), CB_Y(722.0f), aR);
      txt_cabe_bruta(TXT_CB_52B, epOculto(e) ? i18n("Sem spoilers") : e->nome, GFX_TOK_BYTES(NV_C_GLASS_FG), CB_XE(120.0f), CB_Y(752.0f), 1000.0f, 0.6f, aR);
      w = bt(CB_XE(120.0f), CB_Y(838.0f), BT_ACAO, "aj_play", i18n(p->atualPct > 0 ? "Continuar" : "Assistir"), NULL, 0, NULL, 1.0f, BT_PAGINA, aR);
      if (p->atualPct > 0) { cbDuracao((p->min[p->atual] * (100 - p->atualPct) + 99) / 100, t, sizeof t); snprintf(l, sizeof l, i18n("faltam %s"), t); }
      else cbDuracao(p->min[p->atual], l, sizeof l);
      cbTexto(TXT_CB_22M, l, NV_C_GLASS_FG_66, CB_XE(120.0f) + w + 31.0f, CB_Y(852.0f), aR);
    }
  }
  if (aR > 0.002f) {
    snprintf(l, sizeof l, "%d%%", pct); cbDireita(TXT_CB_112B, l, NV_C_GLASS_FG, CB_Y(694.0f), aR);
    if (p->faltaEp > 0) {
      cbDuracao(falta, t, sizeof t);
      snprintf(t2, sizeof t2, i18n(p->faltaEp == 1 ? "%d episódio" : "%d episódios"), p->faltaEp);
      snprintf(l, sizeof l, i18n("faltam %s"), t);
      snprintf(l + strlen(l), sizeof l - strlen(l), "  \xc2\xb7  %s", t2);
      cbDireita(TXT_CB_24M, l, NV_C_GLASS_FG_88, CB_Y(836.0f), aR);
    }
    if (cbPrUmPorNoite(p)) { snprintf(l, sizeof l, i18n("um por noite, você termina em %d dias"), p->faltaEp); cbDireita(TXT_CB_22M, l, NV_C_GLASS_FG_66, CB_Y(974.0f), aR); }
  }
  // Na regua: o quadro do episodio sobe do segmento dele, com o que fica depois.
  if (aF > 0.002f && ult >= 0 && ult < p->n) {
    const CatEp *e = cat_episodio(idx, p->abs[ult]);
    static float qx, qv;
    float alvo = anim_clamp(segX[ult] + segW[ult] * 0.5f - 180.0f, CB_XE(120.0f), CB_XD(1440.0f)), xt;
    int dir, dep = 0;
    qx = k < 0.05f || anim_politica_reduzida ? alvo : anim_mola2(&qv, qx, alvo, cbDt, 14.0f);
    for (i = ult + 1; i < p->n; i++) if (!p->visto[i]) dep += p->min[i];
    if (e) {
      GfxRect q = { qx, CB_Y(690.0f) + (1.0f - k) * 24.0f, 360.0f, 202.0f };
      gfx_sombra_caixa(q, 18.0f, 0.0f, 16.0f, 40.0f, cbAlfa(NV_C_FLOW00_SHADOW, aF));
      { const char *u = e->thumb[0] ? cbUrlTam(e->thumb, "w780") : NULL; GLuint tx = u && !tex_falhou(u) ? tex_obter(u) : 0;
        if (tx && epOculto(e)) tx = gfx_desfocado(tx, u);
        if (tx) gfx_arte_cover_pb(q, tx, tex_aspecto(u), 18.0f, 0, 0.0f, aF); else cbPlaca(q, 18.0f, aF); }
      dir = qx > NV_TELA_W * 0.5f; xt = dir ? qx - 36.0f : qx + 396.0f;
      snprintf(l, sizeof l, i18n("Temporada %d   ·   Episódio %d"), e->temporada, e->episodio);
      cbTexto(TXT_CB_24M, l, NV_C_GLASS_FG_66, dir ? xt - cbTextoLarg(TXT_CB_24M, l) : xt, CB_Y(700.0f), aF);
      { const char *nm = epOculto(e) ? i18n("Sem spoilers") : e->nome; float w = cbTextoLarg(TXT_CB_52B, nm), mw = dir ? xt - 420.0f : 900.0f;
        TxtLinha nl = txt_linha_corta_bruta(TXT_CB_52B, nm, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, mw);
        (void)w; txt_desenhar_alpha(nl, dir ? xt - (float)nl.w : xt, CB_Y(732.0f), aF); }
      cbDuracao(p->min[ult], t, sizeof t);
      if (p->visto[ult]) snprintf(l, sizeof l, "%s  \xc2\xb7  %s", t, i18n("Visto"));
      else if (dep > 0) { cbDuracao(dep, t2, sizeof t2); snprintf(l, sizeof l, "%s  \xc2\xb7  ", t); snprintf(l + strlen(l), sizeof l - strlen(l), i18n("depois dele faltam %s"), t2); }
      else snprintf(l, sizeof l, "%s", t);
      cbTexto(TXT_CB_24M, l, NV_C_GLASS_FG_88, dir ? xt - cbTextoLarg(TXT_CB_24M, l) : xt, CB_Y(804.0f), aF);
    }
  }
  // A regua: um segmento por episodio, largura pela duracao.
  { float fimRot = 0.0f;
    static char dono;
    for (i = 0; i < p->n; i++) {
      float fo;
      GfxRect sg;
      if (i == 0 || p->temp[i] != p->temp[i - 1]) {
        snprintf(l, sizeof l, i18n("Temporada %d"), p->temp[i]);
        if (segX[i] >= fimRot + 24.0f && segX[i] + cbTextoLarg(TXT_CB_22M, l) < cbPrNomesAte(p))
          fimRot = segX[i] + cbTexto(TXT_CB_22M, l, p->atual >= 0 && p->temp[i] == p->temp[p->atual] ? NV_C_GLASS_FG : NV_C_GLASS_FG_66, segX[i], CB_Y(974.0f), a);
      }
      if (p->junto) continue;
      fo = foco_vivo(&dono, i, i == cbPrFoco);
      sg = (GfxRect){ segX[i], CB_PR_REGUA_Y - 6.0f * fo, segW[i], 8.0f + 12.0f * fo };
      gfx_cor(sg, 0.5f, 1, 1, 1, a * (p->visto[i] && i != p->atual ? 0.95f : anim_mistura(0.3f, 1.0f, fo)));
      if (i == p->atual && fo < 1.0f) { sg.w *= (float)p->atualPct / 100.0f; if (sg.w > 1.0f) gfx_cor(sg, 0.5f, m->cima[0], m->cima[1], m->cima[2], a * (1.0f - fo)); }
    }
    if (p->junto) cbPrBlocos(p, segX, segW, a);
    cbPrMarcador(mx, a);
    if (p->junto) cbPrBlocoFoco(p, segX, segW, ult < 0 ? p->atual : ult, &dono, a); }
}


// ---- Avaliacoes (CB-05 ylIQ8) -----------------------------------------------
// A reacao ao episodio (ou ao filme): quatro circulos de vidro, o focado abre
// em capsula com o rotulo. A direita, a media das fontes escolhidas, as
// fontes com a marca e a barra espelhada critica x publico. O que a reacao
// grava e o mesmo da fileira de notas da pagina (reacao_nota_definir; o sino
// liga o lembrete do titulo).
static void rolagemChaveReacao(char chave[96], const CatItem *ci, const CatEp *ep);
static const char *const CB_REA_CHEIO[] = { "aj_heart-f", "aj_thumbs-up-f", "aj_thumbs-down-f", "aj_bell-f" };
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
static int cbReaLembrete(const char *chave) {
  char id[64];
  idbase_copiar(chave, id, sizeof id);
  return ehSerie() ? agenda_lembrete(id) : agenda_filme_avisado(id);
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
      const CatItem *ci = cat_item(idx);
      int antes = cbReaLembrete(chave);
      int ligado = ehSerie() ? agenda_alternar_lembrete(id) : agenda_filme_alternar(id, ci->titulo, ci->poster);
      if (!antes && !ligado)
        ilha_avisar("reacao", ILHA_INFO, "aj_bell-off", i18n("Lembrete indisponível"), 3000u, 0);
      else
        ilha_avisar("reacao", ILHA_OK, ligado ? "aj_bell-f" : "aj_bell-off",
                    i18n(ligado ? "Lembrete ligado" : "Lembrete desligado"), 3000u, 0);
    } else {
      char t[96];
      reacao_nota_definir(chave, dethero_nota_valor(cbReaFoco));
      snprintf(t, sizeof t, i18n("Sua reação: %s"), i18n(CB_REA_ROT[cbReaFoco]));
      ilha_avisar("reacao", ILHA_OK, CB_REA_CHEIO[cbReaFoco], t, 3000u, 0);
    }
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
#include "vitrinenotas.inc"
static void cbAvaliacoes(float a, float t) {
  static const int F[] = { EX_IMDB, EX_TOMATOES, EX_METACRITIC, EX_AUDIENCE, EX_TMDB };
  const CatItem *ci = cat_item(idx);
  char chave[96], lin[96], est[96];
  // CB-05 (serie): bolinhas de 72 a 812, rotulo 24. CF-03 (filme): a focada tem
  // 64 com o rotulo 22 e icone 28, e o bloco sobe.
  int serie = ehSerie();
  float x = CB_XE(120.0f), y = CB_Y(serie ? 767.0f : 783.0f), yRea = CB_Y(serie ? 912.0f : 905.0f);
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
  if (nota > 0) snprintf(est, sizeof est, i18n(x <= CB_XE(120.0f) + 0.5f ? "Sua reação: %s" : "sua reação: %s"), i18n(CB_REA_ROT[dethero_nota_item(nota)]));
  else snprintf(est, sizeof est, "%s", i18n(x <= CB_XE(120.0f) + 0.5f ? "Você ainda não avaliou" : "você ainda não avaliou"));
  { static CbTxt v; cbTextoVivo(&v, TXT_CB_22B, est, NV_C_GLASS_FG_88, x, y, 0.0f, 0, a); }
  cbTexto(TXT_CB_52B, i18n("O que você achou?"), NV_C_GLASS_FG, CB_XE(120.0f), CB_Y(serie ? 827.0f : 820.0f) - CB_TOPO(52.0f, 1.05f), a);
  // Reacoes: o focado abre (largura primeiro, rotulo depois: anim_expande).
  x = CB_XE(120.0f);
  for (i = 0; i < DETHERO_NOTA_N; i++) {
    const char *rot = i18n(CB_REA_ROT[i]);
    float aberta = bt_larg(CB_REA_ICO[i], rot, NULL, BT_ACAO), w, k, ic;
    int marcado = i == DETHERO_NOTA_SINO ? cbReaLembrete(chave) : nota > 0 && dethero_nota_item(nota) == i;
    float mk = foco_vivo(cbReaRot, i, marcado);
    unsigned tinta;
    const BtMola *mo;
    BtAntes ant;
    GfxRect r;
    // Largura, cor e rotulo num movimento so: um fecha na medida em que o outro abre.
    k = cbReaW[i] = foco_vivo_k(cbReaW, i, i == cbReaFoco, CB_REA_K);
    cbReaRot[i] = anim_clamp(k * 2.0f - 1.0f, 0.0f, 1.0f);
    w = anim_mistura(BT_ACAO, aberta, k); ic = anim_mistura(25.0f, 22.0f, k);
    r = (GfxRect){ x, yRea + 12.0f, w, BT_ACAO };
    mo = bt_mola(k); tinta = bt_tinta(k, BT_PAGINA, 1.0f);
    ant = bt_fundo(r, r.h * 0.5f, mk, k, BT_PAGINA, a);
    if (mk > 0.0f) gfx_anel(r, 0.5f, 2.0f, GFX_TOK_RGB(NV_C_GLASS_FG_88), a * mk);
    movfoco_icone((GfxRect){ x + anim_mistura(15.5f, 22.0f, k), r.y + (r.h - ic) * 0.5f, ic, ic }, marcado ? CB_REA_CHEIO[i] : CB_REA_ICO[i], GFX_TOK_RGB(tinta), GFX_TOK_A(tinta) * a, mo->i, movfoco_giro(CB_REA_ICO[i]));
    if (cbReaRot[i] > 0.01f) {
      GfxRecorteAnt cr = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
      cbTexto(TXT_CB_22B, rot, bt_tinta(1.0f, BT_PAGINA, 1.0f), x + 54.0f, r.y + 14.5f, a * cbReaRot[i]);
      gfx_recorte_voltar(cr);
    }
    bt_fim(ant);
    x += w + 12.0f;
  }
  // Notas da serie (ou do filme): media, fontes, critica x publico.
  { int n = 0, cr = 0, pu = 0;
    float med = cbFontesMedia(&n, &cr, &pu);
    char m[16];
    float red = anim_politica_reduzida ? anim_clamp(t * 1000.0f / NV_MOTION_FADE_REDUCED_MS, 0.0f, 1.0f) : -1.0f;
    float conta = red >= 0.0f ? 1.0f : anim_saida(anim_clamp((t - 0.7f) / 0.9f, 0.0f, 1.0f));
    float aMed = red >= 0.0f ? red : anim_clamp((t - 0.7f) / 0.2f, 0.0f, 1.0f);
    if (red >= 0.0f) { cbAvBarra = 1.0f; cbAvBarraV = 0; }
    else if (t < 1.5f) cbAvBarra = cbAvBarraV = 0.0f;
    else cbAvBarra = anim_mola2(&cbAvBarraV, cbAvBarra, 1.0f, cbDt, NV_MOTION_GLIDE_W);
    if (n > 0) {
      snprintf(m, sizeof m, "%d", (int)(med * conta + 0.5f));
      char final[16];
      snprintf(final,sizeof final,"%d",(int)(med+0.5f));
      float dir = CB_XD(1800.0f) - cbTextoLarg(TXT_CB_112B,final) - 24;
      cbTexto(TXT_CB_112B, m, NV_C_GLASS_FG, CB_XD(1800.0f)-cbTextoLarg(TXT_CB_112B,m), CB_Y(654.0f), a*aMed);
      const char *iso = idioma_iso(ajustes_idioma());
      if (!strncmp(iso,"pt",2) || !strcmp(iso,"en")) {
        const char *titulo = !strcmp(iso,"en") ? (serie?"Series average":"Movie average") : (serie?"Média da série":"Média do filme");
        cbTexto(TXT_CB_24B,titulo,NV_C_GLASS_FG,dir-cbTextoLarg(TXT_CB_24B,titulo),CB_Y(693.0f),a*aMed);
        if (n == 1) snprintf(lin,sizeof lin,"%s",i18n("1 fonte"));
        else snprintf(lin,sizeof lin,i18n("%d fontes"),n);
        cbTexto(TXT_CB_22M,lin,NV_C_GLASS_FG_88,dir-cbTextoLarg(TXT_CB_22M,lin),CB_Y(726.0f),a*aMed);
      } else {
        snprintf(lin,sizeof lin,serie ? i18n(n==1?"média da série em %d fonte":"média da série em %d fontes")
                                     : i18n(n==1?"média do filme em %d fonte":"média do filme em %d fontes"),n);
        cbTexto(TXT_CB_24M,lin,NV_C_GLASS_FG,dir-cbTextoLarg(TXT_CB_24M,lin),CB_Y(707.0f),a*aMed);
      }
      cbAvFontes(F,t,red,a);
      cbAvComparar(cr,pu,a*(red>=0 ? red : 1));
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

// ---- Sobre (CB-06, CF-04) ---------------------------------------------------
static float cbSobreCol = 1320.0f;
static void cbSobreCampo(const char *rot, const char *val, float y, float a) {
  TxtLinha l;
  cbTexto(TXT_CB_24M, i18n(rot), NV_C_GLASS_FG_62, CB_XD(1190.0f), y, a);
  l = txt_linha_corta_bruta(TXT_CB_24B, val, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, CB_XD(1800.0f) - cbSobreCol);
  txt_desenhar_alpha(l, cbSobreCol, y, a);
}
static void cbSobre(float a) {
  const CatItem *ci = cat_item(idx);
  const char *sin = sinopseDe(idx), *frase = extras_ficha_frase(), *cert;
  static MusAlbum mus;
  char lin[320] = "", criador[192] = "", periodo[24] = "", extra[64];
  float y = CB_Y(988.0f), h = 0.0f;
  int serie = ehSerie();
  if (!ci) return;
  extras_ficha_creditos(ci->imdb, criador, sizeof criador, periodo, sizeof periodo);
  // "Drama · Mistério · 2022 – 2025 · 16 anos".
  { const char *g = generoDe(idx), *ini = g ? g : "", *p;
    size_t o;
    if (!strncmp(ini, "Programa de TV", 14) || !strncmp(ini, "Filme", 5) || !strncmp(ini, i18n("Programa de TV"), strlen(i18n("Programa de TV"))))
      if ((p = strstr(ini, "\xc2\xb7")) != NULL) { ini = p + 2; while (*ini == ' ') ini++; }
    snprintf(lin, sizeof lin, "%s", ini);
    if (!periodo[0]) snprintf(periodo, sizeof periodo, "%.4s", strspn(ci->meta, "0123456789") >= 4 ? ci->meta : "");
    if (!serie && filmeMinTotal() > 0) duracaoEspacada(filmeMinTotal(), extra, sizeof extra); else extra[0] = 0;
    cert = serie ? extras_ficha_classificacao_serie() : extras_ficha_classificacao();
    if (!cert[0]) cert = ci->classificacao;
    o = strlen(lin); if (periodo[0]) snprintf(lin + o, sizeof lin - o, "%s%s", o ? " \xc2\xb7 " : "", periodo);
    o = strlen(lin); if (extra[0]) snprintf(lin + o, sizeof lin - o, "%s%s", o ? " \xc2\xb7 " : "", extra);
    if (cert[0]) { char c[32];
      if (strspn(cert, "0123456789") == strlen(cert)) snprintf(c, sizeof c, i18n("%s anos"), cert); else snprintf(c, sizeof c, "%s", !strcmp(cert, "L") ? i18n("Livre") : cert);
      o = strlen(lin); snprintf(lin + o, sizeof lin - o, "%s%s", o ? " \xc2\xb7 " : "", c); } }
  if (sin && sin[0]) {
    h = txt_bloco_corta_bruto(TXT_CB_28T, sin, 255, 255, 255, CB_XE(120.0f), 0.0f, 1000.0f, 40.0f, 0.0f, 5);
    y -= h;
    txt_bloco_corta_bruto(TXT_CB_28T, sin, GFX_TOK_BYTES(NV_C_GLASS_FG_88), CB_XE(120.0f), y, 1000.0f, 40.0f, a * GFX_TOK_A(NV_C_GLASS_FG_88), 5);
    y -= 96.0f - 73.0f;
  }
  if (frase && frase[0]) { y -= 73.0f; txt_cabe_bruta(TXT_CB_60B, frase, GFX_TOK_BYTES(NV_C_GLASS_FG), CB_XE(120.0f), y, CB_LARG, 0.5f, a); y -= 32.0f; } else y -= 40.0f;
  { char b[400]; size_t o = 0; const char *c = lin;   // um respiro so em todos os pontos
    while (*c && o + 8 < sizeof b) {
      if (!strncmp(c, "\xc2\xb7", 2)) { while (o && b[o - 1] == ' ') o--; memcpy(b + o, "  \xc2\xb7  ", 6); o += 6; c += 2; while (*c == ' ') c++; }
      else b[o++] = *c++;
    }
    b[o] = 0;
    txt_desenhar_alpha(txt_linha_corta_bruta(TXT_CB_24M, b, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 1500.0f), CB_XE(120.0f), y, a * GFX_TOK_A(NV_C_GLASS_FG_66)); }
  // Quem fez, de baixo para cima, e a marca do canal.
  { const char *v[4], *r[4], *ar = musEstadoAtual(&mus) == MUS_PRONTO ? mus.artista : "";
    int n = 0, i;
    if (serie) { r[0] = "Criação"; v[0] = criador; r[1] = "Direção"; v[1] = extras_ficha_direcao()[0] ? extras_ficha_direcao() : ci->direcao; r[2] = "Música"; v[2] = extras_ficha_musica()[0] ? extras_ficha_musica() : ar; n = 3; }
    else { r[0] = "Direção"; v[0] = ci->direcao; r[1] = "Roteiro"; v[1] = extras_ficha_roteiro(); r[2] = "Música"; v[2] = extras_ficha_musica()[0] ? extras_ficha_musica() : ar; n = 3; }
    { float larg = 106.0f;   // a coluna dos nomes segue o rotulo mais largo do idioma
      for (i = 0; i < n; i++) if (v[i] && v[i][0]) larg = fmaxf(larg, cbTextoLarg(TXT_CB_24M, i18n(r[i])));
      cbSobreCol = CB_XD(1190.0f) + larg + 24.0f; }
    y = CB_Y(938.0f);
    for (i = n - 1; i >= 0; i--) if (v[i] && v[i][0]) { cbSobreCampo(r[i], v[i], y, a); y -= 46.0f; }
    for (i = 0; serie && i < extras_n_estudios(); i++) if (extras_estudio_rede(i)) {
      const char *lg = extras_estudio_logo(i);
      if (!cbDeMarca(lg, CB_XD(1190.0f), y - 24.0f, 40.0f, 200.0f, a)) cbTexto(TXT_CB_24B, extras_estudio_nome(i), NV_C_GLASS_FG, CB_XD(1190.0f), y, a);
      break;
    } }
}

// ---- Elenco (CB-07, CF-05) --------------------------------------------------
static const CbFila CB_F_ELENCO_ = { { 120, 538, 308, 462 }, { 464, 740, 205, 226 }, 226.2f, 26, 20 };
#define CB_F_ELENCO (*cbFilaAnc(&CB_F_ELENCO_))
static int   cbElFoco, cbElDe = -1;
static float cbElPos, cbElPosV;
static CbTroca cbElTxt = CB_TROCA_PRONTA;
static void cbElItem(int i, CbItem *o) { const CatItem *ci = cat_item(idx); if (ci && i < ci->nElenco) { o->url = ci->elenco[i].foto; o->nome = ci->elenco[i].nome; } }
// O TMDB as vezes manda o papel entre aspas simples ('K'): sai sem elas.
static void cbPapel(const char *p, char *dst, size_t n) {
  size_t l = strlen(p);
  if (l >= 3 && p[0] == '\'' && p[l - 1] == '\'') snprintf(dst, n, "%.*s", (int)(l - 2), p + 1); else snprintf(dst, n, "%s", p);
}
static void cbElAbrir(int i) {
  const CatItem *ci = cat_item(idx);
  if (ci && i >= 0 && i < ci->nElenco) detail_mostrar_pessoa(ci->elenco[i].tmdb, ci->elenco[i].nome, ci->elenco[i].foto);
}
static int cbElTecla(SDL_Keycode k, int ok) {
  const CatItem *ci = cat_item(idx);
  int n = ci ? ci->nElenco : 0, d = k == SDLK_RIGHT ? 1 : -1;
  if (k == SDLK_LEFT || k == SDLK_RIGHT) {
    if (cbAcZ) { if (d < 0) { cbAcZ = 0; return 1; } return 0; }
    if (cbElFoco + d < 0 || cbElFoco + d >= n) return 0;
    if (cbTrocaVai(&cbElTxt)) cbElDe = cbElFoco;
    cbElFoco += d; return 1;
  }
  if (ok == 2) { if (cbAcZ) cbFoAbrir(CB_ELENCO); else cbElAbrir(cbElFoco); }
  return ok ? 1 : 0;
}
static void cbElTexto(int i, const CbTroca *tr, float a) {
  const CatItem *ci = cat_item(idx);
  char l1[96], l3[160] = "", p[64];
  int ne = ehSerie() ? extras_elenco_eps(ci->elenco[i].tmdb, ci->elenco[i].nome) : 0;
  if (i < 0 || i >= ci->nElenco) return;
  snprintf(l1, sizeof l1, ehSerie() ? i18n("Elenco principal   ·   %d de %d") : i18n("Elenco   ·   %d de %d"), i + 1, ci->nElenco);
  cbPapel(ci->elenco[i].papel, p, sizeof p);
  if (p[0]) snprintf(l3, sizeof l3, i18n("como %s"), p);
  { int total = ne > 0 && cbFoE > 0 && cbFolhaVitrine(cbFoUlt) ? cbLfTotalEps() : 0;
    if (ne > 0) { size_t o = strlen(l3); char e[96];
      if (total > 0 && ne >= total && ne > 1) snprintf(e, sizeof e, i18n("em todos os %d episódios"), ne);
      else snprintf(e, sizeof e, i18n(ne == 1 ? "%d episódio" : "%d episódios"), ne);
      snprintf(l3 + o, sizeof l3 - o, "%s%s", o ? "  \xc2\xb7  " : "", e); }
    cbTrio(CB_TX, cbLd(CB_FO_ELENCO, CB_Y(560.0f), CB_Y(766.0f)), l1, ci->elenco[i].nome, l3, cbLd(CB_FO_ELENCO, 860.0f, 620.0f), tr, a);
    cbLfPresenca(CB_TX, CB_Y(912.0f), ne, total, a * cbLfA()); }
}
static void cbElenco(float a) {
  const CatItem *ci = cat_item(idx);
  int n = ci ? ci->nElenco : 0;
  float liv;
  if (n < 1) return;
  if (cbElFoco >= n) cbElFoco = n - 1;
  equipe_pedir(ci);
  if (cbFoE > 0.0f) { cbElPos = (float)cbElFoco; cbElPosV = 0.0f; }
  liv = cbFilaPasso(&cbElPos, &cbElPosV, cbElFoco);
  cbTrocaPasso(&cbElTxt, cbDt);
  if (cbFo == CB_FO_ELENCO && cbFolhaVitrine(cbFo)) {
    static EquipePessoa p;
    char sub[160];
    if (cbFoElPessoa(cbFoCur, &p, sub, sizeof sub)) cbLfLeque(p.id, p.nome, p.foto, a * cbLfA());
  }
  if (cbFo == CB_FO_ELENCO && cbFoAba) {   // direcao, roteiro...: a pessoa da equipe no mesmo lugar
    static EquipePessoa p;
    static CbTxt v1, v2, v3;
    char sub[160] = "";
    if (cbFoElPessoa(cbFoCur, &p, sub, sizeof sub)) {
      cbTextoVivo(&v1, TXT_CB_24M, i18n(CB_EQ_NOME[cbFoAba]), NV_C_GLASS_FG_66, CB_TX, CB_Y(788.0f), 620.0f, 0, a);
      cbTextoVivo(&v2, TXT_CB_52B, p.nome, NV_C_GLASS_FG, CB_TX, CB_Y(820.0f), 620.0f, 0, a);
      cbTextoVivo(&v3, TXT_CB_24M, sub, NV_C_GLASS_FG_88, CB_TX, CB_Y(888.0f), 620.0f, 0, a);
      if (p.id > 0) cbLadoBotao("aj_clapperboard", i18n("Ver filmografia"), a);
      cbGrande(CB_F_ELENCO.g, p.foto, 26.0f);
    }
    return;
  }
  if (cbElTxt.sai > 0.0f && cbElDe >= 0) cbElTexto(cbElDe, NULL, a * cbElTxt.sai);
  cbElTexto(cbElFoco, &cbElTxt, a * liv);
  cbLadoBotao("aj_clapperboard", i18n("Ver filmografia"), a);
  cbTodos(CB_Y(478.0f), cbAcZ, a * cbFoVis());
  cbAcoes(CB_Y(600.0f), BT_ACAO, "aj_clapperboard", i18n("Ver filmografia"), a * cbFoVis());
  cbFila(&CB_F_ELENCO, n, cbElPos, cbElFoco, cbElItem, 215.0f, a * cbFoVis());
  if (cbElPos == (float)cbElFoco) cbGrande(CB_F_ELENCO.g, ci->elenco[cbElFoco].foto, 26.0f);
}

// ---- Mais como este (CS-07, CF-14) ------------------------------------------
static const CbFila CB_F_REL_ = { { 120, 538, 308, 462 }, { 464, 745, 170, 255 }, 194.3f, 26, 18 };
#define CB_F_REL (*cbFilaAnc(&CB_F_REL_))
#define CB_REL_MAX 24
static int   cbRelFoco, cbRelDe = -1;
static float cbRelPos, cbRelPosV;
static CbTroca cbRelTxt = CB_TROCA_PRONTA;
static int cbRelN(void) { int n = extras_n_relacionados(); return n > CB_REL_MAX ? CB_REL_MAX : n; }
static const char *cbPosterG(const char *u) { return u && u[0] ? cbUrlTam(u, "w500") : u; }
static void cbRelItem(int i, CbItem *o) { o->url = extras_relacionado_poster(i); }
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
static int cbRelTecla(SDL_Keycode k, int ok) {
  int n = cbRelN(), d = k == SDLK_RIGHT ? 1 : -1;
  if (k == SDLK_LEFT || k == SDLK_RIGHT) {
    if (cbAcZ) { if (d < 0) { cbAcZ = 0; return 1; } return 0; }
    if (cbRelFoco + d < 0 || cbRelFoco + d >= n) return 0;
    if (cbTrocaVai(&cbRelTxt)) cbRelDe = cbRelFoco;
    cbRelFoco += d; return 1;
  }
  if (ok == 2 && n) { if (cbAcZ) cbFoAbrir(CB_REL); else cbAbrirRelacionado(cbRelFoco); }
  return ok ? 1 : 0;
}
static void cbRelTexto(int i, int n, const CbTroca *tr, float a) {
  char l1[96], pos[32];
  const char *an = extras_relacionado_ano(i);
  snprintf(pos, sizeof pos, i18n("%d de %d"), i + 1, n);
  snprintf(l1, sizeof l1, "%s   \xc2\xb7   %s", i18n("Mais como este"), pos);
  cbTrio(CB_TX, cbLd(CB_FO_REL, CB_Y(560.0f), CB_Y(788.0f)), l1, extras_relacionado_titulo(i), an ? an : "", cbLd(CB_FO_REL, 860.0f, 620.0f), tr, a);
}
static void cbRelSecao(float a) {
  int n = cbRelN();
  float liv;
  if (n < 1) return;
  if (cbRelFoco >= n) cbRelFoco = n - 1;
  if (cbFoE > 0.0f) { cbRelPos = (float)cbRelFoco; cbRelPosV = 0.0f; }
  liv = cbFilaPasso(&cbRelPos, &cbRelPosV, cbRelFoco);
  cbTrocaPasso(&cbRelTxt, cbDt);
  { float f = a * (cbFoUlt == CB_FO_REL ? cbLfFechada() : 1.0f);
    if (cbRelTxt.sai > 0.0f && cbRelDe >= 0) cbRelTexto(cbRelDe, n, NULL, f * cbRelTxt.sai);
    cbRelTexto(cbRelFoco, n, &cbRelTxt, f * liv); }
  if (cbFoUlt == CB_FO_REL && cbFoE > 0.0f) cbLfRelLado(cbRelFoco, n, a * cbLfA());
  cbLadoBotao("aj_info", i18n("Ver título"), a);
  cbTodos(CB_Y(478.0f), cbAcZ, a * cbFoVis());
  cbAcoes(CB_Y(600.0f), BT_ACAO, "aj_info", i18n("Ver título"), a * cbFoVis());
  cbFila(&CB_F_REL, n, cbRelPos, cbRelFoco, cbRelItem, 0.0f, a * cbFoVis());
  if (!cbFo && cbRelPos == (float)cbRelFoco) cbGrande(CB_F_REL.g, cbPosterG(extras_relacionado_poster(cbRelFoco)), 26.0f);
}

// ---- Colecao (CF-12) --------------------------------------------------------
// As partes da saga com a do titulo aberto na frente; as outras seguem em ordem de
// lancamento. Com dois filmes, o outro ganha o texto ao lado em vez de uma fila.
#define CB_COL_LINHAS 8
static int   cbColFoco, cbColDe = -1;
static float cbColPos, cbColPosV;
static CbTroca cbColTxt = CB_TROCA_PRONTA;
static int cbColParte(int k) {   // a k-esima da fila
  int at = parteAtualColecao(), i, q = 1;
  if (at < 0) return k;
  if (!k) return at;
  for (i = 0; i < extras_n_colecao(); i++) if (i != at && q++ == k) return i;
  return at;
}
static void cbColItem(int k, CbItem *o) { o->url = extras_colecao_poster(cbColParte(k)); }
static int cbColTecla(SDL_Keycode k, int ok) {
  int n = extras_n_colecao(), d = k == SDLK_RIGHT ? 1 : -1;
  if (k == SDLK_LEFT || k == SDLK_RIGHT) {
    if (cbAcZ) { if (d < 0) { cbAcZ = 0; return 1; } return 0; }
    if (cbColFoco + d < 0 || cbColFoco + d >= n) return 0;
    if (cbTrocaVai(&cbColTxt)) cbColDe = cbColFoco;
    cbColFoco += d; return 1;
  }
  if (ok == 2) {
    if (cbAcZ) abrirListaColecao();
    else if (cbColParte(cbColFoco) == parteAtualColecao()) { pedReproduzir = 1; pedReproduzirExterno = 0; }
    else { colListaFoco = cbColParte(cbColFoco); abrirParteColecao(); }
  }
  return ok ? 1 : 0;
}
static void cbColLinha(int p, char *dst, size_t n) {
  const char *an = extras_colecao_ano(p);
  int nt = extras_colecao_nota(p), mi = extras_colecao_min(p);
  char d[32];
  snprintf(dst, n, "%s", an ? an : "");
  if (mi > 0) { cbDuracao(mi, d, sizeof d); snprintf(dst + strlen(dst), n - strlen(dst), "%s%s", dst[0] ? "  \xc2\xb7  " : "", d); }
  if (nt > 0) { badge_nota_texto(d, sizeof d, nt); snprintf(dst + strlen(dst), n - strlen(dst), "%sTMDB %s", dst[0] ? "  \xc2\xb7  " : "", d); }
}
static void cbColTexto(int k, const CbTroca *tr, float a) {
  int n = extras_n_colecao(), p = cbColParte(k), at = parteAtualColecao(), i;
  char l1[160], l3[160], t[48];
  const char *a0 = extras_colecao_ano(0), *a1 = NULL;
  for (i = n - 1; i >= 0 && !(a1 && a1[0]); i--) a1 = extras_colecao_ano(i);
  snprintf(t, sizeof t, i18n("%d filmes"), n);
  if (p == at) {
    snprintf(l1, sizeof l1, "%s  \xc2\xb7  %s", i18n("Coleção"), t);
    if (a0 && a0[0] && a1 && a1[0]) snprintf(l1 + strlen(l1), sizeof l1 - strlen(l1), "  \xc2\xb7  %s \xe2\x80\x93 %s", a0, a1);
    snprintf(l3, sizeof l3, i18n("Você está em %s"), extras_colecao_titulo(p));
    cbTrio(CB_TX, CB_Y(560.0f), l1, extras_colecao_nome(), l3, 860.0f, tr, a);
  } else {
    cbColLinha(p, l3, sizeof l3);
    snprintf(l1, sizeof l1, "%s", extras_colecao_nome());
    cbTrio(CB_TX, CB_Y(560.0f), l1, extras_colecao_titulo(p), l3, 860.0f, tr, a);
  }
}
static void cbColecao(float a) {
  const CatItem *ci = cat_item(idx);
  int n = extras_n_colecao(), p;
  float liv;
  char l[128];
  if (!ci || n < 2) return;
  if (cbColFoco >= n) cbColFoco = n - 1;
  liv = cbFilaPasso(&cbColPos, &cbColPosV, cbColFoco);
  cbTrocaPasso(&cbColTxt, cbDt);
  if (cbColTxt.sai > 0.0f && cbColDe >= 0) cbColTexto(cbColDe, NULL, a * cbColTxt.sai);
  cbColTexto(cbColFoco, &cbColTxt, a * liv);
  p = cbColParte(cbColFoco);
  cbTodos(CB_Y(478.0f), cbAcZ, a);
  if (p == parteAtualColecao()) cbAcoes(CB_Y(600.0f), BT_ACAO, "aj_play", i18n(ci->progresso > 0 && ci->progresso < ajustes_cw_concluido() ? "Continuar" : "Assistir"), a);
  else cbAcoes(CB_Y(600.0f), BT_ACAO, "aj_info", i18n("Ver título"), a);
  cbFila(&CB_F_REL, n, cbColPos, cbColFoco, cbColItem, 0.0f, a);
  if (n == 2 && !cbColFoco) {   // o outro, por extenso
    int o = cbColParte(1);
    const char *s = extras_colecao_frase_parte(o)[0] ? extras_colecao_frase_parte(o) : extras_colecao_sinopse_parte(o);
    float ao = a * anim_clamp(1.0f - 3.0f * cbColPos, 0, 1);
    txt_cabe_bruta(TXT_CB_32B, extras_colecao_titulo(o), GFX_TOK_BYTES(NV_C_GLASS_FG), CB_XE(664.0f), CB_Y(834.0f), 1100.0f, 0.7f, ao);
    cbColLinha(o, l, sizeof l); cbTexto(TXT_CB_22M, l, NV_C_GLASS_FG_88, CB_XE(664.0f), CB_Y(882.0f), ao);
    if (s[0]) txt_bloco_corta_bruto(TXT_CB_22R, s, GFX_TOK_BYTES(NV_C_GLASS_FG_66), CB_XE(664.0f), CB_Y(916.0f), 1100.0f, 30.0f, ao * GFX_TOK_A(NV_C_GLASS_FG_66), 2);
  }
  if (cbColPos == (float)cbColFoco) cbGrande(CB_F_REL.g, cbPosterG(extras_colecao_poster(p)), 26.0f);
}
// De onde os cartazes voam para a lista da saga: o grande e a fila desta pagina.
static int cbLequeRect(int p, GfxRect *out) {
  int k;
  for (k = 0; k < extras_n_colecao() && k < CB_COL_LINHAS; k++) if (cbColParte(k) == p) {
    if (!k) *out = CB_F_REL.g; else { *out = CB_F_REL.s; out->x += (float)(k - 1) * CB_F_REL.passo; }
    return 1; }
  return 0;
}

// ---- Lista da saga (CF-13 OFHVl; M-16 n9uN7, protótipo L2jolW) ---------------
// Sobre a pagina: "← Colecao", a capa, o nome, os chips e a sinopse da saga a
// esquerda; as partes em ordem de lancamento a direita, a em foco numa placa
// de vidro com a sinopse inteira. Na abertura os cartazes do leque voam ate
// as linhas (decisao 27 do dono, 17/12/2026), os textos entram um a um e a
// placa por ultimo. ↑ ↓ sem dar a volta; OK abre o titulo (no aberto, so fecha).
#define CB_LS_X     CB_XE(700.0f)
#define CB_LS_W     (CB_XD(1800.0f) - CB_LS_X)   // 1100: da placa a margem direita
#define CB_LS_Y0    183.0f
#define CB_LS_H     220.0f
#define CB_LS_PASSO 232.0f
static int   cbLsEra;                 // a lista estava aberta no quadro anterior
static float cbLsT = 10.0f, cbLsVoo, cbLsVooV, cbLsRol, cbLsRolV;
static float cbLsParado = 9.0f;       // segundos com o foco na mesma linha
static AnimBorda cbLsBorda;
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
  if (f > 0.0f && txtF && txtF[0]) hF = txt_bloco_corta_bruto(TXT_CB_22M, txtF, 255, 255, 255, x, 0.0f, CB_LS_W - 256.0f, 30.0f, 0.0f, 3);
  if (f < 1.0f && txtR && txtR[0]) hR = txt_bloco_corta_bruto(TXT_CB_22M, txtR, 255, 255, 255, x, 0.0f, CB_LS_W - 188.0f, 30.0f, 0.0f, 1);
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
    int visto = filmeVistoMin(filmeMinTotal(), ci->restanteMin, ci->progresso);
    duracaoEspacada(visto, t, sizeof t);
    snprintf(meta, sizeof meta, i18n("Parou em %s"), t);
    cbLsMeta(meta, NV_C_GLASS_FG_62, mx, ty, &prim, ae0);
  }
  if (hR > 0.0f && f < 0.5f)
    txt_bloco_corta_bruto(TXT_CB_22M, txtR, GFX_TOK_BYTES(NV_C_GLASS_FG_62), x, ty + 33.0f, CB_LS_W - 188.0f, 30.0f, ae0 * (1.0f - 2.0f * f) * GFX_TOK_A(NV_C_GLASS_FG_62), 1);
  if (hF > 0.0f && f > 0.5f)
    txt_bloco_corta_bruto(TXT_CB_22M, txtF, GFX_TOK_BYTES(NV_C_GLASS_FG_88), x, ty + 33.0f, CB_LS_W - 256.0f, 30.0f, ae0 * (2.0f * f - 1.0f) * GFX_TOK_A(NV_C_GLASS_FG_88), 3);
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
  { int cabe = (int)fmaxf(1.0f, (CB_Y(955.0f) - CB_LS_Y0 + CB_LS_PASSO - CB_LS_H) / CB_LS_PASSO);   // 3 na prancha
    float alvo = colListaFoco > cabe - 1 ? (float)(colListaFoco - cabe + 1) * CB_LS_PASSO : 0.0f;
    cbLsRol = red ? alvo : anim_mola2(&cbLsRolV, cbLsRol, alvo, cbDt, NV_MOTION_GLIDE_W); }
  cbLsFundo(a * fundo);
  // "← Colecao" no lugar do logo e do menu.
  cbIcone("aj_arrow-left", CB_XE(120.0f), CB_TP(44.0f), 36.0f, NV_C_GLASS_FG, aT * fundo);
  cbTexto(TXT_CB_24B, i18n("Coleção"), NV_C_GLASS_FG, CB_XE(170.0f), CB_TP(48.0f), aT * fundo);
  // Esquerda: capa, nome, chips, sinopse.
  { float e = red ? fundo : anim_atraso(cbLsT - CB_LS_TXT_S, 0, NV_MOTION_STAGGER_MS, CB_LS_TXT_MS), ae = aT * e, y, x;
    float d2 = (1.0f - e) * NV_MOTION_ENTER_DY;
    const char *capa = extras_colecao_capa();
    { GfxRect cp = { CB_XE(120.0f), 140.0f + d2, 240.0f, 360.0f };
      gfx_sombra_caixa(cp, (float)NV_R_CONTAINER, 0, 24.0f, 48.0f, cbAlfa(NV_C_FLOW00_SHADOW, ae));
      cbRetrato(capa && capa[0] ? cbUrlTam(capa, "w342") : "", cp, (float)NV_R_CONTAINER, ae); }
    y = 540.0f + d2;
    y += txt_bloco_corta_bruto(TXT_CB_52B, extras_colecao_nome(), GFX_TOK_BYTES(NV_C_GLASS_FG), CB_XE(120.0f), y - CB_TOPO(52.0f, 1.08f), 520.0f, 56.0f, ae, 2) + 16.0f;
    x = CB_XE(120.0f);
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
      txt_bloco_corta_bruto(TXT_CB_22M, extras_colecao_sinopse(), GFX_TOK_BYTES(NV_C_GLASS_FG_88), CB_XE(120.0f), y, 520.0f, 32.0f,
                            ae * GFX_TOK_A(NV_C_GLASS_FG_88), 6); }
  // Direita: as partes.
  cbTexto(TXT_CB_22B, i18n("Ordem de lançamento"), NV_C_GLASS_FG_62, CB_LS_X + 20.0f, 140.0f, aT * fundo);
  if (dy != 0.0f) gfx_transformar(0, 0, 1, 0, dy);
  gfx_recorte(0, 175.0f, NV_TELA_W, CB_Y(955.0f) - 175.0f);
  // A placa do foco acende na propria linha, junto com o texto dela.
  for (i = 0; i < n; i++) {
    float f = foco_vivo(cbLsCampoUrl, i, i == colListaFoco), e;
    GfxRect pl = { CB_LS_X, CB_LS_Y0 + (float)i * CB_LS_PASSO - cbLsRol, CB_LS_W, CB_LS_H };
    if (f <= 0.0f) continue;
    // Saga comprida com a tecla segurada: a placa espera na ponta, meio a vista.
    pl.y = anim_clamp(pl.y, 251.0f - CB_LS_H, CB_Y(879.0f));
    e = f * (red ? fundo : anim_atraso(cbLsT - CB_LS_TXT_S, colListaFoco - (int)(cbLsRol / CB_LS_PASSO) + 1, NV_MOTION_STAGGER_MS, CB_LS_TXT_MS));
    gfx_cor(pl, (float)NV_R_CONTAINER / pl.h, 1, 1, 1, 0.10f * aT * e);   // quem sobe e o cartaz
    cbIcone("aj_chevron-right", pl.x + pl.w - 60.0f, pl.y + pl.h * 0.5f - 20.0f, 40.0f, NV_C_GLASS_FG, aT * e);
  }
  // Os textos antes: o cartaz que ainda voa passa por cima deles, nao por baixo.
  for (int passo = 0; passo < 2; passo++) for (i = 0; i < n; i++) {
    float y = CB_LS_Y0 + (float)i * CB_LS_PASSO - cbLsRol, e;
    GfxRect fim = { CB_LS_X + 20.0f, y + 20.0f, 120.0f, 180.0f }, r = fim, ini;
    const char *po = extras_colecao_poster(i);
    if (y > CB_Y(955.0f) || y + CB_LS_H < 175.0f) continue;
    e = red ? fundo : anim_atraso(cbLsT - CB_LS_TXT_S, i - (int)(cbLsRol / CB_LS_PASSO) + 1, NV_MOTION_STAGGER_MS, CB_LS_TXT_MS);
    if (!passo) { cbListaLinha(i, atual, y, foco_vivo(cbLsCampoUrl, i, i == colListaFoco), e, aT); continue; }
    // O voo: do leque ate a linha (quem nao esta no leque so aparece).
    if (cbLequeRect(i, &ini) && cbLsVoo < 0.999f) {
      r.x = anim_mistura(ini.x, fim.x, cbLsVoo); r.y = anim_mistura(ini.y, fim.y, cbLsVoo);
      r.w = anim_mistura(ini.w, fim.w, cbLsVoo); r.h = anim_mistura(ini.h, fim.h, cbLsVoo);
      gfx_sem_recorte();
      float rp = ajustes_raio_poster_px();
      cbLsCartaz(r, po, i == atual, anim_mistura((float)NV_R_CONTAINER, rp, cbLsVoo), a);
      gfx_recorte(0, 175.0f, NV_TELA_W, 780.0f);
    } else {
      float f = foco_vivo(cbLsCampoUrl, i, i == colListaFoco), ac = a * (cbLequeRect(i, &ini) ? 1.0f : e);
      float rp = ajustes_raio_poster_px();
      BtAntes ant = bt_ergue(r, rp, f, MOVF_CARTAZ, ac);
      cbLsCartaz(r, po, i == atual, rp, ac);
      bt_fio(r, rp, f, ac);
      bt_fim(ant);
    }
  }
  gfx_sem_recorte();
  if (dy != 0.0f) gfx_sem_transformar();
  // Dicas do pe.
  { float e = red ? fundo : anim_atraso(cbLsT - CB_LS_TXT_S, 4, NV_MOTION_STAGGER_MS, CB_LS_TXT_MS);
    char dica[240];
    snprintf(dica, sizeof dica, "↑ ↓  %s   ·   OK  %s   ·   %s  %s", i18n("Escolher filme"), i18n("Ver detalhes"), i18n("Voltar"), i18n("Coleção"));
    cbTexto(TXT_CB_22B, dica, NV_C_GLASS_FG_62, CB_LS_X + 20.0f, CB_Y(972.0f), aT * e); }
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
  if (k == 0) u = trailerFonte(0, qual, 0, NULL, NULL);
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
#ifdef NV_TPK
  trailerYoutubeCancelar();
  trailerCartaoPend = -1;
#endif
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
    if (cbAcZ) { if (novo < cbTrFoco) { cbAcZ = 0; return 1; } return 0; }
    if (novo < 0 || novo >= n) return 0;
    // Trocar de video apaga o aviso na hora (CB-08).
    cbTrFechar();
    if (cbTrocaVai(&cbTrTxt)) cbTrTxtDe = cbTrFoco;
    cbCenaDx = novo > cbTrFoco ? 1.0f : -1.0f; cbCenaDy = 0.0f;
    cbTrFoco = novo; cbTrTempo = cbCenaT = 0.0f; cbTrTentou = 0;
    return 1;
  }
  if (ok == 2 && cbAcZ && !cbFo) { cbFoAbrir(CB_TRAIL); return 1; }
  if (ok == 2) {
#ifdef NV_TPK
    // A previa por titulo pode ter aberto antes de chegar o video no idioma pedido.
    if ((!cbTrDono || cbTrQual != TRF_YOUTUBE) && trailerPrefereCartao(cbTrFoco) &&
        (trailerfonte_yt_local() || extras_tpk_youtube_disponivel())) {
      cbTrFechar();
      tocarTrailerCheioSom(cbTrFoco, 1);
    } else
#endif
    // "Assistir com som": o video que ja toca vai para a tela cheia.
    if (cbTrDono && trailer_aberto() && !trailer_cheia() && cbTrUrl[0]) cbTrAbrir(cbTrUrl, cbTrQual, 1, 1);
    else {
      int q;
      const char *u = cbTrFonte(cbTrFoco, &q);
      if (u) cbTrAbrir(u, q, 1, 1);
      else { cbTrFechar(); tocarTrailerCheioSom(cbTrFoco, 1); }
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
static void cbTrTipo(int k, const char **rot) {
  int of = 0, tp = 0;
  switch (extras_trailer_metadados(k, &of, &tp)) {
    case EX_VIDEO_TEASER:  *rot = i18n("Teaser"); break;
    case EX_VIDEO_TRAILER: *rot = i18n("Trailer"); break;
    default:               *rot = i18n("Vídeo"); break;
  }
}
// ---- Trailers: a pagina (CB-08, CB-09, CF-15) -------------------------------
static const CbFila CB_F_TRAIL_ = { { 120, 730, 480, 270 }, { 1180, 790, 298, 168 }, 322.0f, 22, 18 };
#define CB_F_TRAIL (*cbFilaAnc(&CB_F_TRAIL_))
#define CB_TR_TX CB_XE(636.0f)
static void cbTrItem(int i, CbItem *o) { o->url = extras_trailer_miniatura(i); o->nome = extras_trailer_nome(i); }
static void cbTrTexto(int k, float a, const CbTroca *tr) {
  const char *rot;
  char l1[96], pos[32];
  int n = extras_n_trailers(), ano = extras_trailer_ano(k);
  if (k < 0 || k >= n || a <= 0.002f) return;
  cbTrTipo(k, &rot);
  snprintf(pos, sizeof pos, i18n("%d de %d"), k + 1, n);
  if (ano > 0) snprintf(l1, sizeof l1, "%s  \xc2\xb7  %d  \xc2\xb7  %s", rot, ano, pos); else snprintf(l1, sizeof l1, "%s  \xc2\xb7  %s", rot, pos);
  cbTrio(cbLd(CB_FO_TRAIL, CB_TR_TX, CB_XE(120.0f)), cbLd(CB_FO_TRAIL, CB_Y(734.0f), CB_Y(600.0f)), l1, extras_trailer_nome(k), NULL, cbLd(CB_FO_TRAIL, 510.0f, 900.0f), tr, a);
}
static void cbTrailersPartes(float aFila, float aTexto, float aCap, float escCap) {
  int n = extras_n_trailers();
  if (cbFoE > 0.0f) { cbTrPos = (float)cbTrFoco; cbTrPosV = 0.0f; }
  float liv = cbFilaPasso(&cbTrPos, &cbTrPosV, cbTrFoco), w = bt_larg("aj_play", i18n("Assistir com som"), NULL, BT_ACAO);
  static char dono;
  cbTrocaPasso(&cbTrTxt, cbDt);
  if (cbTrTxt.sai > 0.0f && cbTrTxtDe >= 0) cbTrTexto(cbTrTxtDe, aTexto * cbTrTxt.sai, NULL);
  cbTrTexto(cbTrFoco, aTexto * liv, &cbTrTxt);
  if (cbFoUlt == CB_FO_TRAIL && cbFoE > 0.0f) cbLfPelicula(cbTrFoco, aTexto * cbLfA());
  if (aCap * aTexto * liv > 0.002f) {
    if (escCap != 1.0f) gfx_transformar(CB_TR_TX + w * 0.5f, CB_Y(968.0f), escCap, 0, 0);
    bt(cbLd(CB_FO_TRAIL, CB_TR_TX, CB_XE(120.0f)), CB_Y(944.0f), BT_ACAO, "aj_play", i18n("Assistir com som"), NULL, 0, NULL, foco_vivo(&dono, 0, cbFo ? cbFoLado(0) : !cbAcZ), BT_PAGINA, aTexto * aCap * liv);
    if (escCap != 1.0f) gfx_sem_transformar();
  }
  aFila *= cbFoVis();
  if (n > 1) cbTodos(CB_Y(670.0f), cbAcZ, aFila);
  cbFila(&CB_F_TRAIL, n, cbTrPos, cbTrFoco, cbTrItem, 298.0f, aFila);
  if (!cbFo && cbTrPos == (float)cbTrFoco && aTexto > 0.5f) cbGrande(CB_F_TRAIL.g, extras_trailer_miniatura(cbTrFoco), 22.0f);
  // A previa toca atras da pagina: o aviso ao lado do botao.
  if (cbTrAviso * aTexto > 0.002f) {
    float x = cbLd(CB_FO_TRAIL, CB_TR_TX, CB_XE(120.0f)) + w + 18.0f, e = cbTrAviso;
    cbIcone("aj_volume-x", x, CB_Y(956.0f), 24.0f, NV_C_GLASS_FG_66, aTexto * e);
    cbTexto(TXT_CB_22M, i18n("Prévia sem som"), NV_C_GLASS_FG_66, x + 32.0f, CB_Y(954.5f), aTexto * e);
  }
}
static void cbTrLinha(float a) {   // o andamento da previa, sobre o cartao
  double d = video_duracao();
  float f = d > 0.5 ? anim_clamp((float)(video_pos() / d), 0.0f, 1.0f) : 0.0f, e = cbTrAviso * a;
  GfxRect t = { CB_XE(140.0f), CB_Y(976.0f), 440.0f, 5.0f };
  if (e <= 0.002f || !cbGrandeParado()) return;
  gfx_cor(t, 0.5f, 1, 1, 1, 0.4f * e); t.w = fmaxf(5.0f, t.w * f); gfx_cor(t, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), e);
}
static void cbTrailers(float a) {
  float v = cbTrVolta;
  if (extras_n_trailers() < 1) return;
  if (cbTrFoco >= extras_n_trailers()) cbTrFoco = 0;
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
      cbGrandeDesenhar(aFila); cbLogo(aTopo); cbMenu(aTopo, dt); }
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
  barra = (GfxRect){ anim_mistura(CB_XE(140.0f), CB_XE(120.0f), ent), anim_mistura(CB_Y(976.0f), CB_Y(996.0f), ent),
                     anim_mistura(440.0f, CB_LARG, ent), anim_mistura(4.0f, 8.0f, sai) };
  {
    float aBar = t < 0.9f ? 1.0f : aOsd;
    float ab = aOsd;
    if (aBar > 0.002f) {
      { float pos[2] = { 0.0f, 1.0f };
        unsigned cor[2] = { cbAlfa(CB_S00, aBar), cbAlfa(CB_S65, aBar) };
        gfx_degrade((GfxRect){ 0, CB_Y(780.0f), NV_TELA_W, 300.0f }, 0, 0, 2, pos, cor); }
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
      cbIcone("aj_clapperboard", CB_XE(120.0f), CB_Y(931.0f) + dy, 32.0f, NV_C_GLASS_FG, ab);
      { TxtLinha l = txt_linha_corta_bruta(TXT_CB_28B, extras_trailer_nome(cbTrFoco), GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 1200.0f);
        txt_desenhar_alpha(l, CB_XE(162.0f), CB_Y(930.0f) + dy, ab); }
      cbIcone(trailer_com_som() ? "aj_volume-2" : "aj_volume-x", CB_XD(1800.0f) - ws - 42.0f, CB_Y(931.0f) + dy, 32.0f, NV_C_GLASS_FG, ab);
      cbTexto(TXT_CB_28B, som, NV_C_GLASS_FG, CB_XD(1800.0f) - ws, CB_Y(930.0f) + dy, ab);
    }
  }
  return 1;
}

// ---- Musica (CB-11, CF-16; faixas CB-12, QR CB-13 na folha da Ilha) ---------
// O disco e o cartao grande. A previa de 30 s comeca com o foco parado e segue
// pelo album; ← → andam nos controles. "Faixas" abre a lista ao lado, com o disco
// e os controles ainda na tela.
#define CB_MU_CAPA ((GfxRect){ CB_XE(120.0f), CB_Y(692.0f), 308.0f, 308.0f })
static int   cbMuFoco = 1, cbMuFaixa, cbMuTentou, cbMuTempSel = -1;
static int cbMuTemp(void) { return cbMuTempSel >= 0 ? cbMuTempSel : musTemp(); }
static int cbMuAlbum(MusAlbum *al) {
  const CatItem *ci = cat_item(idx);
  if (!ci || !ci->imdb[0] || (ehSerie() && cbMuTemp() <= 0)) return 0;
  return mus_estado(ci->imdb, cbMuTemp(), al) == MUS_PRONTO && al->n > 0;
}
static void cbMuTocar(int faixa) {
  static MusAlbum al;
  const CatItem *ci = cat_item(idx);
  if (!ci || !cbMuAlbum(&al)) return;
  if (faixa < 0) faixa = 0;
  if (faixa >= al.n) faixa = al.n - 1;
  cbMuFaixa = faixa;
  musicaui_preparar_previa();
  (void)musicaui_previa_album(&al, ci->imdb, cbMuTemp(), faixa);
}
static void cbMuPausar(void) {
  if (musicaui_previa_atual() >= 0) musicaui_previa_pausar(!musicaui_previa_pausada()); else cbMuTocar(cbMuFaixa);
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
    case 0: cbMuTocar(cbMuFaixa > 0 ? cbMuFaixa - 1 : 0); break;
    case 1: cbMuPausar(); break;
    case 2: if (cbMuFaixa + 1 < n) cbMuTocar(cbMuFaixa + 1); break;
    default: {
      const CatItem *ci = cat_item(idx);
      if (!ci || !n) break;
      float e = gfx_escala();
      GfxRect r = CB_MU_CAPA;
      musicaui_origem((GfxRect){r.x*e, r.y*e, r.w*e, r.h*e});
      musicaui_abrir(&al, ci->imdb, ci->titulo, atoi(ci->meta), cbMuTemp());
      musicaui_estilo_cb(1);
      if (ehSerie()) musicaui_temporadas(ci->temporadas, ci->nTemporadas);
      if (cbMuFoco == 4) musicaui_mostrar_qr();
      break;
    }
  }
  return 1;
}
static void cbMusica(float a) {
  static MusAlbum al;
  static CbTxt v1, v2, v3;
  int atual, toca, prox, naLista = cbFo != 0;
  char l[200], t[16];
  float x = CB_TX, f = 0.0f, aL = cbFoVis(), fim;
  if (!cbMuAlbum(&al)) return;
  if (!cbMuTentou && cbRelogio * 1000.0f >= (float)NV_MOTION_DWELL_MS && !musicaui_visivel()) { cbMuTentou = 1; cbMuTocar(cbMuFaixa); }
  atual = musicaui_previa_atual();
  if (atual >= 0) cbMuFaixa = atual;
  if (cbMuFaixa >= al.n) cbMuFaixa = 0;
  toca = atual >= 0 && !musicaui_previa_pausada();
  cbGrande(CB_MU_CAPA, al.capa, 20.0f);
  { const char *art = al.faixa[cbMuFaixa].artista[0] ? al.faixa[cbMuFaixa].artista : al.artista; char p[48];
    snprintf(p, sizeof p, i18n("Faixa %d de %d"), cbMuFaixa + 1, al.n);
    snprintf(l, sizeof l, "%s  \xc2\xb7  %s", p, art);
    cbTextoVivo(&v1, TXT_CB_24M, l, NV_C_GLASS_FG_66, x, CB_Y(700.0f), 620.0f, 0, a); }
  cbTextoVivo(&v2, TXT_CB_52B, al.faixa[cbMuFaixa].titulo, NV_C_GLASS_FG, x, CB_Y(732.0f), naLista ? 620.0f : 1000.0f, 0, a);
  #define CB_MF(i) (naLista ? 0.0f : foco_vivo(&cbMuFoco, i, cbMuFoco == (i)))
  bt(CB_XE(464.0f), CB_Y(830.0f), BT_ACAO, "aj_skip-back", NULL, NULL, 0, NULL, CB_MF(0), BT_PAGINA, a);
  bt(CB_XE(532.0f), CB_Y(830.0f), BT_ACAO, toca ? "aj_pause" : "aj_play", NULL, NULL, 0, NULL, CB_MF(1), BT_PAGINA, a);
  bt(CB_XE(600.0f), CB_Y(830.0f), BT_ACAO, "aj_skip-forward", NULL, NULL, 0, NULL, CB_MF(2), BT_PAGINA, a);
  if (aL > 0.002f) {
    float w = bt(CB_XE(680.0f), CB_Y(830.0f), BT_ACAO, "aj_list-music", i18n("Faixas"), NULL, 0, NULL, CB_MF(3), BT_PAGINA, a * aL), bx = CB_XE(692.0f) + w, bw;
    const char *m = extras_caminho_marca_nome("apple-music-ouca");
    GLuint tm = m[0] ? tex_obter(m) : 0;
    float asp = tm ? tex_aspecto(m) : 4.64f, fo = CB_MF(4);
    bw = 36.0f * (asp > 0 ? asp : 4.64f);
    { GfxRect b = { bx, CB_Y(830.0f), bw + 48.0f, BT_ACAO };   // o selo e branco: em foco claro, so o aro
      const Acetinado *ac = cbAcet();
      int claro = ac->tinta[0] <= 0.5f;
      BtAntes ant = bt_fundo(b, b.h * 0.5f, 0, claro ? 0.0f : fo, BT_PAGINA, a * aL);
      if (claro) gfx_anel(b, 0.5f, NV_FOCUS_RING_W, ac->cima[0], ac->cima[1], ac->cima[2], a * aL * fo);
      if (tm) { gfx_tex_aspect_atual = 0.0f; gfx_rect((GfxRect){ bx + 24.0f, CB_Y(840.0f), bw, 36.0f }, tm, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, a * aL); }
      bt_fim(ant); }
    prox = cbMuFaixa + 1;
    if (prox < al.n) {
      cbTexto(TXT_CB_22M, i18n("A seguir"), NV_C_GLASS_FG_62, CB_XD(1800.0f) - cbTextoLarg(TXT_CB_22M, i18n("A seguir")), CB_Y(826.0f), a * aL);
      snprintf(l, sizeof l, "%s", al.faixa[prox].titulo);
      if (al.faixa[prox].dur > 0) snprintf(l + strlen(l), sizeof l - strlen(l), "  \xc2\xb7  %d:%02d", al.faixa[prox].dur / 60, al.faixa[prox].dur % 60);
      cbTextoVivo(&v3, TXT_CB_24B, l, NV_C_GLASS_FG, CB_XD(1800.0f), CB_Y(856.0f), 620.0f, 1, a * aL);
    }
  }
  #undef CB_MF
  if (atual >= 0) f = anim_clamp((float)(musicaui_previa_pos() / 30.0), 0.0f, 1.0f);
  fim = anim_mistura(CB_XD(1800.0f), CB_XD(1084.0f), anim_clamp(cbFoE, 0, 1));
  { GfxRect tr = { x, CB_Y(944.0f), fim - x, 6.0f };
    gfx_cor(tr, 0.5f, 1, 1, 1, 0.25f * a); tr.w *= f; if (tr.w > 1.0f) gfx_cor(tr, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), a); }
  snprintf(t, sizeof t, "%d:%02d", (int)(f * 30.0f) / 60, (int)(f * 30.0f) % 60);
  cbTexto(TXT_CB_22M, t, NV_C_GLASS_FG, x, CB_Y(970.0f), a);
  { const char *pr = i18n("Prévia  ·  0:30"); cbTexto(TXT_CB_22M, pr, NV_C_GLASS_FG_66, fim - cbTextoLarg(TXT_CB_22M, pr), CB_Y(970.0f), a); }
}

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
  float x = CB_XE(180.0f);
  TxtLinha l;
  if (a <= 0.002f) return;
  cbInicial(quem, CB_XE(120.0f), y, 44.0f, TXT_CB_22B, a);
  l = txt_linha_corta_bruta(TXT_CB_24B, quem && quem[0] ? quem : "Trakt", GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 360.0f);
  txt_desenhar_alpha(l, x, y + 8.0f, a);
  x += (float)l.w + 18.0f;
  if (nota > 0 && cbFo) {
    float c[3];
    static const float vazia[4] = { 1, 1, 1, 0.22f };
    cbCorTom(0, &c[0], &c[1], &c[2]);
    cbLfEstrelas(x, y + 13.0f, 18.0f, (float)nota, c, vazia, a);
    x += 5.0f * 21.0f + 20.0f;
  } else if (nota > 0) {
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
#define CB_RE_PE   CB_Y(880.0f)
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
static int cbReEscura;   // 1 = sobre o balao branco da lista
static float cbReTrecho(int i, float x, float y, TxtEstilo est, float larg, float lh, float trk, int linhas, float a) {
  const char *t = extras_comentario_texto(i);
  if (!t) return 0.0f;
  if (extras_comentario_spoiler(0, i))
    return txt_bloco_corta_bruto(est, i18n("Esta resenha conta partes da história. Abra a leitura para revelar."),
                                 GFX_TOK_BYTES(cbReEscura ? NV_C_HOME21_C_121316 : NV_C_GLASS_FG_62), x, y, larg, lh, a, linhas);
  return cbTrkBloco(est, cbReTrechoTexto(t, est, larg, trk, linhas), cbReEscura ? NV_C_HOME21_C_121316 : NV_C_GLASS_FG, x, y, larg * 1.01f, lh, trk, a, linhas);
}
// `lado` = com a lista aberta: a coluna estreita e o trecho ganha linhas.
static void cbReBloco(int i, float dx, float aMeta, float aTxt, float dyMeta, int lado) {
  float larg = lado ? 940.0f : 1400.0f, h;
  int lin = lado ? 5 : 2;
  h = cbReTrecho(i, CB_XE(120.0f), 0.0f, TXT_CB_40M, larg, CB_RE_LH, CB_RE_TRK, lin, 0.0f);
  { float y = CB_RE_PE - h;
    if (lado) cbLfAspas(y - 64.0f - 150.0f + dyMeta, aMeta);
    cbReMeta(i, y - 64.0f + dyMeta, aMeta);
    cbReTrecho(i, CB_XE(120.0f) + dx, y - CB_TOPO(40.0f, 1.32f) - 4.4f, TXT_CB_40M, larg, CB_RE_LH, CB_RE_TRK, lin, aTxt); }
}
static void cbReBlocos(int i, float dx, float aMeta, float aTxt, float dyMeta) {
  float v = cbFoVis(), l = anim_clamp(2.2f * cbFoE - 1.2f, 0, 1);
  if (v > 0.002f) cbReBloco(i, dx, aMeta * v, aTxt * v, dyMeta, 0);
  if (l > 0.002f) cbReBloco(i, 0.0f, aMeta * l, aTxt * l, dyMeta, 1);
}
static float cbReBotao(float x, const char *ico, const char *rot, int q, CbTxt *v, float a) {
  return bt(x, CB_Y(926.0f), BT_ACAO, ico, rot, NULL, 0, v, foco_vivo(&cbReAcao, q, cbFo ? q < 3 && cbFoLado(q) : cbReAcao == q), BT_PAGINA, a) + 12.0f;
}
static void cbResenhas(float a) {
  int n = extras_n_comentarios(), i;
  char rot[96];
  float x = CB_XE(120.0f);
  if (n < 1) return;
  if (cbReFoco >= n) cbReFoco = n - 1;
  i = cbReFoco;
  cbTrocaT(&cbReT);
  cbTrocaPasso(&cbReTxt, cbDt);
  cbReX = anim_mola2(&cbReXV, cbReX, 0.0f, cbDt, NV_MOTION_GLIDE_W);
  if (cbReTxt.sai > 0.0f && cbReDe >= 0 && cbReDe < n) {
    float k = cbReTxt.sai, fora = anim_politica_reduzida ? 0.0f : -(float)cbReDir * 60.0f * (1.0f - k);
    cbReBlocos(cbReDe, fora, a * k, a * k, 0.0f);
  }
  { float e = cbTrocaLinha(&cbReTxt, 0);
    cbReBlocos(i, anim_politica_reduzida ? 0.0f : cbReX, a * e, a * cbTrocaLinha(&cbReTxt, 1), cbTrocaDy(e)); }
  x += cbReBotao(x, "aj_book-open", i18n("Ler resenha"), CB_RE_LER, NULL, a);
  { static CbTxt v;
    cbReUtil(i, rot, sizeof rot);
    x += cbReBotao(x, "aj_thumbs-up", rot, CB_RE_UTIL, &v, a); }
  x += cbReBotao(x, "aj_pencil", i18n("Escrever"), CB_RE_ESCREVER, NULL, a);
  a *= cbFoVis();
  if (n < 2 || a <= 0.002f) return;
  snprintf(rot, sizeof rot, i18n("Ver todas · %d"), n);
  cbReBotao(x, "aj_list", rot, CB_RE_TODAS, NULL, a);
  // A proxima e onde estamos, na ponta direita.
  { static CbTxt v;
    int de = 0, ate = n, k;
    float w;
    snprintf(rot, sizeof rot, i18n("%d de %d"), i + 1, n);
    w = cbTextoLarg(TXT_CB_19M, rot);
    cbTextoVivo(&v, TXT_CB_19M, rot, NV_C_GLASS_FG_66, CB_XD(1800.0f), CB_Y(884.0f), 0.0f, 1, a);
    if (n > 15) { de = i - 7; if (de < 0) de = 0; if (de > n - 15) de = n - 15; ate = de + 15; }
    x = CB_XD(1800.0f) - w - 14.0f;
    for (k = ate - 1; k >= de; k--) {
      float f = foco_vivo(&cbReFoco, k, k == i), ws = anim_mistura(16.0f, 32.0f, f);
      x -= ws;
      gfx_cor((GfxRect){ x, CB_Y(894.0f), ws, 4.0f }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), anim_mistura(0.32f, 1.0f, f) * a);
      x -= 6.0f;
    } }
  { static CbTxt vq, vn;
    static char dono;
    static float w, aP;
    int nx = i + 1, tem = nx < n, nt;
    const char *q = tem ? extras_comentario_usuario(nx) : NULL;
    char nota[16] = "";
    float f = foco_vivo(&dono, 0, tem && cbReAcao == CB_RE_PROXIMA), alvo, wq;
    unsigned tinta = bt_tinta(f, BT_PAGINA, 1.0f), fraca = bt_tinta(f, BT_PAGINA, 0.66f);
    BtAntes ant;
    aP = cbRampa(aP, tem ? 1.0f : 0.0f, cbDt, 160.0f);
    if (aP <= 0.002f) return;
    if (!q || !q[0]) q = "Trakt";
    nt = tem ? extras_comentario_nota(nx) : 0;
    if (nt > 0) snprintf(nota, sizeof nota, "%d/10", nt);
    wq = fminf(cbTextoLarg(TXT_CB_22B, q), 260.0f);
    alvo = 58.0f + wq + (nota[0] ? 10.0f + cbTextoLarg(TXT_CB_22M, nota) : 0.0f) + 50.0f;
    w = w <= 0.0f || anim_dt_quadro <= 0.0f ? alvo : anim_mola(w, alvo, cbDt, NV_MOTION_FOCUS_K);
    x = CB_XD(1800.0f) - w;
    a *= aP;
    ant = bt_fundo((GfxRect){ x, CB_Y(926.0f), w, BT_ACAO }, BT_ACAO * 0.5f, 0, f, BT_PAGINA, a);
    cbInicial(q, x + 8.0f, CB_Y(934.0f), 40.0f, TXT_CB_18S, a);
    cbTextoVivo(&vq, TXT_CB_22B, q, tinta, x + 58.0f, CB_Y(940.5f), 260.0f, 0, a);
    if (nota[0]) cbTextoVivo(&vn, TXT_CB_22M, nota, fraca, x + 58.0f + wq + 10.0f, CB_Y(940.5f), 0.0f, 0, a);
    cbIcone("aj_chevron-right", CB_XD(1800.0f) - 42.0f, CB_Y(943.0f), 22.0f, tinta, a);
    bt_fim(ant); }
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
#define CB_RW_ALTURA CB_Y(740.0f)
#define CB_RW_X    CB_XE(620.0f)
#define CB_RW_W    (CB_XD(1680.0f) - CB_RW_X)   // 1060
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
  ilha_avisar("cb-resenha", ILHA_INFO, "aj_link-2",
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
static int cbModo(void);
static int cbFoTem(int s);
static void cbRwFechar(void) {
  if (cbRw == CB_RW_ESCREVER) {
    celular_fechar();
    if (cbRwTeclado && teclado_aberto()) teclado_fechar_imediato();
    cbRwTeclado = 0;
    memset(cbRwTexto, 0, sizeof cbRwTexto);
  }
  cbRwSaindo = cbRw; cbRw = CB_RW_NADA;
  if (cbModo() && cbSecao() == CB_RESEN && cbFoTem(CB_RESEN)) cbFoAbrir(CB_RESEN);   // veio da lista: volta para ela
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
      ilha_avisar("cb-resenha", ILHA_OK, "aj_check", i18n("Resenha publicada no Trakt"), 3200, 0);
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

static float cbRwBotao(float x, float y, const char *ico, const char *rot, int seta, float f, float op, float a) {
  if (seta) return btSeta(x, y, rot, f, a * op);
  return bt(x, y, BT_ACAO, ico, rot, NULL, 0, NULL, f, BT_PAGINA, a * op);
}
static float cbRwLinhaIcone(const char *ico, const char *txt, float y, float a) {
  cbIcone(ico, CB_XE(120.0f), y, 28.0f, NV_C_GLASS_FG_62, a);
  cbTexto(TXT_CB_22M, txt, NV_C_GLASS_FG_88, CB_XE(160.0f), y + 1.0f, a);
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
  gfx_cor((GfxRect){ CB_XE(120.0f), y, 72.0f, 72.0f }, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_393D47), a);
  cbTexto(TXT_CB_32B, ini, NV_C_GLASS_FG, CB_XE(156.0f) - cbTextoLarg(TXT_CB_32B, ini) * 0.5f, y + 17.0f, a);
  { TxtLinha l = txt_linha_corta_bruta(TXT_CB_24B, quem ? quem : "", GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 310.0f);
    txt_desenhar_alpha(l, CB_XE(210.0f), y + 7.0f, a); }
  cbTexto(TXT_CB_22M, i18n("Resenha no Trakt"), NV_C_GLASS_FG_62, CB_XE(210.0f), y + 38.0f, a);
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
  gfx_cor((GfxRect){ CB_XE(120.0f), y, 400.0f, 1.0f }, 0, GFX_TOK_RGB(NV_C_EO_CHIP_ON), GFX_TOK_A(NV_C_EO_CHIP_ON) * a);
  y += 1.0f + 20.0f;
  if (nota > 0) {
    char num[8];
    float wn;
    snprintf(num, sizeof num, "%d", nota);
    wn = cbTexto(TXT_CB_112B, num, NV_C_GLASS_FG, CB_XE(120.0f), y - CB_TOPO(112.0f, 1.0f), a * (1.0f - cbRwCurtirSai));
    cbTexto(TXT_CB_32S, "/10", NV_C_GLASS_FG_62, CB_XE(120.0f) + wn + 4.0f, y + 61.0f, a * (1.0f - cbRwCurtirSai));
    y += 112.0f + 20.0f;
    snprintf(lin, sizeof lin, i18n("nota de %s"), quem ? quem : "");
    { TxtLinha l = txt_linha_corta_bruta(TXT_CB_22M, lin, GFX_TOK_BYTES(NV_C_GLASS_FG_62), 255, 400.0f);
      txt_desenhar_alpha(l, CB_XE(120.0f), y, a * GFX_TOK_A(NV_C_GLASS_FG_62)); }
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
        float h = txt_bloco_bruto(TXT_CB_24R, q, GFX_TOK_BYTES(NV_C_GLASS_FG_88), x, y - CB_TOPO(24.0f, CB_RW_LH / 24.0f), CB_RW_W, CB_RW_LH,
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
  { GfxRecorteAnt cr = gfx_recorte_dentro(CB_RW_X - 20.0f, CB_RW_TOPO + dy, CB_RW_W + 40.0f, CB_RW_ALTURA);
    float y = CB_RW_TOPO + dy - cbRwRol;
    cbTexto(TXT_CB_22B, lin, NV_C_GLASS_FG_62, CB_RW_X + xTroca, y, aTxt);
    if (extras_comentario_spoiler(0, i) && !cbRwRevela) {
      txt_bloco_corta_bruto(TXT_CB_24R, i18n("Esta resenha conta partes da história. OK revela o texto."),
                            GFX_TOK_BYTES(NV_C_GLASS_FG_62), CB_RW_X + xTroca, y + 47.0f, CB_RW_W, CB_RW_LH, aTxt, 3);
      cbRwAltTexto = 47.0f + CB_RW_LH;
    } else cbRwAltTexto = 47.0f + cbRwTextoDesenhar(i, CB_RW_X + xTroca, y + 47.0f, aTxt);
    gfx_recorte_voltar(cr); }
  max = fmaxf(0.0f, cbRwAltTexto - CB_RW_ALTURA);
  if (max > 0.0f) {
    // Esmaecer do pe enquanto ha texto abaixo; trilho e posicao da rolagem.
    float pos[2] = { 0, 1 };
    unsigned cor[2] = { NV_C_BG_NEUTRAL & NV_C_CORRIDA_C_FFFFFF_00, cbAlfa(NV_C_BG_NEUTRAL, a * anim_clamp((max - cbRwRol) / CB_RW_LH, 0, 1)) };
    float hPos = CB_RW_ALTURA * CB_RW_ALTURA / cbRwAltTexto;
    gfx_degrade((GfxRect){ CB_RW_X, CB_Y(790.0f) + dy, CB_RW_W, 100.0f }, 0, 0, 2, pos, cor);
    gfx_cor((GfxRect){ CB_XD(1736.0f), CB_RW_TOPO + dy, 4.0f, CB_RW_ALTURA }, 2.0f / CB_RW_ALTURA, GFX_TOK_RGB(NV_C_EO_CHIP_ON), GFX_TOK_A(NV_C_EO_CHIP_ON) * a);
    gfx_cor((GfxRect){ CB_XD(1736.0f), CB_RW_TOPO + dy + (CB_RW_ALTURA - hPos) * cbRwRol / max, 4.0f, hPos }, 2.0f / hPos, 1, 1, 1, a);
  }
  // Comandos: Util em foco, a proxima resenha ao lado, as teclas a direita.
  { float x = CB_XE(120.0f), y = CB_Y(944.0f) + dy;
    snprintf(lin, sizeof lin, i18n("Útil   ·   %d"), cbRwCurtidas(i));
    x += cbRwBotao(x, y, "aj_thumbs-up", lin, 0, 1, 1.0f, a) + 12.0f;
    if (nx < n) {
      const char *q = extras_comentario_usuario(nx);
      int nt = extras_comentario_nota(nx);
      if (nt > 0) snprintf(prox, sizeof prox, i18n("Próxima   ·   %s   ·   %d/10"), q ? q : "", nt);
      else snprintf(prox, sizeof prox, i18n("Próxima   ·   %s"), q ? q : "");
      cbRwBotao(x, y, NULL, prox, 1, 0, 1.0f, a);
    }
    { const char *dica = i18n("↑ ↓ rola o texto   ·   ← → outra resenha   ·   Voltar fecha");
      cbTexto(TXT_CB_22M, dica, NV_C_GLASS_FG_62, CB_XD(1800.0f) - cbTextoLarg(TXT_CB_22M, dica), y + 14.5f, a); } }
}
static void cbRwEscrita(float a, float dy) {
  const CatItem *ci = cat_item(idx);
  int pal = trakt_resenha_palavras(cbRwTexto), k, serie = ci && !strcmp(ci->tipo, "series");
  char lin[160];
  float x, y;
  // Titulo.
  snprintf(lin, sizeof lin, "%s   ·   %s", i18n("Resenhas"), ci ? tituloDe(idx) : "");
  cbTexto(TXT_CB_22B, lin, NV_C_GLASS_FG_62, CB_XE(120.0f), 140.0f + dy, a);
  // CB-14c e CF-17c: 52/700 sem aperto (a Display do estilo ja vem apertada).
  txt_tracking(TXT_CB_52B, i18n("Escrever resenha"), GFX_TOK_BYTES(NV_C_GLASS_FG), CB_XE(120.0f), 175.0f + dy, a, 0.9f);
  cbTexto(TXT_CB_22M, i18n("Publica na sua conta do Trakt, em público. Mínimo de 5 palavras."), NV_C_GLASS_FG_62, CB_XE(120.0f), 246.0f + dy, a);
  // No celular (painel 620 x 600, raio 28).
  if (celular_disponivel()) {
    GfxRect p = { CB_XE(120.0f), 330.0f + dy, 620.0f, 600.0f };
    const char *url = celular_url();
    gfx_cor(p, 28.0f / 600.0f, GFX_TOK_RGB(NV_C_GLASS_INFO), GFX_TOK_A(NV_C_GLASS_INFO) * a);
    gfx_anel(p, 28.0f / 600.0f, 1.0f, GFX_TOK_RGB(NV_C_GLASS_HIGHLIGHT), GFX_TOK_A(NV_C_GLASS_HIGHLIGHT) * a);
    cbTexto(TXT_CB_24B, i18n("No celular"), NV_C_GLASS_FG, CB_XE(160.0f), 370.0f + dy, a);
    cbTexto(TXT_CB_22M, i18n("Mais rápido para texto longo"), NV_C_GLASS_FG_62, CB_XE(160.0f), 423.0f + dy, a);
    if (url && url[0]) {
      gfx_cor((GfxRect){ CB_XE(160.0f), 474.0f + dy, 300.0f, 300.0f }, 16.0f / 300.0f, 1, 1, 1, a);
      celb_qr_desenhar_placa(url, CB_XE(174.0f), 488.0f + dy, 272.0f, 0.0f, a);
    } else cbIcone("aj_smartphone", CB_XE(278.0f), 592.0f + dy, 64.0f, NV_C_GLASS_FG_62, a);
    cbTexto(TXT_CB_22M, i18n("1   Aponte a câmera"), NV_C_GLASS_FG_88, CB_XE(488.0f), 568.0f + dy, a);
    cbTexto(TXT_CB_22M, i18n("2   Escreva e dê a nota"), NV_C_GLASS_FG_88, CB_XE(488.0f), 611.0f + dy, a);
    cbTexto(TXT_CB_22M, i18n("3   Envie: aparece aqui"), NV_C_GLASS_FG_88, CB_XE(488.0f), 654.0f + dy, a);
    { float ar, ag, ab; ajustes_acento(&ar, &ag, &ab);
      gfx_cor((GfxRect){ CB_XE(160.0f), 806.0f + dy, 12.0f, 12.0f }, 0.5f, ar, ag, ab, a); }
    cbTexto(TXT_CB_22M, url && url[0] ? i18n("Aguardando o celular…") : i18n("Sem rede para o celular"),
            NV_C_GLASS_FG_62, CB_XE(184.0f), 798.0f + dy, a);
  }
  // Ou na TV: o campo, a contagem, a nota, o spoiler e as acoes.
  x = CB_XE(800.0f); y = 330.0f + dy;
  cbTexto(TXT_CB_24B, i18n("Ou na TV"), NV_C_GLASS_FG, x, y, a);
  { GfxRect c = { x, 387.0f + dy, CB_XD(1800.0f) - x, 200.0f };
    gfx_cor(c, 20.0f / 200.0f, GFX_TOK_RGB(NV_C_BIBLIO_KEY), GFX_TOK_A(NV_C_BIBLIO_KEY) * a);
    gfx_anel(c, 20.0f / 200.0f, 1.5f, GFX_TOK_RGB(NV_C_GLASS_SEG_ON), GFX_TOK_A(NV_C_GLASS_SEG_ON) * a);
    if (cbRwTexto[0]) txt_bloco_corta_bruto(TXT_CB_24R, cbRwTexto, GFX_TOK_BYTES(NV_C_GLASS_FG), x + 28.0f, c.y + 28.0f,
                                            CB_XD(1800.0f) - x - 56.0f, CB_RW_LH, a, 4);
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
    bx += cbRwBotao(bx, by, "aj_keyboard", i18n("Digitar na TV"), 0, foco_vivo(&cbRwAcao, 0, acoes && cbRwAcao == 0), 1.0f, a) + 12.0f;
    bx += cbRwBotao(bx, by, "aj_send", cbRwPublicando ? i18n("Publicando…") : i18n("Publicar"), 0,
                    foco_vivo(&cbRwAcao, 1, acoes && cbRwAcao == 1), pode || (acoes && cbRwAcao == 1) ? 1.0f : 0.45f, a) + 12.0f;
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
    cbRwEscrita(a, dy + (NV_TELA_H - NV_TELA_BASE_H) * 0.5f);   // o formulario fica no meio da tela
  }
}

// ---- Citacoes (CB-15 swaSq; M-09 k2iiqL) ------------------------------------
// A fala em destaque (Wikiquote), quem fala com o retrato do elenco, e Ver a
// cena / Salvar fala. ← → nas acoes; na ponta, outra fala. A fala cresce para
// cima: as acoes ficam no lugar da prancha.
#include "falassalvas.inc"
static int   cbCiFoco, cbCiAcao, cbCiDe = -1;
static float cbCiT = 10.0f;
static CbTroca cbCiTxt = CB_TROCA_PRONTA;
static int cbCiTecla(SDL_Keycode k, int ok) {
  int n = seriefrases_n();
  if (n < 1) return 0;
  if (cbCiFoco >= n) cbCiFoco = n - 1;
  if (k == SDLK_LEFT || k == SDLK_RIGHT) {
    int d = k == SDLK_RIGHT ? 1 : -1;
    int ult = cbCiFoco + 1 < n ? 2 : 1;
    if (cbCiAcao > ult) cbCiAcao = ult;
    if (cbCiAcao + d >= 0 && cbCiAcao + d <= ult) { cbCiAcao += d; return 1; }
    if (d > 0 || cbCiFoco < 1) return 0;
    if (cbTrocaVai(&cbCiTxt)) cbCiDe = cbCiFoco;
    cbCiFoco--; cbCiT = 0.0f;
    return 1;
  }
  if (ok == 2 && cbCiAcao <= 1) {
    const CatItem *item = cat_item(idx);
    const char *texto = seriefrases_texto(cbCiFoco);
    if (!item || !texto || !*texto) return 1;
    if (cbCiAcao == 1) {
      int salvo = falaSalva(item->imdb, texto, 1);
      ilha_avisar("fala", salvo < 0 ? ILHA_ERRO : ILHA_OK, salvo > 0 ? "aj_check" : "aj_bookmark",
        salvo < 0 ? i18n("Não foi possível salvar") : salvo ? i18n("Fala salva") : i18n("Removido dos salvos"), 3000, 0);
    } else if (ehSerie()) {
      ilha_avisar("fala", ILHA_INFO, "aj_info", i18n("Esta fala não indica o episódio"), 3500, 0);
    } else {
      pedReproduzir = 2; pedReproduzirExterno = 0;
    }
    return 1;
  }
  if (ok == 2 && cbCiAcao == 2 && cbCiFoco + 1 < n) {
    if (cbTrocaVai(&cbCiTxt)) cbCiDe = cbCiFoco;
    cbCiFoco++; cbCiT = 0.0f; if (cbCiFoco + 1 >= n) cbCiAcao = 1;
    return 1;
  }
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
// A prancha pede -1,6 na Newsreader de titulo; o arquivo do app e o corte de
// 16 pt, mais largo: com -2,4 a fala quebra no mesmo ponto.
#define CB_CI_TRK (-2.4f)
// ---- Citacoes (CB-15, CF-18) ------------------------------------------------
// A fala cresce para cima, com o pe parado; quem fala e as acoes ficam no lugar.
// A proxima fala mora na ponta direita, como nas Resenhas.
static void cbCiFala(int i, float e0, float e1, float a) {
  const CatItem *ci = cat_item(idx);
  const char *quem = seriefrases_quem(i), *fl[CB_TRK_LIN];
  char buf[1200];
  int filme = !ehSerie(), ator = cbCiAtor(quem), tem = quem && quem[0], nl = 0, k, longa;
  TxtEstilo est;
  float lh = filme ? 56.0f : 69.0f, larg = 760.0f, h, pe = CB_Y(tem ? 789.0f : 877.0f);
  if (a <= 0.002f) return;
  snprintf(buf, sizeof buf, "\xe2\x80\x9c%s\xe2\x80\x9d", seriefrases_texto(i));
  longa = strlen(buf) > 90;
  if (cbCiLatina(buf)) est = longa ? TXT_CB_40S : filme ? TXT_CB_52S : TXT_CB_64S; else est = longa ? TXT_CB_32L : filme ? TXT_CB_52M : TXT_CB_64M;
  if (longa) { lh = est == TXT_CB_40S ? 48.0f : 44.0f; larg = 1000.0f; }
  if (est == TXT_CB_52S || est == TXT_CB_64S) nl = cbTrkQuebra(est, buf, larg, CB_CI_TRK, 3, fl);
  h = nl ? (float)nl * lh : txt_bloco_corta_bruto(est, buf, 255, 255, 255, CB_XE(120.0f), 0.0f, larg, lh, 0.0f, 6);
  for (k = 0; k < nl; k++) txt_tracking(est, fl[k], GFX_TOK_BYTES(NV_C_GLASS_FG), CB_XE(120.0f), pe - h + lh * 0.075f + (float)k * lh + cbTrocaDy(e0), a * e0, CB_CI_TRK);
  if (!nl) txt_bloco_corta_bruto(est, buf, GFX_TOK_BYTES(NV_C_GLASS_FG), CB_XE(120.0f), pe - h + cbTrocaDy(e0), larg, lh, a * e0, 6);
  if (tem) {
    float x = CB_XE(120.0f), y = CB_Y(813.0f) + cbTrocaDy(e1);
    if (ator >= 0 && ci->elenco[ator].foto[0]) { cbRetrato(ci->elenco[ator].foto, (GfxRect){ x, y, 72.0f, 72.0f }, 36.0f, a * e1); x += 88.0f; }
    if (ator >= 0) { cbTexto(TXT_CB_24B, quem, NV_C_GLASS_FG, x, y + 5.0f, a * e1); cbTexto(TXT_CB_24M, ci->elenco[ator].nome, NV_C_GLASS_FG_88, x, y + 38.0f, a * e1); }
    else cbTexto(TXT_CB_24B, quem, NV_C_GLASS_FG, x, y + 19.0f, a * e1);
  }
}
// Marcas de posicao na ponta direita ("— - - 1 de 12"), em `y`.
static void cbMarcasFila(const void *dono, CbTxt *v, int i, int n, float y, float a) {
  char l[32];
  int de = 0, ate = n, k;
  float x;
  snprintf(l, sizeof l, i18n("%d de %d"), i + 1, n);
  cbTextoVivo(v, TXT_CB_19M, l, NV_C_GLASS_FG_66, CB_XD(1800.0f), y, 0.0f, 1, a);
  if (n > 15) { de = i - 7; if (de < 0) de = 0; if (de > n - 15) de = n - 15; ate = de + 15; }
  x = CB_XD(1800.0f) - cbTextoLarg(TXT_CB_19M, l) - 14.0f;
  for (k = ate - 1; k >= de; k--) {
    float f = foco_vivo(dono, k, k == i), w = anim_mistura(10.0f, 32.0f, f);
    x -= w; gfx_cor((GfxRect){ x, y + 10.0f, w, 4.0f }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_FG), anim_mistura(0.32f, 1.0f, f) * a); x -= 6.0f;
  }
}
static void cbCitacoes(float a) {
  static CbTxt v;
  int n = seriefrases_n();
  float x = CB_XE(120.0f);
  if (n < 1) return;
  if (cbCiFoco >= n) cbCiFoco = n - 1;
  cbTrocaT(&cbCiT);
  cbTrocaPasso(&cbCiTxt, cbDt);
  if (cbCiTxt.sai > 0.0f && cbCiDe >= 0 && cbCiDe < n) cbCiFala(cbCiDe, 1, 1, a * cbCiTxt.sai);
  cbCiFala(cbCiFoco, cbTrocaLinha(&cbCiTxt, 0), cbTrocaLinha(&cbCiTxt, 1), a);
  x += bt(x, CB_Y(913.0f), BT_ACAO, "aj_play", i18n("Ver a cena"), NULL, 0, NULL, foco_vivo(&cbCiAcao, 0, cbCiAcao == 0), BT_PAGINA, a) + 12.0f;
  int salva = falaSalva(cat_item(idx)->imdb, seriefrases_texto(cbCiFoco), 0);
  bt(x, CB_Y(913.0f), BT_ACAO, salva ? "aj_check" : "aj_bookmark", salva ? i18n("Salva") : i18n("Salvar fala"), NULL, salva, NULL, foco_vivo(&cbCiAcao, 1, cbCiAcao == 1), BT_PAGINA, a);
  if (n < 2) return;
  cbMarcasFila(&cbCiFoco, &v, cbCiFoco, n, CB_Y(869.0f), a);
  if (cbCiFoco + 1 < n) {
    const char *r = i18n("Próxima");
    btSeta(CB_XD(1800.0f) - btSetaW(r), CB_Y(913.0f), r, foco_vivo(&cbCiAcao, 2, cbCiAcao == 2), a);
  }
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
static int   cbDeFoco = CB_DE_PL_MAX, cbDeNp, cbDePl[CB_DE_PL_MAX], cbDeUlt;
static float cbDePlAfunda;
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
// ↓ leva da ficha (Origem dos dados) a quem fez; ↑ devolve. Fora disso a tecla
// segue para a pagina vizinha.
static int cbDeVertical(int s, SDL_Keycode k) {
  if (s != CB_DET) return 0;
  cbDeMontar();
  if (k == SDLK_DOWN && cbDeFoco >= cbDeNp && cbDeNp > 0) { cbDeFoco = cbDeUlt; return 1; }
  if (k == SDLK_UP && cbDeFoco < cbDeNp) { cbDeFoco = cbDeNp; return 1; }
  cbDeFoco = CB_DE_PL_MAX;
  return 0;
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
// "A FICHA E QUEM FEZ" (CB-16, CB-17, CS-08, CF-19). A ficha em quatro colunas no
// pe; ↓ leva o foco a quem fez, e a fileira de marcas cresce no lugar da ficha,
// que vira duas linhas. `cbDeK` e essa passagem.
static float cbDeK, cbDeKV, cbDeX, cbDeXV;
static float cbDeMarcaW(const char *logo, float hMax, float wMax) {
  GLuint t = logo && logo[0] && !tex_falhou(logo) ? tex_obter_larg(logo, wMax) : 0;
  float ap;
  if (!t) return 0.0f;
  ap = tex_aspecto(logo); if (ap <= 0.0f) ap = 3.0f;
  return fminf(wMax, hMax * ap);
}
// Cartao de marca: 272, 328 com o foco; o que so tem nome fica na medida do nome.
static float cbDeCartaoW(int i, float f) {
  float w = extras_estudio_logo(cbDePl[i])[0] ? 272.0f : anim_clamp(cbTextoLarg(TXT_CB_22B, extras_estudio_nome(cbDePl[i])) + 40.0f, 144.0f, 272.0f);
  return w * (1.0f + 0.206f * f);
}
static void cbDetalhes(float a, float t) {
  CbDeLinha l[CB_DE_MAX];
  int n = cbDeLinhas(l), i, foco;
  float k, aA, aB, x, xb, larg = 0.0f, ot, alvoX = 0.0f;
  char lin[400], tot[64];
  (void)t;
  cbDeMontar();
  foco = cbDeFoco < cbDeNp ? cbDeFoco : -1;
  cbDeK = anim_politica_reduzida ? (foco >= 0) : anim_mola2(&cbDeKV, cbDeK, foco >= 0 ? 1.0f : 0.0f, cbDt, 14.0f);
  k = anim_clamp(cbDeK, 0.0f, 1.0f);
  aA = a * anim_clamp(1.0f - 2.0f * k, 0, 1); aB = a * anim_clamp(2.0f * k - 1.0f, 0, 1);
  cbDeOT += cbDt; ot = anim_clamp(cbDeOT / 0.24f, 0, 1); if (!cbDeOrigem) ot = 1.0f - ot;
  // A ficha: ate duas linhas de quatro.
  if (aA > 0.002f) {
    float y0 = CB_Y(n > 4 ? 722.0f : 806.0f), dy = -24.0f * k;
    cbTexto(TXT_CB_40B, i18n(ehSerie() ? "Ficha da série" : "Ficha do filme"), NV_C_GLASS_FG, CB_XE(120.0f), y0 - 74.0f + dy, aA);
    for (i = 0; i < n && i < 8; i++) {
      float cx = CB_XE(120.0f) + CB_LARG * 0.25f * (float)(i % 4), cy = y0 + 84.0f * (float)(i / 4) + dy, w;
      w = cbTexto(TXT_CB_22M, i18n(l[i].rot), NV_C_GLASS_FG_62, cx, cy, aA);
      if (ot > 0.002f) {
        const Acetinado *m = cbAcet();
        snprintf(lin, sizeof lin, "\xc2\xb7  %s", l[i].fonte);
        txt_desenhar_tom(txt_linha_corta_bruta(TXT_CB_22M, lin, 255, 255, 255, 255, 400.0f - w), cx + w + 12.0f, cy,
                         0.45f + 0.55f * m->cima[0], 0.45f + 0.55f * m->cima[1], 0.45f + 0.55f * m->cima[2], aA * ot);
      }
      txt_desenhar_alpha(txt_linha_corta_bruta(TXT_CB_26B, l[i].val, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, 400.0f), cx, cy + 30.0f, aA);
    }
    cbDeAfunda = anim_rampa(cbDeAfunda, 0.0f, cbDt, 160.0f);
    { const char *r = i18n(cbDeOrigem ? "Ocultar origem" : "Origem dos dados"); static char dono;
      bt(CB_XD(1800.0f) - bt_larg("aj_database", r, NULL, BT_ACAO), CB_Y(914.0f), BT_ACAO, "aj_database", r, NULL, 0, NULL, foco_vivo(&dono, 0, foco < 0), BT_PAGINA, aA); }
  }
  // Quem fez: o resumo da ficha, o nome e o total do que esta em foco.
  if (aB > 0.002f && cbDeUlt < cbDeNp) {
    int e = cbDePl[cbDeUlt], tt = desc_estudio_total(extras_estudio_tmdb(e), extras_estudio_rede(e), ehSerie());
    float dy = 24.0f * (1.0f - k);
    lin[0] = 0;
    for (i = 0; i < n && i < 4; i++) snprintf(lin + strlen(lin), sizeof lin - strlen(lin), "%s%s", i ? "  \xc2\xb7  " : "", l[i].val);
    txt_desenhar_alpha(txt_linha_corta_bruta(TXT_CB_24M, lin, GFX_TOK_BYTES(NV_C_GLASS_FG_88), 255, 1300.0f), CB_XE(120.0f), CB_Y(622.0f) + dy, aB * GFX_TOK_A(NV_C_GLASS_FG_88));
    lin[0] = 0;
    for (i = 4; i < n && i < 8; i++) snprintf(lin + strlen(lin), sizeof lin - strlen(lin), "%s%s", i > 4 ? "  \xc2\xb7  " : "", l[i].val);
    txt_desenhar_alpha(txt_linha_corta_bruta(TXT_CB_24M, lin, GFX_TOK_BYTES(NV_C_GLASS_FG_62), 255, 1300.0f), CB_XE(120.0f), CB_Y(658.0f) + dy, aB * GFX_TOK_A(NV_C_GLASS_FG_62));
    cbTexto(TXT_CB_40B, i18n("Quem fez"), NV_C_GLASS_FG, CB_XE(120.0f), CB_Y(726.0f) + dy, aB);
    tot[0] = 0; if (tt > 0) snprintf(tot, sizeof tot, i18n(tt == 1 ? "%d título" : "%d títulos"), tt);
    snprintf(lin, sizeof lin, "%s  \xc2\xb7  %s%s%s", extras_estudio_nome(e), i18n(extras_estudio_rede(e) ? "canal" : "produtora"), tot[0] ? "  \xc2\xb7  " : "", tot);
    { static CbTxt v; cbTextoVivo(&v, TXT_CB_24M, lin, NV_C_GLASS_FG_88, CB_XE(120.0f), CB_Y(778.0f) + dy, 1100.0f, 0, aB); }
    if (tt > 0) { char b[64]; snprintf(b, sizeof b, i18n("Ver %d títulos"), tt); bt(CB_XD(1800.0f) - bt_larg("aj_layout-grid", b, NULL, BT_ACAO), CB_Y(732.0f) + dy, BT_ACAO, "aj_layout-grid", b, NULL, 0, NULL, 0.0f, BT_PAGINA, aB); }
  }
  // As marcas: em linha na ficha, em cartoes de vidro com o foco.
  cbDePlAfunda = anim_rampa(cbDePlAfunda, 0.0f, cbDt, 160.0f);
  x = CB_XE(120.0f); xb = CB_XE(120.0f);
  { static char dono;
    for (i = 0; i < cbDeNp; i++) { float f = foco_vivo(&dono, i, i == foco), w = cbDeCartaoW(i, f);
      if (i == foco) alvoX = fmaxf(0.0f, xb + w - CB_XD(1700.0f)); xb += w + 24.0f; }
    larg = xb;
    if (foco < 0 || larg < CB_XD(1824.0f)) alvoX = 0.0f;
    cbDeX = anim_politica_reduzida ? alvoX : anim_mola2(&cbDeXV, cbDeX, alvoX, cbDt, NV_MOTION_GLIDE_W);
    xb = CB_XE(120.0f) - cbDeX;
    for (i = 0; i < cbDeNp; i++) {
      int e = cbDePl[i];
      const char *lg = extras_estudio_logo(e), *nm = extras_estudio_nome(e);
      float f = foco_vivo(&dono, i, i == foco), wB = cbDeCartaoW(i, f), hB = anim_mistura(152.0f, 176.0f, f);
      float hA = cbDeLogoH(lg, extras_estudio_rede(e)) * 0.86f, wA = cbDeMarcaW(lg, hA, 178.0f), wR, lw, lh, s = 1.0f - 0.04f * cbDePlAfunda * f;
      GfxRect B = { xb, CB_Y(996.0f) - hB - (hB > 152.0f ? 0.0f : 12.0f), wB, hB }, r;
      float cabe, ar;
      B.y = CB_Y(832.0f) - 12.0f * f;
      if (wA <= 0.0f) wA = fminf(cbTextoLarg(TXT_CB_22B, nm), 260.0f);
      wR = wA + (i == 0 ? 48.0f : 0.0f);
      cabe = x + wR < CB_XD(1440.0f) - (float)NV_SP_ITEMS ? 1.0f : 0.0f;   // na ficha, so as que cabem antes do botao
      r = (GfxRect){ anim_mistura(x, B.x, k), anim_mistura(CB_Y(900.0f), B.y, k), anim_mistura(wR, B.w, k), anim_mistura(84.0f, B.h, k) };
      ar = a * anim_mistura(cabe, 1.0f, k);
      if (r.x < NV_TELA_W && r.x + r.w > 0 && ar > 0.002f) {
        float pl = anim_mistura(i == 0 ? 0.11f : 0.0f, 0.08f - 0.02f * f, k);
        static const float LOUSA[3] = { 0.12f, 0.125f, 0.14f };   // atras da marca em foco
        BtAntes ant;
        (void)s; (void)foco_vivo(&dono, i, i == foco); ant = bt_ergue(r, 24.0f, f, 1.0f, ar * k);
        if (f > 0.004f) gfx_cor(r, 24.0f / r.h, LOUSA[0], LOUSA[1], LOUSA[2], f * k * ar);
        if (pl > 0.002f) gfx_cor(r, 24.0f / r.h, 1, 1, 1, pl * ar);
        lh = anim_mistura(hA, fminf(cbDeLogoH(lg, 0) * 1.35f * (1.0f + 0.2f * f), r.h - 40.0f), k); lw = cbDeMarcaW(lg, lh, anim_mistura(178.0f, 198.0f * (1.0f + 0.2f * f), k));
        if (lw > 0.0f) cbDeMarca(lg, r.x + (r.w - lw) * 0.5f, r.y + (r.h - lh) * 0.5f, lh, lw + 0.5f, ar);
        else { TxtLinha tl = txt_linha_corta_bruta(TXT_CB_22B, nm, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, fmaxf(r.w - 24.0f * k, 60.0f)); txt_desenhar_alpha(tl, r.x + (r.w - (float)tl.w) * 0.5f, r.y + (r.h - 27.0f) * 0.5f, ar); }
        bt_fio(r, 24.0f, f, ar * k);
        bt_fim(ant);
      }
      x += wR + 38.0f; xb += wB + 24.0f;
    } }
}

#include "vinil.h"
#include "amigostitulo.h"
#include "equipe.h"
#include "cinemablista.inc"

static void cbZerarSecoes(void) {
  cbFo = 0; cbFoE = cbFoEV = 0.0f; cbEpSobe = cbEpSobeV = cbEpSobeDe = 0.0f;
  if (cbRwAberta()) cbRwFechar();
  cbRwSaindo = 0; cbRwE = 0.0f; memset(cbRwCurtiu, 0, sizeof cbRwCurtiu); cbRwCurtindo = -1;
  cbEpCol = -1; cbEpTxtDe = -1; cbEpTxt = (CbTroca)CB_TROCA_PRONTA; cbEpSinA = 0.0f; cbEpSinAbs = -1;
  cbReaFoco = -1; memset(cbReaW, 0, sizeof cbReaW); memset(cbReaRot, 0, sizeof cbReaRot);
  cbElFoco = 0; cbElPos = cbElPosV = 0.0f; cbElDe = -1; cbElTxt = (CbTroca)CB_TROCA_PRONTA;
  cbTrFechar();
  cbMuFoco = 1; cbMuFaixa = 0; cbMuTentou = 0;
  cbReFoco = cbReAcao = 0; cbReDe = -1; cbReT = 10.0f; cbReTxt = (CbTroca)CB_TROCA_PRONTA; cbReX = cbReXV = 0.0f;
  cbCiFoco = cbCiAcao = 0; cbCiDe = -1; cbCiT = 10.0f; cbCiTxt = (CbTroca)CB_TROCA_PRONTA;
  cbDeOrigem = 0; cbDeOT = 10.0f; cbDeAfunda = 0.0f;
  cbDeFoco = CB_DE_PL_MAX; cbDeUlt = 0; cbDePlAfunda = 0.0f; cbDeK = cbDeKV = cbDeX = cbDeXV = 0.0f;
  memset(cbPeY, 0, sizeof cbPeY);
  cbAcZ = 0; cbRelFoco = 0; cbRelDe = -1; cbRelPos = cbRelPosV = 0.0f; cbColFoco = 0; cbColDe = -1; cbColPos = cbColPosV = 0.0f;
  cbPrFoco = -1; cbPrRegua = cbPrReguaV = 0.0f; cbMuTempSel = -1; cbFoAba = cbFoCur = cbFoQr = 0; cbGd.vivo = 0; cbGd.a = 0.0f; cbGd.url[0] = cbGd.ant[0] = 0;
  cbTrFoco = 0; cbTrTxtDe = -1; cbTrTxt = (CbTroca)CB_TROCA_PRONTA; cbTrPos = cbTrPosV = 0.0f; cbTrTempo = 0.0f; cbTrTentou = 0; cbTrFade = 0.0f; cbTrVolta = 1.0f;
}
// Dono, 20/12/2026: as pranchas novas (CB-06, CB-16, CF-04, CF-19) poem o
// bloco no alto; a descida ate CB_PE_Y de 17/12 saiu. cbPeY segue medido.
#include "corrida.inc"

static float cbDescer(int s) { (void)s; return 0.0f; }
static void cbConteudo(int s, float a, float t) {
  if (cbCorConteudo(s, a, t)) return;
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
    case CB_REL: cbRelSecao(a); break;
    default: break;
  }
}
// Devolve 1 quando a secao usou a tecla. `ok`: 1 desceu, 2 subiu.
static int cbTeclaSecao(int s, SDL_Keycode k, int ok) {
  if (ajustes_pagina_corrida()) { int r = cbCorTecla(s, k, ok); if (r >= 0) return r; }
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
    case CB_REL: return cbRelTecla(k, ok);
    case CB_PROG: return cbPrTecla(k, ok);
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
  veuPasso(&cbMov, nivel ? 1.0f : 0.0f, dt, 16, 0, anim_politica_reduzida);
  cbVis=cbMov.p;
  if (fabsf(cbVis - (nivel ? 1.0f : 0.0f)) < 0.004f) cbVis = nivel ? 1.0f : 0.0f;
  if (nivel) cbRev = 1.0f; else cbRev = cbRampa(cbRev, 1.0f, dt, CB_REV_MS);
  if (cbVis <= 0.002f && cbRev >= 1.0f) { cbVeuSec = -2; cbArteEntra = 1; return -1; }
  s = cbSecao();
  if (s < 0 && cbDe >= 0 && cbDe <= cbN) s = cbLista[cbDe];   // voltando ao hero
  return s;
}
// A arte nitida das Citacoes: surge sobre o fundo borrado, sem a cortina da Vitrine.
static void cbCorCitArte(float a) {
  const GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  const float ph[3] = { 0.0f, 0.34f, 0.72f }, pv[2] = { 0.5f, 1.0f };
  const unsigned ch[3] = { NV_C_CORRIDA_C_08090B_00 | (unsigned)(235 * a), NV_C_CORRIDA_C_08090B_00 | (unsigned)(160 * a), NV_C_CORRIDA_C_08090B_00 };
  const unsigned cv[2] = { NV_C_CORRIDA_C_08090B_00, NV_C_CORRIDA_C_08090B_00 | (unsigned)(200 * a) };
  const char *u = cbArteUrl(CB_CIT);
  GLuint t = u && u[0] ? tex_obter_hero(u) : 0;
  if (!t) return;
  cbArteFundo(t, tex_aspecto(u), 1.0f, a);
  gfx_degrade(tela, 0.0f, 1, 3, ph, ch);
  gfx_degrade(tela, 0.0f, 0, 2, pv, cv);
}
static void cbDesenhar(int s) {
  if (s < 0) return;
  float a = cbVis, dt = cbDt, dx = 0.0f;
  int sai;
  cbCenaT += dt;
  if (s == CB_TRAIL && cbSecao() == CB_TRAIL) cbTrPasso();
  else if (cbTrDono && !trailer_cheia()) cbTrFechar();
  if (cbCorComposta(s) || (ajustes_pagina_corrida() && s == CB_CIT)) {
    static float q;
    q = cbRampa(q, s == CB_CIT ? 1.0f : 0.0f, dt, 420.0f);
    cbCorFundo(a);
    if (q > 0.002f) cbCorCitArte(a * anim_suave(q));
  } else cbFundo(s, a, dt);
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
      cbSaindoConteudo = 1;
      cbConteudo(cbLista[cbDe], a * (anim_politica_reduzida ? cbMeia(cbSaida) : anim_suave(cbSaida)), cbRelogioSaida);
      cbSaindoConteudo = 0;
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
    cbConteudo(s, a * cbMeia(cbChegaA), cbRelogio);
    if (dx != 0.0f || dy != 0.0f) gfx_sem_transformar();
    gfx_cascata(0, 0, 0, 1);
  }
  cbGrandeDesenhar(a);
  if (s == CB_TRAIL) cbTrLinha(a);
  if (s == CB_EPI) cbEpLadoLinha(a);
  // Leitura e escrita da resenha (CB-14b, CB-14c) por cima da secao.
  if ((s == CB_RESEN && cbSecao() == CB_RESEN) || (cbCorComposta(s) && (s == CB_AVAL || s == CB_MUSICA) && cbSecao() == s)) { cbRwPasso(dt); cbRwDesenhar(a); }
  else if (cbRwCurtindo >= 0) cbRwPasso(dt);
  else if (cbRwAberta() || cbRwSaindo) { cbRwFechar(); cbRwSaindo = 0; cbRwE = 0.0f; }
  cbFoDesenhar(s, a);
  cbLsSai = cbRampa(cbLsSai, colListaAberta ? 1.0f : 0.0f, dt, (float)NV_MOTION_EXIT_MS);
  { float sai = colListaAberta ? cbLsSai : fminf(cbLsSai, colListaEntrada);
    cbLogo(a * (1.0f - sai));   // a leitura e a escrita mantem o logo (A8Tl2, ogBNu)
    if (!ajustes_pagina_corrida())   // a pagina corrida nao tem o trilho de secoes (prancha)
      cbMenu(a * cbFoVis() * (1.0f - fmaxf(sai, anim_clamp(cbRwE, 0, 1))), dt); }
}

// ---- teclas -----------------------------------------------------------------
static void cbIrPara(int pos) {
  if (pos == cbAt) return;
  int emLista = cbFo && cbFo != CB_FO_MUSICA;
  cbVoltaSecPendente = -2;
  cbTrFechar();
  cbFo = 0; cbAcZ = 0; cbPrFoco = -1; cbDeFoco = CB_DE_PL_MAX;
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
    if (emLista) { cbSaida = 0.0f; cbSaindoConteudo = 0; }   // os cartoes ja estavam guardados: nada deles volta
    cbChegaA = cbChegaDy = 0.0f; cbRelogio = 0.0f;
    cbChegaT = cbDe > 0 && !anim_politica_reduzida ? -CB_CHEGA_ESPERA : 0.0f;
  }
  cbDir = pos > cbAt ? 1 : -1;
  cbAt = pos;
  cbCorEntrar(cbSecao(), cbDir);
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
  if (!ajustes_pagina_corrida() && cbModo() && cbFoTem(cbSecao())) cbFoAbrir(cbSecao());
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
  cbAcZ = 0;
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
  if (e->type == SDL_KEYDOWN) {
    if (k == SDLK_LEFT || k == SDLK_RIGHT) bt_seta(k == SDLK_LEFT ? -1 : 1);
    else if (k == SDLK_UP || k == SDLK_DOWN) bt_seta_v(k == SDLK_UP ? -1 : 1);
    else if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && !e->key.repeat) bt_ok();
  }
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
  if (s == CB_EPI && (k == SDLK_RETURN || k == SDLK_KP_ENTER)) { if (epVisiveis() < 1) return 1; cbEpSincronizar(); return 0; }
  if (e->type == SDL_KEYUP) {
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER) cbTeclaSecao(s, k, 2);
    return 1;
  }
  cbUltTecla = SDL_GetTicks();
  if (cbVoltar(k, e)) { cbVoltarHero(); return 1; }
  if ((k == SDLK_UP || k == SDLK_DOWN) &&
      (ajustes_pagina_corrida() ? cbCorVertical(s, k) : (cbAcVertical(s, k) || cbDeVertical(s, k)))) return 1;
  // Episodios com mais de uma temporada: Cima para primeiro na linha das
  // temporadas; outro Cima segue para a secao anterior. Baixo volta a tira.
  if (s == CB_EPI && (k == SDLK_UP || k == SDLK_DOWN)) {
    const CatItem *ci = cat_item(idx);
    if (cbEpNaTemp) { cbEpLinhaUlt = cbEpNaTemp; cbEpTempAplicar(); cbEpNaTemp = 0; if (k == SDLK_DOWN) return 1; }
    else if (k == SDLK_UP) {   // volta para onde a pessoa estava nesta linha; da primeira vez, "Ver todos"
      // Pagina corrida: a linha do alto sao as temporadas; "Ver todos" fica a esquerda delas.
      cbEpNaTemp = ci && ci->nTemporadas > 1 && (cbEpLinhaUlt == 1 || ajustes_pagina_corrida()) ? 1 : 2;
      cbEpTempAlvo = temporada; return 1; }
  }
  if (k == SDLK_UP) {
    if (cbAt <= 1) cbVoltarHero(); else cbIrPara(cbAt - 1);
    return 1;
  }
  if (k == SDLK_DOWN) {
    if (cbAt < cbN) cbIrPara(cbAt + 1);
    else anim_borda_bater(&cbBorda, 0.0f), cbBorda.alvo = 0.0f;   // a ultima e o limite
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
