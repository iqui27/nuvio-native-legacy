// traktauth_carregar com access token vencido no papel.
//
// O relato: "o Trakt demora para aparecer". A cadeia inteira do atraso era:
// token morto definido no arranque -> primeiro ciclo de descoberta sai pedindo
// com ele -> cada chamada espera o 401 voltar -> a recusa marca a credencial ->
// a renovacao so disparava depois de 60 s de uptime (ultimaRenovacao nascia 0
// e a guarda lia isso como "tentei no instante zero") -> so entao o
// desc_repetir remontava as fileiras. Dois ciclos de descoberta mais um minuto
// de espera parada.
//
// O conserto: vencido no papel + refresh na mao = nao definir o token (as
// chamadas falham de graca, local) e renovar ja no primeiro passo.
#include "traktauth.h"
#include "trakt.h"
#include "prov_auth_stub.h"
#include "sha256.h"
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

// ---- dubles -----------------------------------------------------------------

static char arquivoTrakt[512];
static char definidoToken[300];
static void testeSha(const char *segredo, char out[65]) {
  Sha s;
  unsigned char dig[32];
  sha_ini(&s);
  sha_add(&s, (const unsigned char *)segredo, strlen(segredo));
  sha_fim(&s, dig);
  hex(dig, 32, out);
  memset(dig, 0, sizeof dig);
}
static int  nDefinir, nRepetir, nPostar, recusadaFake, ativoFake;
static int  nMigracoesMock, migracaoAntesDeDefinir;
static char migracaoAntiga[300], migracaoNova[300];
static int  postarStatus = 200;
static char postarCorpo[400];

int trakt_definir_restauracao(const char *tk, const char *cli, int perfil, const char *epoca) {
  (void)perfil; (void)epoca;
  (void)cli;
  snprintf(definidoToken, sizeof definidoToken, "%s", tk ? tk : "");
  nDefinir++;
  ativoFake = 1;
  return 1;
}
int trakt_ativo(void)    { return ativoFake; }
int trakt_recusada(void) { return recusadaFake; }
static int nMorta;
void trakt_sessao_morta(void) { nMorta++; }
void trakt_esquecer(void) { ativoFake = 0; }
void trakt_descartar_sessao(void) { trakt_esquecer(); }

const char *nuvem_trakt_cliente(void) { return "cliente-teste"; }
const char *nuvem_trakt_segredo(void) { return "segredo-teste"; }

// Disco em memoria POR NOME: a migracao duravel de Salvos traz arquivos
// auxiliares (trakt-mig-p<N>.txt) e a reassinatura confere a credencial em
// disco — um gravar que some no nada mascararia exatamente o que se testa.
static char arquivoMig[8192];
char *dados_ler(const char *nome) {
  // O vinculo e por perfil (trakt-p<N>.txt); o carregar le o do perfil 1.
  if (!strcmp(nome, "trakt-p1.txt") && arquivoTrakt[0]) return strdup(arquivoTrakt);
  if (!strncmp(nome, "trakt-mig-p", 11) && arquivoMig[0]) return strdup(arquivoMig);
  return NULL;
}
static int falharGravarToken;
static int falharGravarMig;
int dados_gravar(const char *n, const char *c) {
  if (!strcmp(n, "trakt-p1.txt")) {
    if (falharGravarToken) return 0;
    snprintf(arquivoTrakt, sizeof arquivoTrakt, "%s", c); return 1;
  }
  if (!strncmp(n, "trakt-mig-p", 11)) {
    if (falharGravarMig) return 0;
    snprintf(arquivoMig, sizeof arquivoMig, "%s", c); return 1;
  }
  return 1;
}
int dados_apagar(const char *n) {
  if (!strcmp(n, "trakt-p1.txt")) { arquivoTrakt[0] = 0; return 1; }
  if (!strncmp(n, "trakt-mig-p", 11)) { arquivoMig[0] = 0; return 1; }
  return 1;
}

