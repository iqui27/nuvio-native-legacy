// As teclas das listas do Cinema B (src/cinemablista.inc), pelo detail_evento de
// verdade e sem desenhar nada.
#define extras_n_comentarios comentariosTeste
#define extras_n_trailers trailersTeste
#define extras_n_relacionados relQuantos
#define extras_relacionado_imdb relId
#define extras_relacionado_nota notaRelacionado
#define extras_nota notaTitulo
#define badge_nota_texto textoNotaTeste
#define seriefrases_n numeroFrases
#define seriefrases_texto textoFrase
#define equipe_n eqN
#include "ilhaacao.h"
#include "../src/detail.c"
#undef extras_n_relacionados
#undef extras_relacionado_imdb
#undef badge_nota_texto
#undef equipe_n
#include <assert.h>
#include "localizarfala.h"
#include "dados.h"
#include "sync.h"
int comentariosTeste(void) { return 3; }
int trailersTeste(void) { return 3; }
static int relTotal = 20;
int relQuantos(void) { return relTotal; }
int eqN(int g) { return g == 1 ? 8 : 0; }
const char *relId(int i) { (void)i; return "fixture-rel"; }

// O relacionado chega em décimos de 0..10 e o título em décimos de percentual.
int notaRelacionado(int i) { return i == 0 ? 69 : 67; }
int notaTitulo(int fonte) { return fonte == EX_TMDB ? nf_cru(fonte, 85.0) : 0; }
void badge_nota_texto(char *dst, size_t n, int nota);
static char aneis[2][8];
static int nAneis;
void textoNotaTeste(char *dst, size_t n, int nota) {
  badge_nota_texto(dst, n, nota);
  assert(nAneis < 2);
  snprintf(aneis[nAneis++], sizeof aneis[0], "%s", dst);
  fprintf(stderr, "Anel %d: %d -> %s\n", nAneis, nota, dst);
}

static void notasRelacionados(void) {
  for (int i = 0; i < 2; i++) {
    nAneis = 0;
    cbLfRelLado(i, 2, 1.0f);
    assert(nAneis == 2 && !strcmp(aneis[0], i == 0 ? "6.9" : "6.7"));
    assert(!strcmp(aneis[1], "8.5"));
  }
}

