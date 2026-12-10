// Regressao da trilha de temporadas da rolagem unica (TV):
//  F1: o seletor nao some quando a temporada focada nao tem episodios;
//  F3: a nota de reserva casa pelo numero do episodio, nao pela posicao;
//  F4: temporadas fora da primeira tela ganham alvo de ponteiro quando focadas.
#define extras_n_temporadas xtNTempFixture
#define extras_temporada_numero xtTempNumFixture
#define extras_n_eps xtNEpsFixture
#define extras_ep_numero xtEpNumFixture
#define extras_ep_nota xtEpNotaFixture
#define mus_estado musEstadoFixture
#define mus_faixas musFaixasFixture
#define mus_pedir musPedirFixture
#define musicaui_abrir musAbrirFixture
#define musicaui_previa_faixa musPreviaFaixaFixture
#define ajustes_nota_episodio ajustesNotaEpFixture
#define badge_imdb badgeImdbFixture
#ifdef NV_TESTE_SEM_CORRECAO
// Estado anterior a correcao: a trilha nao tinha deslocamento nenhum — a pilula
// focada fora da primeira tela ficava sem desenho e sem alvo.
static float rolagemTempDesl;
static float rolagemTempDeslPara(float x0, float x1, float dest) {
  (void)x0; (void)x1; return dest;
}
#define ROL_TEMP_DIR ((float)NV_TELA_W - 210)
#endif
#include "../src/detail.c"

// Preferencia de nota de episodio controlada pelos testes: um global por fonte.
static int notaEpImdb = 1, notaEpTmdb = 1;
int ajustesNotaEpFixture(int fonte) {
  if (fonte == EX_IMDB) return notaEpImdb;
  if (fonte == EX_TMDB) return notaEpTmdb;
  return 0;
}

// No estado ANTERIOR a correcao nao existe notaEpVisivel: o stub reproduz a
// leitura crua que o grafico fazia (imdb direto, sem preferencia), para o
// antes/depois medir o que cada versao desenha.
#ifdef NV_TESTE_SEM_F8B
static int notaEpVisivel(const CatEp *ep) {
  if (!ep) return 0;
  return ep->notaImdb > 0 ? ep->notaImdb : ep->nota;
}
#endif

// Captura do que e desenhado: a pilula IMDb nao pode aparecer quando a
// preferencia desligou a fonte — a fixture registra cada chamada de desenho.
static int badgeImdbChamadas = 0, badgeImdbUltimaNota = 0;
float badgeImdbFixture(float x, float y, int nota, int escuro, float a) {
  (void)x; (void)y; (void)escuro; (void)a;
  badgeImdbChamadas++;
  badgeImdbUltimaNota = nota;
  return 0;
}
#include <assert.h>
#include "dados.h"

// Trilhas: album pronto com 3 faixas, todas com previa tocavel por padrao.
static int musPreviaRet = 1, musAberto = 0, musPreviaTocada = 0;
MusEstado musEstadoFixture(const char *imdb, int temp, MusAlbum *out) {
  (void)imdb; (void)temp;
  if (out) {
    memset(out, 0, sizeof *out);
    snprintf(out->titulo, sizeof out->titulo, "Album Fixture");
    out->n = 3;
    for (int i = 0; i < 3; i++) {
      snprintf(out->faixa[i].titulo, sizeof out->faixa[i].titulo, "Faixa %d", i + 1);
      snprintf(out->faixa[i].previa, sizeof out->faixa[i].previa, "https://previa/%d.mp3", i);
    }
  }
  return MUS_PRONTO;
}
int musFaixasFixture(const char *imdb, int temp) { (void)imdb; (void)temp; return 3; }
void musPedirFixture(const char *imdb, const char *titulo, int ano, int temp) {
  (void)imdb; (void)titulo; (void)ano; (void)temp;
}
void musAbrirFixture(const MusAlbum *a, const char *imdb, const char *titulo, int ano, int temp) {
  (void)a; (void)imdb; (void)titulo; (void)ano; (void)temp;
  musAberto++;
}
int musPreviaFaixaFixture(const MusAlbum *a, const char *imdb, int temp, int faixa) {
  (void)a; (void)imdb; (void)temp; (void)faixa;
  musPreviaTocada++;
  return musPreviaRet;
}