char *rede_postar_st(const char *url, int segundos, const char *const *cab,
                     const char *corpo, int *status) {
  (void)segundos; (void)cab;
  nPostar++;
  if (strstr(url, "/oauth/token") && corpo && strstr(corpo, "refresh_token")) {
    char *r = malloc(512);
    snprintf(r, 512, postarCorpo, (long)time(NULL));
    if (status) *status = postarStatus;
    return r;
  }
  if (status) *status = 404;
  return strdup("{}");
}

int  sessao_logada(void)        { return 0; }
int  sync_estado(void)          { return 2; }   // SYNC_PRONTO
int  sync_empurrar_credencial(const char *p, const char *j) {
  (void)p; (void)j; return 0;
}
void desc_repetir(void)         { nRepetir++; }
int ilhasalvar_remoto_reassinar_renovacao(int perfil, int destino,
                                           const char *antiga, const char *nova) {
  (void)perfil; (void)destino; (void)antiga; (void)nova;
  return 1;
}
static int falharReassinatura;
int ilhasalvar_remoto_reassinar_hashes(int perfil, int destino,
                                       const char *antiga, const char *nova) {
  (void)perfil; (void)destino;
  nMigracoesMock++;
  if (!nDefinir) migracaoAntesDeDefinir++;
  snprintf(migracaoAntiga, sizeof migracaoAntiga, "%s", antiga ? antiga : "");
  snprintf(migracaoNova, sizeof migracaoNova, "%s", nova ? nova : "");
  return falharReassinatura ? -1 : 1;
}
const char *i18n(const char *s) { return s; }
const char *idioma_mes_data(int mes, const char *nomePt) { (void)mes; return nomePt; }

char *rede_postar_st_retry(const char *url, int segundos, const char *const *cab,
                           const char *corpo, int *status, int *retry) {
  if (retry) *retry = 0;
  return rede_postar_st(url, segundos, cab, corpo, status);
}

// ---- cenario ----------------------------------------------------------------

static void zera(void) {
  arquivoTrakt[0] = 0;
  arquivoMig[0] = 0;
  definidoToken[0] = 0;
  nDefinir = nRepetir = nPostar = 0;
  nMigracoesMock = migracaoAntesDeDefinir = 0;
  migracaoAntiga[0] = migracaoNova[0] = 0;
  recusadaFake = ativoFake = 0;
  falharGravarToken = 0;
  falharGravarMig = 0;
  postarStatus = 200;
  snprintf(postarCorpo, sizeof postarCorpo,
           "{\"access_token\":\"NOVO\",\"refresh_token\":\"R2\","
           "\"created_at\":%%ld,\"expires_in\":7776000}");
  traktauth_esquecer();
}

static void rodaAte(int (*cond)(void), int ms) {
  int t;
  for (t = 0; t < ms; t += 10) {
    traktauth_passo(1000 + (unsigned)t);
    if (cond()) return;
    usleep(10000);
  }
}

// A renovacao tem recuo estatico de 60 s por processo: os testes que renovam
// DEPOIS do primeiro precisam de uma base de ms distante, senao o relogio
// reiniciado em 1000 cai dentro da janela do recuo — artefato do harness.
static void rodaAteMs(int (*cond)(void), int ms, unsigned base) {
  int t;
  for (t = 0; t < ms; t += 10) {
    traktauth_passo(base + (unsigned)t);
    if (cond()) return;
    usleep(10000);
  }
}

static int definiu(void)  { return nDefinir > 0; }
static int renovou(void)  { return nPostar > 0; }

