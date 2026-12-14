// F02 · FICHA DE FILME (fix/f02-detalhe-filme-ui-ux): regras da pagina de TV
// [spec] do FILME que a base cb5a61368 quebrava, sem desenhar nada.
//   1. rolagem unica na ordem das pranchas R-05..R-11 + gJJde (STbYN) e os
//      chips do About na MESMA ordem; a serie fica com as tabelas dela;
//   2. Ratings sem o cartao-resumo quando so UMA fonte tem nota (R-05);
//   3. More (O-01, YZKiZ) sem rotulo repetido ("More like this" duas vezes no
//      ingles) e SEM perder as acoes do Sense: "Mais assim" (sinal de gosto) e
//      "Nao e para mim" (tira o titulo das recomendacoes) seguem no filme e
//      agem; o "Not for me" do Rate (BExHu) so grava a reacao;
//   4. a 1a secao ancorada em px reais (85%/130% nao sobem sobre o hero).
//   5. os vazios de Notas, Comments e Quotes do FILME sem "episodio"/"episode"
//      (a serie continua com as frases do episodio).
//   6. Ratings do filme com UMA fonte e sem amigos: so IMDb + Your rating
//      (sem cartao Friends vazio) e o OK de Your rating continua abrindo;
//   7. o Desfazer do "Nao e para mim" chega a ilha com o layout de IlhaAcao
//      (o espelho DetIlhaAcao tinha perdido voltarMantem).
//   8. o rodape "A seguir" da rolagem nao cai sobre o rotulo da secao
//      seguinte a 130% (a secao mede NV_TELA_H = 1080/escala de texto), e a
//      base da Orbita (nome, "OK ...", pontos) nao vaza no topo da seguinte.
//   9. a Orbita do Elenco a 130%: bio e "OK · Filmografia completa" DENTRO
//      da faixa recortada (antes ficavam em y+860/923, fora dos 831); a 85%
//      e 100% a geometria e a mesma da base.
//   bash tests/detail_filme_f02.sh        (SANITIZE=1 para ASan+UBSan)
#define extras_nota ratingFixture
#define farolsinal_recomendar recomendarFixture
#define farolsinal_mais_assim maisAssimFixture
#define farolsinal_recusar recusarFixture
#define farol_recusar_titulo recusarTituloFixture
#define farol_restaurar_titulo restaurarTituloFixture
#include "../src/detail.c"
#include <assert.h>
#include <math.h>
#include "dados.h"

static const struct { const char *pt, *en; } TAB_EN[] = {
#include "idioma_tab.h"
};
static const char *emIngles(const char *pt) {
  for (size_t i = 0; i < sizeof TAB_EN / sizeof *TAB_EN; i++)
    if (!strcmp(TAB_EN[i].pt, pt)) return TAB_EN[i].en;
  return pt;
}
// A chave pt de um texto ja passado por i18n (a bancada pode subir em ingles).
static const char *chavePt(const char *s) {
  for (size_t i = 0; i < sizeof TAB_EN / sizeof *TAB_EN; i++)
    if (!strcmp(TAB_EN[i].pt, s)) return TAB_EN[i].pt;
  for (size_t i = 0; i < sizeof TAB_EN / sizeof *TAB_EN; i++)
    if (!strcmp(TAB_EN[i].en, s)) return TAB_EN[i].pt;
  return NULL;
}

static int fontes = 1;
int ratingFixture(int f) {
  if (f == EX_IMDB) return 85;
  if (fontes < 2) return 0;
  return f == EX_TOMATOES ? 920 : 70;
}
int recomendarFixture(void) { return 1; }
static int maisAssimN, recusarN, recusarTituloN;
static char recusadoImdb[32];
void maisAssimFixture(const CatItem *ci) { if (ci && !strcmp(ci->imdb, "tt0482571")) maisAssimN++; }
void recusarFixture(const CatItem *ci) { if (ci && !strcmp(ci->imdb, "tt0482571")) recusarN++; }
int recusarTituloFixture(const char *imdb) {
  recusarTituloN++;
  snprintf(recusadoImdb, sizeof recusadoImdb, "%s", imdb ? imdb : "");
  return 1;
}

static int restaurarN;
int restaurarTituloFixture(const char *imdb) {
  if (imdb && !strcmp(imdb, "tt0482571")) restaurarN++;
  return 1;
}
void ilhaacao_botao(int botao);

static int falhas;
#define CONF(c, msg) do { if (c) printf("  ok: %s\n", msg); \
  else { printf("  FALHOU: %s\n", msg); falhas++; } } while (0)