// Extras: uma temporada 1 com episodios na ordem [2,1], notas E2=90, E1=70.
static int xtAtivo;
int xtNTempFixture(void) { return xtAtivo ? 1 : 0; }
int xtTempNumFixture(int t) { (void)t; return 1; }
int xtNEpsFixture(int t) { (void)t; return xtAtivo ? 2 : 0; }
int xtEpNumFixture(int t, int k) { (void)t; return k == 0 ? 2 : 1; }
int xtEpNotaFixture(int t, int k) { (void)t; return k == 0 ? 90 : 70; }

static CatItem serie;
static void serieCom(int nTemp) {
  memset(&serie, 0, sizeof serie);
  snprintf(serie.tipo, sizeof serie.tipo, "series");
  snprintf(serie.imdb, sizeof serie.imdb, "tt9000011");
  serie.nTemporadas = nTemp;
  for (int i = 0; i < nTemp; i++) serie.temporadas[i] = i + 1;
  cat_definir_tudo(&serie, 1, NULL, 0);
  idx = 0;
}

int main(void) {
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  dados_iniciar("deploy/app/art");
  ajustes_iniciar();
  ajustes_dir(dados_dir());
  int falhas = 0;

  if (!heroSpecAtivo()) {
    printf("SKIP: heroSpecAtivo inativo neste harness\n");
    return 2;
  }

  // ---- F1: temporada focada vazia nao esconde o seletor ----
  serieCom(2);
  CatEp eps[2] = {{0}};
  eps[0].temporada = 1; eps[0].episodio = 1;
  eps[1].temporada = 1; eps[1].episodio = 2;
  cat_definir_episodios(0, eps, 2);
  temporada = 1;  // segunda temporada: sem episodios listados
  int f1 = secaoN(SEC_TEMPORADAS) > 0;
  printf("%s: F1 seletor presente com a temporada focada vazia (secaoN=%d)\n",
         f1 ? "PASS" : "FAIL", secaoN(SEC_TEMPORADAS));
  falhas += !f1;

  // ---- F3: nota de reserva pelo numero do episodio ----
  temporada = 0;
  xtAtivo = 1;
  // catalogo E1,E2 sem notas; extras na ordem [E2,E1] com E2=90, E1=70
  int r0 = rolagemNota(0), r1 = rolagemNota(1);
  int f3 = r0 == 70 && r1 == 90;
  printf("%s: F3 reserva pela ordem do episodio (E1=%d esperado 70, E2=%d esperado 90)\n",
         f3 ? "PASS" : "FAIL", r0, r1);
  falhas += !f3;
  xtAtivo = 0;

  // ---- F4 logica pura do deslocamento ----
  int f4p = 1;
  // conteudo estreito nunca desloca
  if (rolagemTempDeslPara(ROL_X, 400, 0) != 0) f4p = 0;
  // pilula distante: destino deixa a borda direita no limite da faixa
  if (fabsf(rolagemTempDeslPara(2120, 2280, 0) - (2280 - ROL_TEMP_DIR)) > .01f) f4p = 0;
  // voltar a primeira pilula zera o deslocamento
  if (rolagemTempDeslPara(ROL_X, 300, 500) != 0) f4p = 0;
  printf("%s: F4 rolagemTempDeslPara geometria da faixa\n", f4p ? "PASS" : "FAIL");
  falhas += !f4p;

  // ---- F4 integracao: a pilula focada termina dentro da faixa visivel ----
  serieCom(CAT_TEMP_MAX);
  cat_definir_episodios(0, eps, 2);
  temporada = CAT_TEMP_MAX - 1;
  nivel = 1;
  foco.fileira = SEC_TEMPORADAS;
  foco.coluna = colTemp(CAT_TEMP_MAX - 1);
  rolagemTempDesl = 0;
  for (int passo = 0; passo < 200; passo++) rolagemTemporadas(0, 1.0f);
  // mede as mesmas pilulas que o desenho constroi e confere a geometria
  const TgDados *dg = tgraf_dados(idx);
  TxtEstilo estilo = ROL_TXT(BODY_L_STRONG);
  float x = ROL_X, x0 = 0, x1 = 0;
  for (int c = 0; c < CAT_TEMP_MAX; c++) {
    char s[96];
    int numero = temporadaEm(c), k = tgraf_coluna(dg, numero);
    snprintf(s, sizeof s, i18n("Temporada %d"), numero);
    size_t len = strlen(s);
    if (k >= 0 && dg->sabe) snprintf(s+len, sizeof s-len, " · %d/%d", dg->t[k].vistos, dg->t[k].total);
    TxtLinha l = txt_linha_bruta(estilo, s, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    float w = l.w + NV_SP_BLOCKS;
    if (c == CAT_TEMP_MAX - 1) { x0 = x; x1 = x + w; }
    x += w + NV_SP_ICON_LABEL;
  }
  // prova geometrica do antes: sem deslocamento a pilula 29 passa da faixa
  int antesQuebrado = x1 > ROL_TEMP_DIR;
  float sx0 = x0 - rolagemTempDesl, sx1 = x1 - rolagemTempDesl;
  int dentro = sx0 >= ROL_X - .5f && sx1 <= ROL_TEMP_DIR + .5f;
  int f4i = antesQuebrado && dentro;
  printf("%s: F4 pilula focada visivel (antes: fim %.0f > faixa %.0f; depois: [%.0f,%.0f] dentro de [%.0f,%.0f], desl %.0f)\n",
         f4i ? "PASS" : "FAIL", x1, ROL_TEMP_DIR, sx0, sx1, ROL_X, ROL_TEMP_DIR, rolagemTempDesl);
  falhas += !f4i;

  // ---- F5: sem episodio elegivel o botao de avaliar existe e mira a serie ----
  {
    serieCom(1);
    cat_definir_episodios(0, NULL, 0);   // serie sem episodio nenhum
    int v[8], k = heroSpecLinha(v), temNota = 0;
    for (int i = 0; i < k; i++) if (v[i] == ACAO_NOTA) temNota = 1;
    HeroAlvo alvo = {0};
    alvo.tem = 1; alvo.temEp = 0;
    snprintf(alvo.imdb, sizeof alvo.imdb, "%s", serie.imdb);
    snprintf(alvo.tipo, sizeof alvo.tipo, "%s", serie.tipo);
    dethero_nota_fechar();
    aberto = 1; saindo = 0;
    heroSpecAgir(ACAO_NOTA, &alvo);
    int f5 = temNota && dethero_nota_aberta() && !heroSpecNotaTemEp;
    printf("%s: F5 sem episodio o Avaliar existe e abre a nota da serie (botao=%d ilha=%d alvoSerie=%d)\n",
           f5 ? "PASS" : "FAIL", temNota, dethero_nota_aberta(), !heroSpecNotaTemEp);
    falhas += !f5;
    dethero_nota_fechar();
  }

  // ---- movimento reduzido: a trilha salta sem deslizar ----
  {
    serieCom(CAT_TEMP_MAX);
    cat_definir_episodios(0, eps, 2);
    temporada = CAT_TEMP_MAX - 1;
    nivel = 1;
    foco.fileira = SEC_TEMPORADAS;
    foco.coluna = colTemp(CAT_TEMP_MAX - 1);
    anim_politica_reduzida = 1;
    rolagemTempDesl = 0;
    rolagemTemporadas(0, 1.0f);
    float aposUmQuadro = rolagemTempDesl;
    // destino deterministico: uma passada basta para chegar
    float destino = rolagemTempDeslPara(0, 0, 0); (void)destino;
    anim_politica_reduzida = 0;
    rolagemTempDesl = 0;
    rolagemTemporadas(0, 1.0f);
    float deslizando = rolagemTempDesl;
    int mr = aposUmQuadro > 0 && deslizando < aposUmQuadro;
    printf("%s: movimento reduzido salta no primeiro quadro (reduzido=%.0f normal=%.0f)\n",
           mr ? "PASS" : "FAIL", aposUmQuadro, deslizando);
    falhas += !mr;
    rolagemTempDesl = 0;
  }

  // ---- F2 exercitado como acao: OK curto toca previa, OK longo abre o album ----
  {
    serieCom(1);
    cat_definir_episodios(0, eps, 2);
    temporada = 0;
    aberto = 1; saindo = 0; nivel = 1;
    foco.fileira = SEC_MUSICAS; foco.coluna = 0;
    carro = 0;  // heroSpecAtivo: o caminho corrigido e o do hero
    musAberto = 0; musPreviaTocada = 0; musPreviaRet = 1;

    // OK curto: previa toca, album NAO abre
    SDL_Event kd = {0}, ku = {0};
    kd.type = SDL_KEYDOWN; kd.key.keysym.sym = SDLK_RETURN;
    ku.type = SDL_KEYUP; ku.key.keysym.sym = SDLK_RETURN;
    detail_evento(&kd); detail_evento(&ku);
    int curtoTocaPrevia = musPreviaTocada == 1 && musAberto == 0;

    // OK longo: album abre MESMO com a previa tocavel
    detail_evento(&kd);
    okDesceEm = SDL_GetTicks() - NV_HOLD_MS - 2;
    detail_evento(&ku);
    int longoAbreAlbum = musAberto == 1;

    // e com a faixa SEM previa, o OK curto cai no album (desenho original)
    musAberto = 0; musPreviaTocada = 0; musPreviaRet = 0;
    detail_evento(&kd); detail_evento(&ku);
    int curtoSemPreviaAbre = musAberto == 1;

    int f2 = curtoTocaPrevia && longoAbreAlbum && curtoSemPreviaAbre;
    printf("%s: F2 OK longo abre album (curto/previa=%d longo/album=%d curto-sem-previa/album=%d)\n",
           f2 ? "PASS" : "FAIL", curtoTocaPrevia, longoAbreAlbum, curtoSemPreviaAbre);
    falhas += !f2;
    musPreviaRet = 1;
  }

  // ---- F8 exercitado: preferencias de nota de episodio ----
  {
    serieCom(1);
    CatEp ep8[1] = {{0}};
    ep8[0].temporada = 1; ep8[0].episodio = 1;
    ep8[0].notaImdb = 75; ep8[0].nota = 65;
    cat_definir_episodios(0, ep8, 1);
    temporada = 0; xtAtivo = 0;

    notaEpImdb = 1; notaEpTmdb = 1;
    int ambos = rolagemNota(0);            // imdb prioritario
    notaEpImdb = 0;
    int soTmdb = rolagemNota(0);           // cai na nota tmdb
    int temLigado = rolagemTemNotasEp();
    notaEpTmdb = 0;
    int nenhum = rolagemNota(0);           // preferencia "nenhuma": sem nota
    int temDesligado = rolagemTemNotasEp();
    // reserva nao vaza nota com a preferencia desligada nas duas fontes
    xtAtivo = 1;
    int reservaFechada = rolagemNota(0) == 0 && !rolagemTemNotasEp();
    xtAtivo = 0;
    notaEpImdb = 1; notaEpTmdb = 1;

    int f8 = ambos == 75 && soTmdb == 65 && temLigado && nenhum == 0 &&
             !temDesligado && reservaFechada;
    printf("%s: F8 preferencias de nota de episodio (ambos=%d soTmdb=%d nenhum=%d temOff=%d reservaFechada=%d)\n",
           f8 ? "PASS" : "FAIL", ambos, soTmdb, nenhum, temDesligado, reservaFechada);
    falhas += !f8;
  }

  // ---- R1: rotas de spoiler e lembrete por eventos de controle ----
  {
    serieCom(2);
    cat_definir_episodios(0, eps, 2);
    temporada = 0; aberto = 1; saindo = 0; carro = 0;
    agenda_iniciar();
    agenda_definir_hoje("2026-10-22");
    agenda_registrar("tt9000011", "Fixture", NULL, "Returning Series", 2, 1,
                     "Premiere", "2027-01-01", "");

    // R1a: a fileira de temporadas alcanca a coluna trailing (lembrete/spoiler)?
    nivel = 1; foco.fileira = SEC_TEMPORADAS; foco.coluna = 0;
    sincronizarColunas();
    SDL_Event kr = {0}; kr.type = SDL_KEYDOWN; kr.key.keysym.sym = SDLK_RIGHT;
    SDL_Event ku = {0}; ku.type = SDL_KEYUP; ku.key.keysym.sym = SDLK_RIGHT;
    for (int i = 0; i < 12; i++) { detail_evento(&kr); detail_evento(&ku); }
    int colTrailing = colTemp(nTemporadasReais());
    int trailingAlcancavel = foco.coluna >= colTrailing;

    // se alcancavel, o OK nela alterna o lembrete (temporadaLembrete) —
    // exercitado como acao, nao inspecionado
    int lembreteAntes = agenda_lembrete("tt9000011");
    int lembreteTrocou = 0;
    if (trailingAlcancavel) {
      SDL_Event kd2 = {0}; kd2.type = SDL_KEYDOWN; kd2.key.keysym.sym = SDLK_RETURN;
      SDL_Event ku2 = {0}; ku2.type = SDL_KEYUP; ku2.key.keysym.sym = SDLK_RETURN;
      detail_evento(&kd2); detail_evento(&ku2);
      lembreteTrocou = agenda_lembrete("tt9000011") != lembreteAntes;
    }

    // R1b: o lembrete tem rota pelo More mesmo assim?
    nivel = 0; botao = 0; saindo = 0;
    SDL_Event kd = {0}; kd.type = SDL_KEYDOWN; kd.key.keysym.sym = SDLK_RIGHT;
    SDL_Event kb = {0}; kb.type = SDL_KEYUP; kb.key.keysym.sym = SDLK_RIGHT;
    for (int i = 0; i < 8 && acaoEm(botao) != ACAO_MAIS; i++) { detail_evento(&kd); detail_evento(&kb); }
    int chegouMais = acaoEm(botao) == ACAO_MAIS;
    kd.key.keysym.sym = SDLK_RETURN; kb.key.keysym.sym = SDLK_RETURN;
    detail_evento(&kd); detail_evento(&kb);
    int maisAbriu = chegouMais && detmais_aberto();
    for (int fr = 0; fr < 240; fr++) detmais_avancar(1.f/60);  // assenta a mola da ilha
    int temLembrarNoMore = 0, lembreteViaMore = 0;
    if (maisAbriu) {
      int guard = 0;
      while (detmais_acao(detmais_foco()) != DMAIS_LEMBRAR && guard++ < 40) {
        SDL_Event kdn = {0}; kdn.type = SDL_KEYDOWN; kdn.key.keysym.sym = SDLK_DOWN;
        SDL_Event kun = {0}; kun.type = SDL_KEYUP; kun.key.keysym.sym = SDLK_DOWN;
        detail_evento(&kdn); detail_evento(&kun);
      }
      temLembrarNoMore = detmais_acao(detmais_foco()) == DMAIS_LEMBRAR;
      printf("SONDA-MORE n=%d foco=%d acaoFoco=%d rows:", detmais_n(), detmais_foco(), detmais_acao(detmais_foco()));
      for (int z = 0; z < detmais_n(); z++) printf(" %d", detmais_acao(z));
      printf("\n");
      if (temLembrarNoMore) {
        int antes = agenda_lembrete("tt9000011");
        detail_evento(&kd); detail_evento(&kb);
        lembreteViaMore = agenda_lembrete("tt9000011") != antes;
      }
      SDL_Event ke = {0}; ke.type = SDL_KEYDOWN; ke.key.keysym.sym = SDLK_ESCAPE;
      SDL_Event keu = {0}; keu.type = SDL_KEYUP; keu.key.keysym.sym = SDLK_ESCAPE;
      detail_evento(&ke); detail_evento(&keu);
      for (int fr = 0; fr < 240; fr++) detmais_avancar(1.f/60);  // termina de fechar a ilha
    }

    printf("SONDA-R1x temLembrar=%d podeLembrar=%d reg=%d dataProx=%s dmaisLembrar=%d\n", temLembrar(), agenda_pode_lembrar("tt9000011"), agenda_registro("tt9000011")!=0, agenda_registro("tt9000011")?agenda_registro("tt9000011")->dataProx:"?", ({int dd[DMAIS_N]; maisDisponiveis(dd); dd[DMAIS_LEMBRAR];}));
    // R1c: sem lembrete elegivel a coluna trailing e o interruptor de spoilers
    serie.imdb[5] = '2';  // tt9000021: serie sem registro na agenda
    cat_definir_tudo(&serie, 1, NULL, 0); idx = 0;
    aberto = 1; saindo = 0; carro = 0; temporada = 0;
    nivel = 1; foco.fileira = SEC_TEMPORADAS; foco.coluna = 0;
    sincronizarColunas();
    for (int i = 0; i < 12; i++) { detail_evento(&kr); detail_evento(&ku); }
    int blurAntes = ajustes_desfocar_nao_assistidos();
    int spoilerTrocou = 0;
    if (foco.coluna >= colTemp(nTemporadasReais()) && !temporadaLembrete(foco.coluna)) {
      SDL_Event kd3 = {0}; kd3.type = SDL_KEYDOWN; kd3.key.keysym.sym = SDLK_RETURN;
      SDL_Event ku3 = {0}; ku3.type = SDL_KEYUP; ku3.key.keysym.sym = SDLK_RETURN;
      detail_evento(&kd3); detail_evento(&ku3);
      spoilerTrocou = ajustes_desfocar_nao_assistidos() != blurAntes;
      if (spoilerTrocou) { detail_evento(&kd3); detail_evento(&ku3); }  // restaura
    }
    printf("SONDA-R1c spoilerCol=%d spoilerTrocou=%d\n", foco.coluna, spoilerTrocou);

    printf("SONDA-R1 trailingAlcancavel=%d lembreteTrocou=%d chegouMais=%d maisAbriu=%d temLembrarNoMore=%d lembreteViaMore=%d\n",
           trailingAlcancavel, lembreteTrocou, chegouMais, maisAbriu, temLembrarNoMore, lembreteViaMore);
    int r1 = trailingAlcancavel && lembreteTrocou && lembreteViaMore && spoilerTrocou;
    printf("%s: R1 coluna trailing alcancavel (lembrete/spoiler) e rota More do lembrete\n",
           r1 ? "PASS" : "FAIL");
    falhas += !r1;
  }

  // ---- F8b exercitado no DESENHO: a pilula IMDb some com a fonte desligada ----
  {
    serieCom(1);
    CatEp ep8[1] = {{0}};
    ep8[0].temporada = 1; ep8[0].episodio = 1;
    ep8[0].notaImdb = 84; ep8[0].nota = 72;
    cat_definir_episodios(0, ep8, 1);
    temporada = 0; xtAtivo = 0;
    aberto = 1; saindo = 0; nivel = 1; carro = 0;
    foco.fileira = SEC_EPISODIOS; foco.coluna = 0;
    GfxRect box = {0, 0, 760, 420};
    const CatItem *ci = cat_item(idx);

    // so TMDB ligada: o numero grande e 7.2 e a pilula IMDb NAO se desenha
    notaEpImdb = 0; notaEpTmdb = 1;
    badgeImdbChamadas = 0;
    rolagemNotaPrincipal(box, ci, ep8, rolagemNota(0), 1.0f);
    int soTmdbSemPilula = badgeImdbChamadas == 0 && rolagemNota(0) == 72;
    int notaGraficoTmdb = notaEpVisivel(ep8) == 72;

    // as duas ligadas: a pilula se desenha com 84
    notaEpImdb = 1;
    badgeImdbChamadas = 0;
    rolagemNotaPrincipal(box, ci, ep8, rolagemNota(0), 1.0f);
    int ambosComPilula = badgeImdbChamadas == 1 && badgeImdbUltimaNota == 84;

    // nenhuma ligada: nem numero nem pilula
    notaEpImdb = 0; notaEpTmdb = 0;
    badgeImdbChamadas = 0;
    rolagemNotaPrincipal(box, ci, ep8, rolagemNota(0), 1.0f);
    int nenhumLimpo = badgeImdbChamadas == 0 && rolagemNota(0) == 0 && notaEpVisivel(ep8) == 0;
    notaEpImdb = 1; notaEpTmdb = 1;

    int f8b = soTmdbSemPilula && notaGraficoTmdb && ambosComPilula && nenhumLimpo;
    printf("SONDA-F8b soTmdbSemPilula=%d notaGraficoTmdb=%d ambosComPilula=%d nenhumLimpo=%d\n",
           soTmdbSemPilula, notaGraficoTmdb, ambosComPilula, nenhumLimpo);
    printf("%s: F8b desenho da pilula IMDb respeita a preferencia (reportado F02: 7,2 no cartao com pilula IMDb 8,4)\n",
           f8b ? "PASS" : "FAIL");
    falhas += !f8b;
  }

  printf(falhas ? "RESULT: FAIL (%d)\n" : "RESULT: PASS\n", falhas);
  SDL_Quit();
  return falhas ? 1 : 0;
}