int main(void) {
  long agora = (long)time(NULL);

  // 6. CADEIA DE RENOVACOES: migração A->B pendente e nova renovação B->C
  //    antes da reassinatura — as duas COLAPSAM numa unica A->C, senão a
  //    primeira seria descartada como obsoleta e a fila assinada com A morria.
  zera();
  {
    char hMorto[65], hNovo[65];
    testeSha("MORTO", hMorto);
    testeSha("NOVO", hNovo);
    snprintf(arquivoTrakt, sizeof arquivoTrakt,
             "NOVO\tcliente-teste\tR1\t%ld\t60\t0", agora - 3600);
    snprintf(arquivoMig, sizeof arquivoMig, "%s\t%s\n", hMorto, hNovo);
    snprintf(postarCorpo, sizeof postarCorpo,
             "{\"access_token\":\"NOVO2\",\"refresh_token\":\"R2\","
             "\"created_at\":%%ld,\"expires_in\":7776000}");
  }
  assert(traktauth_carregar() == 1);
  rodaAte(definiu, 3000);
  assert(nDefinir == 1 && !strcmp(definidoToken, "NOVO2"));
  assert(nMigracoesMock >= 1);
  {
    char hMorto[65], hNovo2[65], hNovo[65];
    testeSha("MORTO", hMorto);
    testeSha("NOVO2", hNovo2);
    testeSha("NOVO", hNovo);
    // a reassinatura alcança a ponta original da cadeia — nunca o elo do meio
    assert(!strcmp(migracaoAntiga, hMorto) && !strcmp(migracaoNova, hNovo2));
    assert(strcmp(migracaoAntiga, hNovo) != 0);
  }
  printf("ok  cadeia de renovacoes: A->B e B->C colapsam numa unica A->C\n");


  // 1. TOKEN VENCIDO + REFRESH: nao define o morto, renova no primeiro passo
  //    (agoraMs=1000 — bem antes dos 60 s que a guarda antiga exigia).
  zera();
  snprintf(arquivoTrakt, sizeof arquivoTrakt,
           "MORTO\tcliente-teste\tR1\t%ld\t60\t0", agora - 3600);
  assert(traktauth_carregar() == 1);
  assert(nDefinir == 0);                       // token morto nao vai para a rede
  rodaAteMs(renovou, 3000, 400000u);
  assert(nPostar == 1);                        // refresh saiu sem esperar o 401
  rodaAteMs(definiu, 3000, 400000u);
  assert(nDefinir == 1 && !strcmp(definidoToken, "NOVO"));
  assert(nMigracoesMock == 1 && migracaoAntesDeDefinir == 1);
  { char hM[65], hN[65];
    testeSha("MORTO", hM);
    testeSha("NOVO", hN);
    assert(!strcmp(migracaoAntiga, hM) && !strcmp(migracaoNova, hN)); }
  assert(nRepetir == 1);                       // home remontada com Trakt vivo
  assert(traktauth_estado() == TRA_LIGADO);
  printf("ok  token vencido: renova no primeiro passo, sem definir o morto\n");

  // 2. TOKEN AINDA VALIDO: caminho de sempre, sem pedido de renovacao.
  zera();
  snprintf(arquivoTrakt, sizeof arquivoTrakt,
           "VIVO\tcliente-teste\tR1\t%ld\t7776000\t0", agora);
  assert(traktauth_carregar() == 1);
  assert(nDefinir == 1 && !strcmp(definidoToken, "VIVO"));
  rodaAte(renovou, 300);
  assert(nPostar == 0);                        // nenhum posto saiu
  printf("ok  token valido: define na hora, sem renovar\n");

  // 3. VENCIDO MAS SEM REFRESH: define mesmo assim — o 401 do primeiro ciclo
  //    e quem derruba para INVALIDO, como antes.
  zera();
  snprintf(arquivoTrakt, sizeof arquivoTrakt,
           "MORTO\tcliente-teste\t\t%ld\t60\t0", agora - 3600);
  assert(traktauth_carregar() == 1);
  assert(nDefinir == 1);                       // sem refresh, nao ha o que antecipar
  printf("ok  vencido sem refresh: define e deixa o 401 derrubar\n");

  // 3b. O 401 CHEGA e nao ha refresh: o estado cai para INVALIDO e os pedidos
  //     autenticados param (trakt_sessao_morta), em vez de 401 a cada ciclo.
  nMorta = 0;
  recusadaFake = 1; ativoFake = 1;
  traktauth_passo(1000u);
  assert(traktauth_estado() == TRA_INVALIDO && nMorta == 1);
  recusadaFake = 0;
  printf("ok  401 sem refresh: sessao marcada morta, pedidos param\n");

  // 4. ARQUIVO ANTIGO (2 colunas): sem datas, sem refresh — comportamento velho.
  zera();
  snprintf(arquivoTrakt, sizeof arquivoTrakt, "VELHO\tcliente-teste");
  assert(traktauth_carregar() == 1);
  assert(nDefinir == 1 && !strcmp(definidoToken, "VELHO"));
  printf("ok  arquivo de 2 colunas: define, nada de renovacao proativa\n");

  // 5. QUEDA ENTRE RENOVACAO E REASSINATURA: o arranque seguinte encontra o
  //    par duravel e reassina — sem ele a fila assinada com a credencial velha
  //    era purgada como conta estranha no dreno. O duravel guarda so os
  //    hashes nao-secretos das credenciais, nunca o segredo cru.
  zera();
  {
    char hMorto[65], hNovo[65];
    testeSha("MORTO", hMorto);
    testeSha("NOVO", hNovo);
    snprintf(arquivoTrakt, sizeof arquivoTrakt,
             "NOVO\tcliente-teste\tR2\t%ld\t7776000\t0", agora);
    snprintf(arquivoMig, sizeof arquivoMig, "%s\t%s\n", hMorto, hNovo);
  }
  assert(traktauth_carregar() == 1);
  traktauth_passo(1000u);
  {
    char hMorto[65], hNovo[65];
    testeSha("MORTO", hMorto);
    testeSha("NOVO", hNovo);
    assert(nMigracoesMock == 1);
    assert(!strcmp(migracaoAntiga, hMorto) && !strcmp(migracaoNova, hNovo));
  }
  assert(arquivoMig[0] == 0);                  // consumido: nao reaplica no proximo arranque
  printf("ok  queda pos-renovacao: migracao duravel (so hashes) reassina no arranque e se apaga\n");

  // 5b. PAR OBSOLETO: credencial em disco nao e a da renovacao (gravacao
  //     falhou ou conta repareada) — a reassinatura NAO pode acontecer.
  zera();
  {
    char hMorto[65], hNovo[65];
    testeSha("MORTO", hMorto);
    testeSha("NOVO", hNovo);
    snprintf(arquivoTrakt, sizeof arquivoTrakt,
             "OUTRO\tcliente-teste\tR9\t%ld\t7776000\t0", agora);
    snprintf(arquivoMig, sizeof arquivoMig, "%s\t%s\n", hMorto, hNovo);
  }
  assert(traktauth_carregar() == 1);
  traktauth_passo(1000u);
  assert(nMigracoesMock == 0);                 // descartado, nunca aplicado
  assert(arquivoMig[0] == 0);                  // obsoleto tambem sai do disco
  printf("ok  par obsoleto: reassinatura descartada sem tocar na fila\n");

  // 5c. FALHA AO GRAVAR A FILA REASSINADA: a migracao NAO se consome — fica
  //     no duravel ate a gravacao ter sucesso, senao o arranque seguinte
  //     perderia os envios como no achado original. Recuo de 5 s entre
  //     tentativas para nao martelar disco quebrado a cada quadro.
  zera();
  {
    char hMorto[65], hNovo[65];
    testeSha("MORTO", hMorto);
    testeSha("NOVO", hNovo);
    snprintf(arquivoTrakt, sizeof arquivoTrakt,
             "NOVO\tcliente-teste\tR2\t%ld\t7776000\t0", agora);
    snprintf(arquivoMig, sizeof arquivoMig, "%s\t%s\n", hMorto, hNovo);
  }
  assert(traktauth_carregar() == 1);
  falharReassinatura = 1;
  traktauth_passo(1000u);
  assert(nMigracoesMock == 1);                 // tentou
  assert(arquivoMig[0] != 0);                  // e a prova duravel SOBREVIVEU
  falharReassinatura = 0;
  traktauth_passo(1100u);
  assert(nMigracoesMock == 1);                 // recuo: dentro de 5 s nao repete
  sleep(6);
  traktauth_passo(1200u);
  assert(nMigracoesMock == 2);                 // recuperado, reassinou
  assert(arquivoMig[0] == 0);                  // e so entao o duravel se apaga
  printf("ok  falha de gravacao da fila: migracao preservada ate o sucesso\n");

  // 7. FALHA AO GRAVAR O TOKEN RENOVADO: a ativação troca a conta em memória
  //    mesmo sem a credencial em disco — a prova da ativação pareia por si e a
  //    migração NÃO fica eternamente à espera enquanto o dreno purgaria a fila.
  zera();
  snprintf(arquivoTrakt, sizeof arquivoTrakt,
           "MORTO\tcliente-teste\tR1\t%ld\t60\t0", agora - 3600);
  assert(traktauth_carregar() == 1);
  falharGravarToken = 1;                     // o token renovado nunca aterrissa
  rodaAteMs(definiu, 3000, 500000u);
  assert(nDefinir == 1 && !strcmp(definidoToken, "NOVO"));
  traktauth_passo(505000u);
  traktauth_passo(505010u);
  // contrato novo: NAO reassina para credencial so em memoria — orfa no
  // reinicio. A migracao fica pendente e a fila suspensa; sem purga por
  // divergencia, nada se perde enquanto a credencial nao aterrissa.
  assert(nMigracoesMock == 0);
  assert(arquivoMig[0] != 0);                // prova duravel segue no disco
  printf("ok  gravacao do token falhou: sem reassinatura orfa; fila suspensa e protegida\n");

  // 8. COMPLEMENTAR — FALHA NA PRIMEIRA ESCRITA DA PROVA, PROCESSO NOVO: a
  //    prova nao aterrissa, a renovacao e descartada INTEIRA (a credencial
  //    nova nao persiste nem ativa) e o processo "morre" ali. O arranque
  //    seguinte encontra o disco exatamente como antes: credencial velha e
  //    nenhuma prova — a fila de Salvos continua pertencendo a conta em disco
  //    e nada a torna estranha. Preservar a fila NAO depende de a sessao se
  //    recuperar: se o provedor ja rotacionou o refresh, a sessao exige novo
  //    login, mas os Salvos sobrevivem do mesmo jeito.
  zera();
  snprintf(arquivoTrakt, sizeof arquivoTrakt,
           "MORTO\tcliente-teste\tR1\t%ld\t60\t0", agora - 3600);
  assert(traktauth_carregar() == 1);
  falharGravarMig = 1;
  rodaAteMs(renovou, 3000, 600000u);
  assert(nPostar >= 1);                        // a renovacao saiu
  sleep(1);
  traktauth_passo(605000u);
  // a credencial nova NAO pode ter aterrissado: prova primeiro, sempre
  { char antes[512]; snprintf(antes, sizeof antes, "%s", arquivoTrakt);
    assert(strncmp(antes, "MORTO", 5) == 0); }
  assert(arquivoMig[0] == 0);                  // e nenhuma prova no disco
  // "processo novo" no mesmo armazenamento ficticio
  falharGravarMig = 0;
  { char discoT[512], discoM[8192];            // o esquecer e logout e apaga o
    snprintf(discoT, sizeof discoT, "%s", arquivoTrakt);  // disco — o processo
    snprintf(discoM, sizeof discoM, "%s", arquivoMig);    // novo nao: preserva
    traktauth_esquecer();
    snprintf(arquivoTrakt, sizeof arquivoTrakt, "%s", discoT);
    snprintf(arquivoMig, sizeof arquivoMig, "%s", discoM); }
  assert(traktauth_carregar() == 1);           // arranque com a credencial velha
  assert(arquivoMig[0] == 0);                  // sem prova, sem reassinatura —
  // nada no estado de disco torna os Salvos velhos estranhos: a fila sobrevive
  printf("ok  prova nao gravou: renovacao descartada inteira, fila sobrevive ao processo novo\n");

  printf("traktauth_renov: tudo ok\n");
  return 0;
}