static void abrirItem(const char *tipo) {
  CatItem ci = {0};
  snprintf(ci.tipo, sizeof ci.tipo, "%s", tipo);
  snprintf(ci.imdb, sizeof ci.imdb, "tt0482571");
  snprintf(ci.titulo, sizeof ci.titulo, "The Prestige");
  if (!strcmp(tipo, "series")) { ci.temporadas[0] = 1; ci.nTemporadas = 1; }
  cat_definir_tudo(&ci, 1, NULL, 0);
  idx = 0;
}

static int posicao(const int *ordem, int r) {
  for (int o = 0; o < N_ORDEM; o++) if (ordem[o] == r) return o;
  return -1;
}

static void ordemFilme(void) {
  static const int esperada[] = { SEC_NOTAS, SEC_ABAS_INFO, SEC_ELENCO, SEC_TRAILERS, SEC_MUSICAS,
                                  SEC_COMENTARIOS, SEC_FRASES, SEC_COLECAO, SEC_RELACIONADOS,
                                  SEC_DETALHES, SEC_ESTUDIOS };
  static const int chips[] = { SEC_NOTAS, SEC_ELENCO, SEC_TRAILERS, SEC_MUSICAS, SEC_COMENTARIOS, SEC_FRASES };
  abrirItem("movie");
  CONF(!ehSerie() && heroSpecAtivo(), "filme abre na pagina de TV [spec]");
  const int *ordem = ordemSecoes();
  int igual = 1;
  for (int o = 0; o < (int)(sizeof esperada / sizeof *esperada); o++) igual &= ordem[o] == esperada[o];
  CONF(igual, "rolagem do filme: Ratings, About, Cast, Trailers, Music, Comments, Quotes, ..., Details (R-05..R-11, gJJde)");
  int nChips = N_ABAS_ROLAGEM - !ehSerie(), chipsOk = nChips == 6, crescente = 1;
  for (int c = 0; c < nChips && chipsOk; c++) chipsOk &= rolagemSecaoDaAba(c) == chips[c];
  for (int c = 1; c < nChips; c++)
    crescente &= posicao(ordem, rolagemSecaoDaAba(c)) > posicao(ordem, rolagemSecaoDaAba(c - 1));
  CONF(chipsOk, "chips do About do filme: Rating, Cast, Trailers, Music, Comments, Quotes");
  CONF(crescente, "a ordem dos chips e a mesma do percurso vertical");
  CONF(rolagemSecaoDaAba(-1) == SEC_NOTAS && rolagemSecaoDaAba(nChips) == SEC_FRASES,
       "coluna fora da faixa cai num chip valido do filme");
  // D-pad: com todas as secoes cheias, Baixo percorre exatamente a tabela.
  int cols[N_SECOES] = {0};
  for (int o = 0; o < (int)(sizeof esperada / sizeof *esperada); o++) cols[esperada[o]] = 3;
  focus_iniciar(&foco, N_SECOES, cols);
  foco.fileira = SEC_NOTAS; foco.coluna = 0;
  int passos = 1;
  for (int o = 1; o < (int)(sizeof esperada / sizeof *esperada); o++)
    passos &= moverFileira(1) && foco.fileira == esperada[o];
  CONF(passos, "Baixo anda na ordem das pranchas");
}

static void ordemSerie(void) {
  abrirItem("series");
  CONF(ordemSecoes() == ORDEM_SERIE, "serie mantem ORDEM_SERIE");
  CONF(rolagemSecaoDaAba(0) == SEC_EPISODIOS && rolagemSecaoDaAba(1) == SEC_NOTAS &&
       rolagemSecaoDaAba(2) == SEC_ELENCO && rolagemSecaoDaAba(6) == SEC_MUSICAS,
       "chips da serie intactos (Episodes primeiro, Music por ultimo)");
}

static void notasFilme(void) {
  abrirItem("movie");
  fontes = 1;
  CONF(notaMedia()->n == 1 && !notaResumo(), "filme com UMA fonte: sem o resumo \"85 de 100\" ao lado do IMDb 8.5");
  CONF(notaCelulas() == 2 && nNotasTiles() == 2,
       "filme com UMA fonte e sem amigos: so IMDb e Your rating (sem cartao Friends vazio)");
  CONF(notaCelulaOk(0) == NOTA_OK_NADA && notaCelulaOk(1) == NOTA_OK_MINHA && notaCelulaOk(2) == NOTA_OK_NADA,
       "OK em Your rating abre a avaliacao; nada aponta para um Friends que nao existe");
  fontes = 2;
  CONF(notaMedia()->n >= 2 && notaResumo(), "filme com duas ou mais fontes mantem o resumo");
  CONF(notaCelulaOk(notaCelulas()) == NOTA_OK_MINHA && notaCelulaOk(0) == NOTA_OK_NADA,
       "com o resumo, Your rating segue sendo a ultima celula do OK");
  fontes = 1;
  abrirItem("series");
  CONF(notaResumo(), "serie mantem o resumo como estava");
}