static void tecla(Uint32 tipo, SDL_Keycode k) {
  SDL_Event e = { 0 };
  e.type = tipo; e.key.keysym.sym = k;
  detail_evento(&e);
}
static void toque(SDL_Keycode k) { tecla(SDL_KEYDOWN, k); tecla(SDL_KEYUP, k); }
static void na(int sec) {   // a pagina ja dentro da secao, com a lista aberta
  aberto = 1; saindo = 0; carro = 0; nivel = 1;
  cbConferirTitulo(); cbMontar();
  cbAt = cbPosSecao(sec); assert(cbAt > 0);
  cbFoAbrir(sec); assert(cbFo == cbFoDe(sec));
}
// Segurar OK revela o episodio escondido; o toque curto toca.
static void segurar(void) {
  const CatEp *ep;
  na(CB_EPI);
  cbEpCol = 1; ep = cbEp(1); assert(ep && epOculto(ep));
  tecla(SDL_KEYDOWN, SDLK_RETURN);
  assert(!pedReproduzir && okDesceEm);              // na descida nada toca
  okDesceEm = SDL_GetTicks() - NV_HOLD_MS - 2;
  tecla(SDL_KEYUP, SDLK_RETURN);
  assert(!epOculto(ep) && !pedReproduzir && cbFo == CB_FO_EPI);
  cbEpCol = 0; assert(epOculto(cbEp(0)));           // so aquele
  toque(SDLK_RETURN);
  assert(pedReproduzir && foco.fileira == SEC_EPISODIOS && foco.coluna == 0);
  pedReproduzir = 0;
  tecla(SDL_KEYUP, SDLK_RETURN); assert(!pedReproduzir);   // a soltura do OK que abriu a lista
  tecla(SDL_KEYDOWN, SDLK_RETURN); tecla(SDL_KEYDOWN, SDLK_DOWN); tecla(SDL_KEYUP, SDLK_RETURN);
  assert(!pedReproduzir && cbEpCol == 1);           // andar com o OK descido cancela
  cbFoFechar();
}
// Voltar de um titulo aberto na lista devolve a lista, no item de onde se saiu.
static void voltar(void) {
  na(CB_REL); assert(cbModo());
  cbRelFoco = 16;
  detail_volta_notar(1); idx = 1; cbConferirTitulo();      // abre o outro titulo
  assert(nVolta == 1 && cbAt == 0 && !cbFo && cbRelFoco == 0);
  nVolta = 0; idx = 0; relTotal = 0;                       // Voltar: os relacionados ainda nao chegaram
  cbPrepararVolta(voltaEstado[0].cbSec, voltaEstado[0].cbItem, voltaEstado[0].cbAba); cbConferirTitulo();
  assert(cbSecao() != CB_REL && !cbFo);
  relTotal = 20; cbMontar();
  assert(cbSecao() == CB_REL && cbFo == CB_FO_REL && cbRelFoco == 16);
  // Fora do modo lista, a fila de cartoes tambem volta no item.
  cbFoFechar(); assert(!cbModo());
  detail_volta_notar(1); idx = 1; cbConferirTitulo();
  nVolta = 0; idx = 0;
  cbPrepararVolta(voltaEstado[0].cbSec, voltaEstado[0].cbItem, voltaEstado[0].cbAba); cbConferirTitulo();
  assert(cbSecao() == CB_REL && !cbFo && cbRelFoco == 16);
}
// A pessoa da equipe volta para a aba dela, e nao para a mesma linha do elenco.
static void voltarEquipe(void) {
  na(CB_ELENCO);
  cbFoAba = 2; cbFoCur = 5; cbElFoco = 1;
  detail_volta_notar(1); idx = 1; cbConferirTitulo();
  assert(nVolta == 1 && voltaEstado[0].cbAba == 2 && voltaEstado[0].cbItem == 5);
  nVolta = 0; idx = 0;
  cbPrepararVolta(voltaEstado[0].cbSec, voltaEstado[0].cbItem, voltaEstado[0].cbAba); cbConferirTitulo();
  assert(cbSecao() == CB_ELENCO && cbFo == CB_FO_ELENCO && cbFoAba == 2 && cbFoCur == 5);
  cbFoFechar();
}
// Temporada sem episodio na lista: a secao fica, o OK nao toca nada e ha volta.
static void temporadaVazia(void) {
  na(CB_EPI); cbFoFechar();
  cbEpTemporadaIr(1); cbMontar();
  assert(temporada == 1 && epVisiveis() == 0 && cbTem(CB_EPI) && cbSecao() == CB_EPI);
  toque(SDLK_RETURN); assert(!pedReproduzir);
  toque(SDLK_LEFT);
  assert(temporada == 0 && epVisiveis() == 3);
}
static void listasVerticais(void) {
  const int secoes[] = {CB_TRAIL, CB_RESEN};
  for (int i = 0; i < 2; i++) {
    na(secoes[i]);
    int *cursor = cbFoCursor(cbFo);
    assert(*cursor == 0);
    toque(SDLK_DOWN);
    toque(SDLK_DOWN);
    assert(*cursor == 2);
    toque(SDLK_UP);
    assert(*cursor == 1);
    toque(SDLK_AC_BACK);
    assert(!cbFo && cbSecao() == secoes[i] && !pedReproduzir);
  }
}

int numeroFrases(void) { return 1; }
const char *textoFrase(int i) {
  assert(i == 0);
  return "The clock is still running";
}

// Simula a lista dos addons e o transporte, mantendo o parser e o worker reais.
#include "rede.h"
#include "legauto.h"
#include "legenda2.h"
#include "legsync.h"
static int traducaoTeste;
static double mapaTeste(double pos) { return pos * 1.025; }
#define legenda2_traduzida() traducaoTeste
#define legsync_posicao mapaPrimarioTeste
static double mapaPrimarioTeste(double pos) { return traducaoTeste ? mapaTeste(pos) : pos; }
static const char *externaTeste, *segundaTeste;
static LegendaDocumento *documentoTeste(void) {
  LegendaDocumentoInfo info = {0};
  return legenda_documento_criar(segundaTeste, &info);
}
#define legenda2_documento documentoTeste
static int listaTeste(Legenda *v, int max, unsigned *geracao, int *prontas) {
  assert(max >= 2 && !geracao);
  *prontas = 0; // Outro addon ainda não terminou.
  v[0] = (Legenda){.idioma = "pt", .url = "https://fixture/pt.srt"};
  v[1] = (Legenda){.idioma = "eng", .url = "https://fixture/en.srt"};
  return 2;
}
static int baixarTeste(const RedePedido *p, RedeResposta *r) {
  assert(!strcmp(p->url, "https://fixture/en.srt"));
  r->corpo = strdup(externaTeste);
  r->n_corpo = strlen(r->corpo);
  r->status = 200;
  r->erro = REDE_OK;
  return 1;
}
#define addons_legendas_para_auto(prazo,prontas) (externaTeste ? 2 : 0)
#define addons_legendas_copiar listaTeste
#define rede_pedir baixarTeste
// Relogio e fronteira com o player.
static Uint32 agoraTeste = 100;
static int videoTeste, buscandoTeste, saltos, falhas, indiceTeste;
static double destinoTeste;
#define SDL_GetTicks() agoraTeste
#define player_indice() indiceTeste
#define player_aberto() 1
#define player_eh_canal() 0
#define player_com_video() videoTeste
#define player_buscando() buscandoTeste
#define player_duracao_seg() 5400
#define player_buscar_para(seg) do { saltos++; destinoTeste = (seg); } while (0)
#define player_toast_apagar_se(t) ((void)0)
#define player_toast_ex(t,ms,icone,tom) do { if ((tom) == PLR_TOM_FALHA) falhas++; } while (0)
#include "../src/buscafala.inc"
#undef legsync_posicao
#undef legenda2_traduzida
#undef SDL_GetTicks
#undef legenda2_documento
#undef rede_pedir
#undef addons_legendas_copiar
#undef addons_legendas_para_auto

static void avancar(unsigned ms) {
  agoraTeste += ms;
  atualizarBuscaFala();
}

static double corteDepois(double pos) {
  if (pos < 100) return pos;
  return pos < 120 ? AUTOSYNC_SEM_LEGENDA : pos - 20;
}

static double corteAntes(double pos) {
  if (pos < 100) return pos + 20;
  return pos < 120 ? AUTOSYNC_SEM_LEGENDA : pos;
}

static double semTrecho(double pos) {
  return pos < 100 ? pos : AUTOSYNC_SEM_LEGENDA;
}

static void cena(void) {
  const char *inicio = "1\r\n00:00:04,000 --> 00:00:06,000\r\nNot yet.\r\n\r\n";
  char srt[512];
  snprintf(srt, sizeof srt, "%s2\r\n00:21:15,750 --> 00:21:17,000\r\n<i>The clock</i>\r\n\r\n"
           "3\r\n00:21:17,100 --> 00:21:19,000\r\nis still running!\r\n", inicio);
  cbCiAcao = 0;
  assert(ehSerie() && cbCiTecla(SDLK_RETURN, 2) && !pedReproduzir);
  idx = indiceTeste = 1;
  assert(!ehSerie() && cbCiTecla(SDLK_RETURN, 2));
  const char *fala = detail_fala_pendente();
  assert(fala && detail_pediu_reproduzir() && !detail_fala_pendente());
  // Um ponto salvo aos 15 minutos abriria a pergunta no Play normal.
  falaAoAbrir(NULL, 1);
  assert(player_regra_perguntar_retomar(900, 5400, 17, 90, player_sem_retomada(), 0, 0, 0));
  falaAoAbrir(fala, 1);
  assert(!player_regra_perguntar_retomar(900, 5400, 17, 90, player_sem_retomada(), 0, 0, 0));
  avancar(15000); // carregando a fonte, ainda sem video
  videoTeste = 1;
  avancar(1);
  avancar(500); // faixa ainda ausente
  legenda_definir_corpo(inicio);
  avancar(500);
  assert(!falhas && !saltos);
  player_leg_estilo()->atrasoMs = 1500;
  legenda_atualizar_corpo(srt);
  buscandoTeste = 1;
  avancar(2000);
  assert(!saltos);
  buscandoTeste = 0;
  avancar(2000);
  avancar(2000);
  assert(saltos == 1 && !falhas);
  double principal = destinoTeste;
  player_leg_estilo()->atrasoMs = 0;
  falaAoAbrir(fala, 1);
  indiceTeste = 0;
  avancar(300);
  indiceTeste = 1;
  avancar(500);
  assert(!buscaFala.texto[0] && saltos == 1);
  // Na TCL a faixa PT nativa só entrega o cue corrente, sem documento.
  legenda_desligar();
  unsigned antes = legenda_geracao();
  externaTeste = srt;
  falaAoAbrir(fala, 1);
  avancar(1);
  avancar(500);
  for (int i = 0; i < 40 && saltos == 1; i++) {
    SDL_Delay(10);
    avancar(250);
  }
  avancar(500);
  assert(saltos == 2 && destinoTeste == 1273.75 && !falhas);
  assert(legenda_geracao() == antes);
  externaTeste = NULL;
  // Principal em português, citação encontrada na segunda faixa.
  legenda_definir_corpo("1\n00:00:01,000 --> 00:00:03,000\nAinda não.\n");
  segundaTeste = srt;
  legenda2_definir_offset_manual(1500);
  legenda2_definir_offset_auto(250);
  falaAoAbrir(fala, 0);
  avancar(1);
  avancar(500);
  assert(saltos == 3 && !falhas);
  fprintf(stderr, "Cena com atraso: principal %.3f, segunda %.3f\n", principal, destinoTeste);
  assert(principal == 1275.25);
  assert(destinoTeste == 1275.0);
  legenda2_definir_tempo(mapaTeste);
  falaAoAbrir(fala, 0);
  avancar(1);
  avancar(500);
  assert(saltos == 4 && fabs(destinoTeste - (1277.0 / 1.025 - 2)) < 0.001);
  legenda2_definir_tempo(NULL);
  traducaoTeste = 1;
  player_leg_estilo()->atrasoMs = 1500;
  falaAoAbrir(fala, 0);
  avancar(1);
  avancar(500);
  double traduzida = destinoTeste;
  traducaoTeste = 0;
  player_leg_estilo()->atrasoMs = 0;
  legenda2_definir_offset_manual(0);
  legenda2_definir_offset_auto(0);
  segundaTeste = NULL;
  strcat(srt, "\r\n4\r\n00:50:00,000 --> 00:50:03,000\r\nThe clock is still running.\r\n");
  legenda_definir_corpo(srt);
  player_abrir(1, NULL);
  falaAoAbrir(fala, 1);
  int protegido = player_recomeco_ativo();
  player_abrir(1, NULL);
  assert(!player_recomeco_ativo());
  falaAoReabrirFonte(1, 1);
  avancar(1);
  avancar(500);
  avancar(12000);
  double depois = falaNoVideo(110, 0, corteDepois);
  double antesDoCorte = falaNoVideo(110, 0, corteAntes);
  fprintf(stderr, "Proteção inicial/timeout %d/%d, tradução %.3f, cortes %.3f/%.3f\n",
          protegido, player_recomeco_ativo(), traduzida, depois, antesDoCorte);
  assert(saltos == 5 && falhas == 1);
  assert(protegido && player_recomeco_ativo());
  assert(fabs(traduzida - (1277.25 / 1.025 - 2)) < 0.001);
  assert(fabs(depois - 130) < 0.001 && fabs(antesDoCorte - 90) < 0.001);
  assert(falaNoVideo(110, 0, semTrecho) < 0);
  player_encerrar();
  legenda_desligar();
}