static int rotulosDistintos(const int d[DMAIS_N], int ingles) {
  for (int a = 0; a < DMAIS_N; a++) {
    if (!d[a]) continue;
    const char *ra = ingles ? emIngles(detmais_rotulo(a)) : detmais_rotulo(a);
    if (!ra || !ra[0]) return 0;
    for (int b = a + 1; b < DMAIS_N; b++)
      if (d[b] && !strcmp(ra, ingles ? emIngles(detmais_rotulo(b)) : detmais_rotulo(b))) return 0;
  }
  return 1;
}

static void maisFilme(void) {
  int d[DMAIS_N];
  abrirItem("movie");
  maisDisponiveis(d);
  CONF(d[DMAIS_FONTES], "More do filme mantem Fontes");
  CONF(d[DMAIS_MAIS_ASSIM] && d[DMAIS_NAO_PARA_MIM],
       "More do filme mantem as acoes do Sense (Mais assim, Nao e para mim)");
  CONF(strcmp(emIngles(detmais_rotulo(DMAIS_EXPLORAR)), emIngles(detmais_rotulo(DMAIS_MAIS_ASSIM))),
       "ingles: Explorar e Mais assim nao saem os dois como \"More like this\"");
  int todas[DMAIS_N];
  for (int a = 0; a < DMAIS_N; a++) todas[a] = 1;
  CONF(rotulosDistintos(d, 0) && rotulosDistintos(d, 1) && rotulosDistintos(todas, 1),
       "nenhuma linha do More com rotulo repetido ou vazio (pt e en)");
  maisAssimN = recusarN = recusarTituloN = 0;
  executarMais(DMAIS_MAIS_ASSIM, 1);
  CONF(maisAssimN == 1 && !recusarN && !recusarTituloN, "Mais assim manda o sinal de gosto do Sense");
  executarMais(DMAIS_NAO_PARA_MIM, 1);
  CONF(recusarN == 1 && recusarTituloN == 1 && !strcmp(recusadoImdb, "tt0482571"),
       "Nao e para mim tira o filme das recomendacoes (farol_recusar_titulo)");
  restaurarN = 0;
  ilhaacao_botao(1);
  CONF(restaurarN == 1, "Desfazer do Nao e para mim devolve o filme (ilha com o layout de IlhaAcao)");
  CONF(DETHERO_NOTA_NAO < DETHERO_NOTA_N && dethero_nota_valor(DETHERO_NOTA_NAO) > 0 &&
       dethero_nota_valor(DETHERO_NOTA_NAO) < dethero_nota_valor(DETHERO_NOTA_CURTI),
       "Rate (BExHu) segue com Not for me, que grava a reacao baixa");
  abrirItem("series");
  maisDisponiveis(d);
  CONF(d[DMAIS_MAIS_ASSIM] && d[DMAIS_NAO_PARA_MIM], "More da serie intacto");
}

static void inicioAncorado(void) {
  float base = 325.0f / (1.0f - .65f);
  const float escalas[] = { 0.85f, 1.0f, 1.3f };
  int ok = 1;
  for (int i = 0; i < 3; i++) {
    gfx_escala_txt_definir(escalas[i]);
    float ant = gfx_escala_txt_entrar();
    ok &= fabsf(DET_ROLAGEM_INICIO * gfx_escala_tela_txt() - base) < 0.5f;
    gfx_escala_sair(ant);
  }
  gfx_escala_txt_definir(1.0f);
  CONF(ok, "1a secao no mesmo px real a 85%, 100% e 130% (nao invade o hero)");
  int cabe[3], recorta[3];
  for (int i = 0; i < 3; i++) {
    gfx_escala_txt_definir(escalas[i]);
    float ant = gfx_escala_txt_entrar();
    cabe[i] = rolagemRodapeCabe();
    recorta[i] = rolagemFaixaRecorta(SEC_ELENCO);
    gfx_escala_sair(ant);
  }
  gfx_escala_txt_definir(1.0f);
  CONF(cabe[0] && cabe[1] && !cabe[2],
       "rodape A seguir so dentro da propria secao: 85% e 100% mantem, 130% nao invade o rotulo da seguinte");
  CONF(!recorta[0] && !recorta[1] && recorta[2] == (!estiloPalco() && !estiloVitrine()),
       "130%: cada secao da rolagem empilhada fica na sua faixa (a base da Orbita nao vaza na seguinte)");
}

static int falaDeEpisodio(const char *s) {
  return strstr(s, "episódio") || strstr(s, "Episódio") || strstr(s, "episode") || strstr(s, "Episode");
}

static void orbitaElenco(void) {
  const float escalas[] = { 0.85f, 1.0f, 1.3f };
  const float topos[] = { 90.0f, 0.0f, -90.0f };
  RolElenco m[3][3];
  float faixa[3], limite[3], cartao[3][3];
  int guardaIgual = 1, cabe[3][3];
  for (int i = 0; i < 3; i++) {
    gfx_escala_txt_definir(escalas[i]);
    float ant = gfx_escala_txt_entrar();
    faixa[i] = NV_TELA_H;
    limite[i] = NV_TELA_H - NV_SP_TV_SAFE;
    for (int j = 0; j < 3; j++) {
      m[i][j] = rolagemElencoMede(topos[j]);
      GfxRect c = rolagemRect(SEC_ELENCO, topos[j], 0, 0);
      cartao[i][j] = c.y + c.h;
      cabe[i][j] = !rolagemBaseFora(SEC_ELENCO, topos[j]);
      guardaIgual &= rolagemBaseFora(SEC_ELENCO, topos[j]) == (topos[j] + 685 > limite[i]);
    }
    gfx_escala_sair(ant);
  }
  gfx_escala_txt_definir(1.0f);
  int igual = guardaIgual;
  for (int i = 0; i < 2; i++)
    for (int j = 0; j < 3; j++)
      igual &= m[i][j].encolhe == 0 && fabsf(cartao[i][j] - (topos[j] + 706)) < .01f && m[i][j].credito == 734 &&
               m[i][j].nome == 770 && m[i][j].bio == 860 && m[i][j].dica == 923 && cabe[i][j];
  CONF(igual, "Orbita do Elenco a 85% e 100% (rolando -90, 0 e +90): cartao, credito, nome, bio, dica e guarda nos mesmos y da base");
  // 130%: topos[0] = +90 e a secao rolada para BAIXO (rolando -90), a que a tela corta.
  int dentro = 1, ordem = 1;
  for (int j = 0; j < 3; j++) {
    const RolElenco *r = &m[2][j];
    float y = topos[j];
    dentro &= cabe[2][j] && y + r->bio >= 0 && y + r->bioFim <= faixa[2] && y + r->dicaFim <= faixa[2];
    ordem &= cartao[2][j] - y < r->credito && r->credito < r->nome && r->nome + 53 < r->bio &&
             r->bioFim <= r->dica && fabsf(cartao[2][j] - y - r->cartaoFim) < .01f;
  }
  CONF(dentro, "130% rolando -90, 0 e +90: bio e \"OK · Filmografia completa\" ficam inteiras dentro da tela (<= 830,77)");
  CONF(m[2][1].dicaFim <= limite[2] && m[2][2].dicaFim <= limite[2] && m[2][1].encolhe == m[2][2].encolhe,
       "130% em repouso e rolando +90: o bloco segue dentro da area segura, com o mesmo encolhimento");
  CONF(m[2][0].encolhe > m[2][1].encolhe && m[2][0].encolhe <= 330.0f * 4 / 3 * .5f,
       "130% rolando -90: o cartao encolhe a mais so quando a secao desce (limite = o que resta da tela)");
  CONF(ordem, "130%: cartao, credito, nome, papel, bio e dica sem sobreposicao nos tres deslocamentos (o cartao encolhe junto)");
}

static void vaziosFilme(void) {
  static const int secoes[] = { SEC_NOTAS, SEC_COMENTARIOS, SEC_FRASES };
  int filmeOk = 1, serieOk = 1, traduzOk = 1;
  abrirItem("movie");
  for (int i = 0; i < 3; i++) {
    const char *pt = chavePt(rolagemVazioExplica(secoes[i]));
    const char *en = pt ? emIngles(pt) : "";
    filmeOk &= pt && pt[0] && !falaDeEpisodio(pt) && !falaDeEpisodio(en);
    traduzOk &= pt && en[0] && strcmp(en, pt);
  }
  CONF(filmeOk, "vazios de Notas, Comments e Quotes do filme sem \"episodio\" (pt e en)");
  CONF(traduzOk, "as frases de filme dos vazios tem traducao na tabela mestra");
  abrirItem("series");
  for (int i = 0; i < 3; i++) {
    const char *pt = chavePt(rolagemVazioExplica(secoes[i]));
    serieOk &= pt && falaDeEpisodio(pt) && falaDeEpisodio(emIngles(pt));
  }
  CONF(serieOk, "serie mantem as frases do episodio nos vazios");
}

int main(void) {
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  dados_iniciar("deploy/app/art");
  ajustes_iniciar();
  ajustes_dir(dados_dir());
  ordemFilme();
  ordemSerie();
  notasFilme();
  maisFilme();
  inicioAncorado();
  orbitaElenco();
  vaziosFilme();
  printf("detail_filme_f02: %s\n", falhas ? "FALHOU" : "ok");
  return falhas ? 1 : 0;
}