static void reacoes(void) {
  char chave[96];
  cbReaChave(chave);
  assert(!strcmp(chave, "tt0000123"));
  cbReaFoco = DETHERO_NOTA_AMEI;
  for (int i = 0; i < DETHERO_NOTA_SINO; i++) {
    if (i) assert(cbReaTecla(SDLK_RIGHT, 0));
    assert(cbReaTecla(SDLK_RETURN, 2));
    assert(reacao_nota(chave) == dethero_nota_valor(i));
  }
  assert(cbReaTecla(SDLK_RIGHT, 0) && cbReaFoco == DETHERO_NOTA_SINO);
  assert(!cbReaLembrete(chave));
  assert(cbReaTecla(SDLK_RETURN, 2) && cbReaLembrete(chave));
  assert(cbReaTecla(SDLK_RETURN, 2) && !cbReaLembrete(chave));
}

static void falasAoSair(void) {
  assert(perfis_ativo() == 1);
  assert(falaSalva("fixture-0", "Fala privada", 1) == 1);
  assert(dados_gravar("falas_42.txt", "fixture-1\tOutro perfil\n"));
  assert(dados_gravar("falas_2.txt.tmp", "gravação interrompida"));
  assert(dados_gravar("falas_modelo.txt", "controle"));
  sync_esquecer_usuario();
  assert(perfis_ativo() == 1);
  char *arquivo = dados_ler("falas_1.txt");
  int visivel = falaSalva("fixture-0", "Fala privada", 0);
  fprintf(stderr, "Fala após logout: disco=%d, visível=%d\n", arquivo != NULL, visivel);
  assert(!arquivo && !visivel);
  assert(!dados_ler("falas_42.txt") && !dados_ler("falas_2.txt.tmp"));
  char *controle = dados_ler("falas_modelo.txt");
  assert(controle && !strcmp(controle, "controle"));
  free(controle);
  assert(falaSalva("fixture-0", "Fala nova", 1) == 1);
  falasDono = -1;
  assert(!falaSalva("fixture-0", "Fala privada", 0));
  assert(falaSalva("fixture-0", "Fala nova", 0));
}

int main(void) {
  static CatItem t[2];
  static CatEp ep[3];
  char arq[1024];
  FILE *f;
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  dados_iniciar("deploy/app/art");
  ajustes_iniciar();
  snprintf(arq, sizeof arq, "%s/ajustes.txt", dados_dir());
  f = fopen(arq, "w"); assert(f); fputs("idioma 1\nblurUnwatchedEpisodes 0\npaginaEstilo2Local 0\n", f); fclose(f);
  ajustes_dir(dados_dir());
  for (int i = 0; i < 2; i++) {
    snprintf(t[i].tipo, sizeof t[i].tipo, "series"); snprintf(t[i].imdb, sizeof t[i].imdb, "fixture-%d", i);
    t[i].temporadas[0] = 1; t[i].temporadas[1] = 2; t[i].nTemporadas = 2; t[i].nElenco = 3;
  }
  strcpy(t[1].tipo, "movie");
  t[1].progresso = 75;
  strcpy(t[1].imdb, "tt0000123");
  cat_definir_tudo(t, 2, NULL, 0); idx = 0;
  for (int i = 0; i < 3; i++) { ep[i].temporada = 1; ep[i].episodio = i + 1; }
  cat_definir_episodios(0, ep, 3);
  assert(!ajustes_pagina_corrida() && !strcmp(ajustes_pagina_estilo_nome(),"Vitrine"));
  f=fopen(arq,"w"); assert(f); fputs("paginaEstilo2Local 1\n",f); fclose(f);
  ajustes_dir(dados_dir());
  assert(cbAtivo() && ajustes_pagina_corrida() && !strcmp(ajustes_pagina_estilo_nome(),"Fluxo"));
  cbCorZerar();
  cbCorEntrar(CB_SOBRE,1);
  assert(cbCorComposta(CB_SOBRE) && cbZona==CR_UNICA);
  assert(cbCorVertical(CB_SOBRE,SDLK_DOWN) && cbZona==CR_VERFILMO);
  assert(cbCorVertical(CB_SOBRE,SDLK_UP) && cbZona==CR_UNICA);
  ajustes_dir(dados_dir());
  assert(ajustes_pagina_corrida());
  f=fopen(arq,"w"); assert(f); fputs("blurUnwatchedEpisodes 0\npaginaEstilo2Local 0\n",f); fclose(f);
  ajustes_dir(dados_dir());
  assert(!ajustes_pagina_corrida() && !cbCorComposta(CB_SOBRE));
  assert(cbAtivo());
  assert(cbFolhaVitrine(CB_FO_EPI) && !cbFolhaVitrine(CB_FO_MUSICA));
  assert(cbVitGeo(CB_FO_REL).col == 4 && cbVitGeo(CB_FO_ELENCO).col == 4);
  assert(cbVitGeo(CB_FO_EPI).col == 1 && cbVitGeo(CB_FO_RESEN).col == 1 && cbVitGeo(CB_FO_TRAIL).col == 1);
  assert(!cbVitEpGrafico());
  anim_politica_reduzida = 1;
  notasRelacionados();
  assert(cbVitCasc(-1) == 1 && cbVitMola(-1, 15, 0.9f) == 1);
  anim_politica_reduzida = 0;
  {
    LegendaCue v[] = {{12,14,"<i>The clock</i>"},{14,16,"is still running."},{30,34,"The clock is still running!"}};
    assert(localizarFala("The clock is still running", v, 2) == 12);
    assert(localizarFala("The clock is still running", v, 3) < 0);
    assert(localizarFala("The clock is still", v+1, 1) < 0);
    v[1].inicio = 24;
    assert(localizarFala("The clock is still running", v, 2) < 0);
    assert(falaSalva("fixture-0","Uma fala",1) == 1);
    falasDono = -1;
    assert(falaSalva("fixture-0","Uma fala",0));
    assert(!falaSalva("fixture-1","Uma fala",0));
    assert(falaSalva("fixture-0","Uma fala",1) == 0);
    falasDono = -1;
    assert(!falaSalva("fixture-0","Uma fala",0));
  }
  na(CB_EPI); cbEpCol = 1;
  toque(SDLK_RIGHT); assert(temporada == 1 && cbFoZona == FO_LINHAS);
  toque(SDLK_LEFT); assert(temporada == 0 && cbFoZona == FO_LINHAS);
  cbFoFechar();
  na(CB_ELENCO); cbFoCur = 2;
  toque(SDLK_RIGHT); assert(cbFoAba == 2 && cbFoCur == 0);
  toque(SDLK_LEFT); assert(cbFoAba == 0);
  cbFoFechar();
  segurar();
  voltar();
  voltarEquipe();
  temporadaVazia();
  listasVerticais();
  cena();
  reacoes();
  falasAoSair();
  puts("cinemab_lista: ok");
  SDL_Quit();
  return 0;
}
