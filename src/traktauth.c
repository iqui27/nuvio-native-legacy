#include "traktauth.h"
#include "perfisessao.h"
#include "idioma.h"
#include "nuvem.h"
#include "dados.h"
#include "rede.h"
#include "trakt.h"
#include "ilhasalvar.h"
#include "ajustes.h"
#include "diario.h"
#include "provvinculo.h"
#include "sync.h"
#include "sessao.h"
#include "descoberta.h"
#include "js.h"
#include "jsw.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <stdatomic.h>
#include "credfio.h"
#include <time.h>

// O VINCULO E POR PERFIL: trakt-p<N>.txt e trakt-fluxo-p<N>.txt.
//
// Ate aqui era UM trakt.txt por aparelho, e o perfil 2 de uma conta usava o
// Trakt do perfil 1 — watchlist, "continuar assistindo", historico, tudo.
// Relato do dono na C9 (conta com 2 perfis): "o perfil 2 mostra o mesmo Trakt
// do 1", com "[trakt] vinculo desta TV mantido" no log logo depois da troca. O
// app oficial guarda as credenciais de provedor por perfil
// (sync_pull_provider_credentials leva p_profile_id), e este arquivo passa a
// dizer o mesmo.
//
// MIGRACAO DO trakt.txt ANTIGO: ele e do PERFIL 1, e so dele. Antes dos perfis
// o app sincronizava sempre o perfil 1 (perfis.h), entao quem vinculou o Trakt
// nesta TV vinculou o perfil 1. Ele e RENOMEADO para trakt-p1.txt na primeira
// leitura (ver migrarLegado) e nao e copiado para nenhum outro perfil — copiar
// seria recriar exatamente o vazamento que esta separacao existe para fechar.
// Se o perfil 1 ja tem arquivo proprio, o antigo esta velho e so e apagado. O
// mesmo vale para o pedido pendente (trakt-fluxo.txt).
#define TRA_ARQ_LEGADO   "trakt.txt"
#define TRA_FLUXO_LEGADO "trakt-fluxo.txt"
#define TRA_ARQ_FMT      "trakt-p%d.txt"
#define TRA_FLUXO_FMT    "trakt-fluxo-p%d.txt"
// Quantos perfis o logout varre. Mesmo teto de fontepref/buscasrec (o dobro
// de CONTA_PERFIL_MAX): dados_apagar em arquivo que nao existe custa nada.
#define TRA_PERFIS 16
#define TRA_BASE "https://api.trakt.tv"
// Quando o Trakt nao manda `interval`, 5s e o que a documentacao dele sugere.
#define TRA_POLL_PADRAO 5000u

static _Atomic TraEstado estado = TRA_PARADO;
static char deviceCode[128];
static char userCode[32];
static char url[160];
static char erro[200];
static char token[300], refresh[300];
// 1 quando o carregar achou o access token vencido no papel mas com refresh
// valido: a renovacao sai no primeiro passo, sem esperar o primeiro 401 e sem
// gastar as chamadas do ciclo de descoberta com uma credencial morta.
static int renovacaoPend, desconectado;
static unsigned pollMs = TRA_POLL_PADRAO;
static unsigned proximoPoll, comecouMs, limiteMs;
static unsigned esperaMs, retomarEm, recuoMs = TRA_POLL_PADRAO;
static int esperaArmada;
static unsigned pollsPendentes;
// Prazo em RELOGIO DE PAREDE, nao em ticks: o pedido tem de sobreviver a um
// reinicio do app, e SDL_GetTicks zera junto com o processo.
static long expiraEm;

static pthread_t fio;
static int fioVivo;
static atomic_int fioPronto;
// Um único fio por vez. Voltar invalida o pedido/poll desse código, mesmo
// se outro OK chegar antes da resposta. A renovação não usa esta marca.
static int codigoCancelado;

// DE QUEM E O ESTADO ACIMA. `perfil` escolhe os arquivos; `geracao` sobe a
// cada troca de perfil. Um fio que saiu antes da troca (poll do codigo,
// renovacao) volta com a resposta do perfil ANTERIOR: publicar nas variaveis
// daqui entregaria o token do 1 ao 2 — o mesmo vazamento, so que por corrida.
// O fio leva a geracao e o perfil de quando saiu, compara sob a trava e, se
// mudou, grava o resultado no arquivo do perfil dele sem tocar no estado vivo.
// Gravar e nao descartar porque a renovacao ROTACIONA o refresh: jogar fora a
// resposta mataria o vinculo do perfil anterior.
static int perfil = 1;
static unsigned geracao;
static unsigned geracaoLogout;
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
// Copiados no fio principal por soltar(), antes do pthread_create: o fio nao
// le `refresh`/`deviceCode` vivos, que a troca de perfil zera.
static unsigned gerFio;
static int perfilFio;
static char accessFio[300], refreshFio[300], deviceCodeFio[128];
static char origemRefreshFio[PROV_VINCULO_TAM], vinculoRefreshFio[PROV_VINCULO_TAM];
// 1 quando o fio acabou de conseguir o token e o laco principal ainda nao o
// aplicou. Aplicar dentro do fio mexeria em trakt.c enquanto a UI le dele.
static int tokenNovo;
static int tokenNovoLer(void) { return __atomic_load_n(&tokenNovo, __ATOMIC_ACQUIRE); }
static void tokenNovoEscrever(int v) { __atomic_store_n(&tokenNovo, v, __ATOMIC_RELEASE); }
static int tokenNovoPareamento;
static char notaVinculo[PROV_VINCULO_TAM];
static char notaEpocaLegada[PROV_EPOCA_TAM];
static int notaRenovavel;
static long criadoEm, expiraSeg;   // do token: o web exige os dois na conta
static int  pushGeracaoAtual, pushGeracao; // geracao do token (a cada vinculo) e a do push no ar
static int  pushPendente;          // a conta ainda nao tem este token (push falhou ou nunca saiu)

// Os arquivos por perfil pertencem a conta Nuvio que iniciou o fluxo. Uma
// resposta pode sobreviver a troca de perfil, mas nunca ao logout/login.
// A copia local nao renova o JWT nem faz rede no fio principal.
extern int sessao_identidade_local_copiar(char *, size_t, char *, size_t) NV_PERFIL_OPCIONAL;
extern const char *sessao_usuario(void) NV_PERFIL_OPCIONAL;
static char usuarioFio[80], usuarioEstado[80];
static void usuarioCopiar(char dst[80]) {
  char jwt[3000];
  dst[0] = 0;
  if (sessao_identidade_local_copiar) {
    sessao_identidade_local_copiar(dst, 80, jwt, sizeof jwt);
    memset(jwt, 0, sizeof jwt);
  } else if (sessao_usuario) snprintf(dst, 80, "%s", sessao_usuario());
}
static int mesmaConta(const char *usuario) {
  char atual[80];
  usuarioCopiar(atual);
  return !strcmp(usuario, atual);
}

// Uma resposta 2xx do grant refresh_token e a unica prova local de continuidade
// do vinculo: o refresh usado pertence aquela autorizacao. Guardamos o par de
// access tokens (velho -> novo) para o laco principal reassinar a fila antes de
// ativar a credencial nova. Autorizacao nova por device code e credencial vinda
// de sync NAO entram aqui: elas podem ser outra conta.
// Migracao de reassinatura de Salvos DURAVEL: uma linha "antiga<TAB>nova" por
// renovacao comprovada ainda nao consumida. Sem este arquivo, uma queda entre
// a gravacao do par rotacionado e a reassinatura deixava a fila assinada com
// a credencial velha — e o dreno a purgava como conta estranha no arranque.
#define TRA_MIG_FMT "trakt-mig-p%d.txt"
static void migracaoSha256(const char *segredo, char out[65]) {
  Sha s;
  unsigned char dig[32];
  sha_ini(&s);
  sha_add(&s, (const unsigned char *)segredo, strlen(segredo));
  sha_fim(&s, dig);
  hex(dig, 32, out);
  memset(dig, 0, sizeof dig);
  memset(&s, 0, sizeof s);
}

#define TRA_MIGRACOES_MAX 4
// So ASSINATURAS (SHA-256 hex) das credenciais: o duravel nao duplica segredo
// em texto claro — sao os mesmos identificadores que a fila de Salvos persiste.
typedef struct {
  int perfil;
  char antiga[65], nova[65];
} RenovacaoMigracao;
static RenovacaoMigracao migracoes[TRA_MIGRACOES_MAX];
static int nMigracoes;

// Espelho em disco da fila em memoria, por perfil. Reescrita atomica pelo
// dados_gravar de sempre; falha so faz a migracao continuar volatil — o
// consumo verifica o pareamento com a credencial em disco antes de reassinar.
// Chamada somente com `trava` presa.
static int gravarMigracoesPerfilTravado(int p) {
  char buf[4 * 620 + 1];
  int n = 0;
  buf[0] = 0;
  for (int i = 0; i < nMigracoes; i++) {
    if (migracoes[i].perfil != p) continue;
    if (strpbrk(migracoes[i].antiga, "\t\r\n") || strpbrk(migracoes[i].nova, "\t\r\n")) continue;
    int w = snprintf(buf + n, sizeof buf - (size_t)n, "%s\t%s\n",
                     migracoes[i].antiga, migracoes[i].nova);
    if (w < 0 || (size_t)w >= sizeof buf - (size_t)n) break;
    n += w;
  }
  { char nome[40]; snprintf(nome, sizeof nome, TRA_MIG_FMT, p);
    if (n) return dados_gravar(nome, buf);
    dados_apagar(nome);
    return 1; }
}

// Carrega as migracoes duraveis do perfil para a memoria, sem duplicar as que
// ja estao na fila. Roda no caminho que relê a credencial do perfil.
// Chamada somente com `trava` presa.
static void carregarMigracoesPerfilTravado(int p) {
  char nome[40]; snprintf(nome, sizeof nome, TRA_MIG_FMT, p);
  char *b = dados_ler(nome);
  if (!b) return;
  char *save = NULL;
  for (char *linha = strtok_r(b, "\n", &save); linha; linha = strtok_r(NULL, "\n", &save)) {
    char *tab = strchr(linha, '\t');
    if (!tab) continue;
    *tab = 0;
    const char *antiga = linha, *nova = tab + 1;
    if (!antiga[0] || !nova[0]) continue;
    int achou = 0;
    for (int i = 0; i < nMigracoes; i++)
      if (migracoes[i].perfil == p && !strcmp(migracoes[i].antiga, antiga) &&
          !strcmp(migracoes[i].nova, nova)) { achou = 1; break; }
    if (achou || nMigracoes >= TRA_MIGRACOES_MAX) continue;
    if (strlen(antiga) != 64 || strlen(nova) != 64 ||
        strspn(antiga, "0123456789abcdef") != 64 || strspn(nova, "0123456789abcdef") != 64)
      continue;   // formato antigo com credencial crua ou linha corrupta: nao reassina
    migracoes[nMigracoes].perfil = p;
    snprintf(migracoes[nMigracoes].antiga, sizeof migracoes[nMigracoes].antiga, "%s", antiga);
    snprintf(migracoes[nMigracoes].nova, sizeof migracoes[nMigracoes].nova, "%s", nova);
    nMigracoes++;
  }
  free(b);
}

// Chamada somente com `trava` presa, no fio de renovacao.
static int enfileirarMigracaoRenovacao(int p, const char *antiga, const char *nova) {
  if (p <= 0 || !antiga || !antiga[0] || !nova || !nova[0]) return 0;
  { char ha[65], hn[65];
    migracaoSha256(antiga, ha);
    migracaoSha256(nova, hn);
    for (int i = 0; i < nMigracoes; i++)
      if (migracoes[i].perfil == p && !strcmp(migracoes[i].antiga, ha) &&
          !strcmp(migracoes[i].nova, hn)) {
        memset(ha, 0, sizeof ha); memset(hn, 0, sizeof hn);
        return 1;
      }
    // Cadeia de renovacoes: se ja existe migracao pendente cuja credencial
    // nova e a ANTIGA desta (A->B seguida de B->C antes da reassinatura),
    // as duas colapsam numa so A->C — os envios ainda assinados com a
    // credencial original alcancam a conta final. Sem o colapso, a primeira
    // seria descartada como obsoleta e a fila morreria no dreno.
    for (int i = 0; i < nMigracoes; i++)
      if (migracoes[i].perfil == p && !strcmp(migracoes[i].nova, ha)) {
        snprintf(migracoes[i].nova, sizeof migracoes[i].nova, "%s", hn);
        int okC = gravarMigracoesPerfilTravado(p);
        printf("[trakt] cadeia de renovacoes do perfil %d colapsada numa unica reassinatura\n", p);
        memset(ha, 0, sizeof ha); memset(hn, 0, sizeof hn);
        return okC;
      }
    memset(ha, 0, sizeof ha); memset(hn, 0, sizeof hn); }
  if (nMigracoes >= TRA_MIGRACOES_MAX) {
    printf("[trakt] renovacao preservada, mas a fila de reassinatura esta cheia; envios antigos nao serao presumidos\n");
    fflush(stdout);
    return 0;
  }
  migracoes[nMigracoes].perfil = p;
  migracaoSha256(antiga, migracoes[nMigracoes].antiga);
  migracaoSha256(nova, migracoes[nMigracoes].nova);
  nMigracoes++;
  // A prova so conta se aterrissou no disco: memoria sozinha nao sobrevive a
  // queda e a fila morreria no arranque seguinte.
  if (!gravarMigracoesPerfilTravado(p)) {
    nMigracoes--;
    memset(&migracoes[nMigracoes], 0, sizeof migracoes[nMigracoes]);
    return 0;
  }
  return 1;
}

static void descartarMigracoesRenovacaoTravado(void) {
  int perfis[TRA_PERFIS + 1], nP = 0;
  for (int i = 0; i < nMigracoes; i++) {
    int achou = 0;
    for (int j = 0; j < nP; j++) if (perfis[j] == migracoes[i].perfil) achou = 1;
    if (!achou && nP < TRA_PERFIS) perfis[nP++] = migracoes[i].perfil;
  }
  memset(migracoes, 0, sizeof migracoes);
  nMigracoes = 0;
  // Autorizacao nova pode ser outra conta: o duravel tambem morre, senao uma
  // reassinatura da encarnacao anterior renasceria no arranque seguinte.
  for (int j = 0; j < nP; j++) {
    char nome[40]; snprintf(nome, sizeof nome, TRA_MIG_FMT, perfis[j]);
    dados_apagar(nome);
  }
}

static void descartarMigracoesRenovacao(void) {
  pthread_mutex_lock(&trava);
  descartarMigracoesRenovacaoTravado();
  pthread_mutex_unlock(&trava);
}

// Roda no laco principal. A fila de Salvos nao e segura para mexer no fio de
// rede; por isso a resposta do refresh so marca a migracao, e este caminho a
// aplica antes de `trakt_definir` ligar a credencial nova. A decisao fica sob
// a mesma trava do fio: uma renovacao do perfil ativo cuja ativacao ainda esta
// pendente nao pode ser aplicada cedo demais; migracao de outro perfil pode,
// porque aquele perfil nao esta drenando.
static void aplicarMigracoesRenovacao(const char *ativacaoNova) {
  RenovacaoMigracao copia[TRA_MIGRACOES_MAX], restantes[TRA_MIGRACOES_MAX];
  int n = 0, nRestantes = 0;
  int provada[TRA_MIGRACOES_MAX];
  char ativacaoHash[65] = {0};
  if (ativacaoNova) migracaoSha256(ativacaoNova, ativacaoHash);
  pthread_mutex_lock(&trava);
  for (int i = 0; i < nMigracoes; i++) {
    if (tokenNovoLer() && migracoes[i].perfil == perfil) {
      restantes[nRestantes++] = migracoes[i];
    } else if (!ativacaoNova || migracoes[i].perfil != perfil ||
               !strcmp(migracoes[i].nova, ativacaoHash)) {
      copia[n] = migracoes[i];
      // O pareamento e SEMPRE pela credencial em disco: reassinar para uma
      // credencial que so existe em memoria cria pendencias orfas no reinicio.
      // Sem purga por divergencia, esperar nao perde nada — o item fica
      // suspenso ate a credencial aterrissar.
      provada[n] = 0;
      n++;
    } else {
      printf("[trakt] reassinatura de Salvos descartada: a ativacao nao e a renovacao que provou continuidade\n");
    }
  }
  memcpy(migracoes, restantes, sizeof restantes);
  nMigracoes = nRestantes;
  pthread_mutex_unlock(&trava);
  int perfisTocados[TRA_PERFIS + 1], nTocados = 0;
  int reter[TRA_MIGRACOES_MAX], nReter = 0;
  // Recuo para a tentativa preservada nao martelar um disco quebrado a cada
  // quadro: depois de uma falha de gravacao, nova tentativa so 5 s depois.
  static long ultimaFalhaMigracao;
  long agoraS = (long)time(NULL);
  for (int i = 0; i < n; i++) {
    // Salvaguarda do duravel: a reassinatura so vale se a credencial nova e a
    // que esta em disco para aquele perfil — comparacao por hash, sem copiar
    // segredo. Uma gravacao de credencial que falhou depois da migracao
    // duravel (ou um pareamento refeito) deixa o par obsoleto.
    char tokDisco[300], hashDisco[65];
    int pareado = provada[i], cedo = 0;
    if (!pareado && traktauth_token_de(copia[i].perfil, tokDisco, sizeof tokDisco)) {
      migracaoSha256(tokDisco, hashDisco);
      pareado = !strcmp(hashDisco, copia[i].nova);
      // O disco ainda tem a credencial ANTIGA: a migracao duravel e escrita
      // antes da credencial no fio, e o passo pode correr nesse meio. Nao e
      // par obsoleto — espera a gravacao da credencial aterrissar.
      cedo = !strcmp(hashDisco, copia[i].antiga);
      memset(tokDisco, 0, sizeof tokDisco);
      memset(hashDisco, 0, sizeof hashDisco);
    } else if (!pareado) {
      cedo = 1;   // sem credencial alguma ainda: idem
    }
    if (!pareado && cedo) {
      reter[nReter++] = i;
    } else if (!pareado) {
      printf("[trakt] reassinatura de Salvos descartada: a credencial em disco nao e a da renovacao (perfil %d)\n",
             copia[i].perfil);
    } else if (ultimaFalhaMigracao && agoraS - ultimaFalhaMigracao < 5) {
      reter[nReter++] = i;   // janela de recuo: preservada para a proxima vez
    } else {
      int migrados = ilhasalvar_remoto_reassinar_hashes(
        copia[i].perfil, AJ_SALVOS_TRAKT, copia[i].antiga, copia[i].nova);
      if (migrados > 0) {
        printf("[trakt] %d envio(s) de Salvos preservado(s) na renovacao do perfil %d\n",
               migrados, copia[i].perfil);
      } else if (migrados < 0) {
        // A fila reassinada nao gravou: a migracao NAO se consome — volta para
        // a memoria e fica no duravel ate a gravacao ter sucesso, senao o
        // arranque seguinte perderia os envios como no achado original.
        printf("[trakt] gravacao da fila reassinada falhou no perfil %d: migracao preservada para nova tentativa\n",
               copia[i].perfil);
        reter[nReter++] = i;
        ultimaFalhaMigracao = agoraS;
      }
    }
    fflush(stdout);
    // Retencao pura nao muda nem memoria nem disco — regravar aqui seria um
    // fsync identico por quadro na thread de UI. So perfis com consumo ou
    // descarte real divergem do arquivo e precisam de sincronia.
    int retido = 0;
    for (int j = 0; j < nReter; j++) if (reter[j] == i) retido = 1;
    if (!retido) {
      int achou = 0;
      for (int j = 0; j < nTocados; j++) if (perfisTocados[j] == copia[i].perfil) achou = 1;
      if (!achou && nTocados < TRA_PERFIS) perfisTocados[nTocados++] = copia[i].perfil;
    }
  }
  pthread_mutex_lock(&trava);
  for (int i = 0; i < nReter; i++) {
    if (nMigracoes < TRA_MIGRACOES_MAX) {
      migracoes[nMigracoes++] = copia[reter[i]];
    }
  }
  for (int j = 0; j < nTocados; j++) gravarMigracoesPerfilTravado(perfisTocados[j]);
  pthread_mutex_unlock(&trava);
  memset(copia, 0, sizeof copia);
}

// The worker records a delay; the frame loop starts it after the response.
static void esperar429(int segundos) {
  unsigned ms = segundos > 0 ? (unsigned)(segundos > 2147483 ? 2147483 : segundos) * 1000u : 0;
  if (recuoMs < pollMs) recuoMs = pollMs;
  if (recuoMs < 60000u) recuoMs *= 2;
  if (recuoMs > 60000u) recuoMs = 60000u;
  esperaMs = ms > recuoMs ? ms : recuoMs;
  if (estado == TRA_AGUARDANDO && expiraEm) {
    long restante = expiraEm - (long)time(NULL);
    unsigned teto = restante > 0 ? (unsigned)restante * 1000u : 1u;
    if (esperaMs > teto) esperaMs = teto;
  }
  printf("[trakt] HTTP 429; espera %u ms\n", esperaMs);
  fflush(stdout);
}

static char *postar(const char *caminho, const char *corpo, int *status, int *retry) {
  char completo[300];
  const char *cab[2];
  snprintf(completo, sizeof completo, "%s%s", TRA_BASE, caminho);
  // O Trakt exige o cabecalho de versao da API; sem ele responde 412.
  cab[0] = "trakt-api-version: 2";
  cab[1] = NULL;
  return rede_postar_st_retry(completo, 20, cab, corpo, status, retry);
}

// ---------------------------------------------------------------- disco

// O PEDIDO PENDENTE vai para o disco. Sem isto o codigo do dispositivo vivia so
// na memoria: bastava o app reiniciar — ou o proprio deploy — para a
// autorizacao feita no celular nao ter mais ninguem perguntando por ela. Foi
// exatamente o que aconteceu: o dono autorizou e o app "nao atualizou", porque
// a instancia que tinha pedido o codigo ja nao existia. O app web guarda o
// mesmo estado (TraktAuthStore.saveDeviceFlow).
// O NOME VOLTA POR VALOR, e nao num buffer estatico: os fios de poll e de
// renovacao montam o nome do arquivo do perfil DELES enquanto o laco principal
// monta o do perfil novo. Um buffer compartilhado podia trocar um pelo outro
// no meio — gravar o token do 1 em trakt-p2.txt, que e o defeito inteiro.
typedef struct { char s[40]; } TraNome;
static TraNome arqToken(int p) {
  TraNome n;
  snprintf(n.s, sizeof n.s, TRA_ARQ_FMT, p);
  return n;
}
static TraNome arqFluxo(int p) {
  TraNome n;
  snprintf(n.s, sizeof n.s, TRA_FLUXO_FMT, p);
  return n;
}


static void gravarFluxo(void) {
  char buf[600];
  snprintf(buf, sizeof buf, "%s\t%s\t%s\t%ld\n", deviceCode, userCode, url, expiraEm);
  dados_gravar(arqFluxo(perfil).s, buf);
}

static void esquecerFluxo(void) {
  deviceCode[0] = userCode[0] = 0;
  expiraEm = 0;
  dados_apagar(arqFluxo(perfil).s);
}

// Um arquivo antigo vira o do perfil 1 (ver a nota no topo). Idempotente: sem
// o arquivo antigo nao faz nada, e roda a cada carregar.
static void migrarUm(const char *legado, const char *novo) {
  char *b = dados_ler(legado), *ja;
  char alvo[40];
  if (!b) return;
  snprintf(alvo, sizeof alvo, "%s", novo);   // `novo` e temporario de arq*()
  ja = dados_ler(alvo);
  if (ja) {
    free(ja);
    dados_apagar(legado);
    printf("[trakt] %s antigo descartado: o perfil 1 ja tem %s\n", legado, alvo);
  } else if (dados_gravar(alvo, b)) {
    dados_apagar(legado);
    printf("[trakt] %s migrado para %s (so o perfil 1)\n", legado, alvo);
  }
  fflush(stdout);
  free(b);
}
static void migrarLegado(void) {
  migrarUm(TRA_ARQ_LEGADO, arqToken(1).s);
  migrarUm(TRA_FLUXO_LEGADO, arqFluxo(1).s);
}

// O selo confere se o par de tokens ainda é o que recebeu a prova local.
// Nenhum token novo é guardado aqui: o par continua nas colunas 1 e 3.
static void notaSelo(int p, const char *vinculo, const char *tk, const char *rf,
                     char out[PROV_VINCULO_TAM]) {
  char contexto[32];
  snprintf(contexto, sizeof contexto, "trakt-notas-v1/p%d", p);
  const char *campos[] = {contexto, vinculo, nuvem_trakt_cliente(), tk, rf};
  Sha sha;
  unsigned char digest[32];
  sha_ini(&sha);
  for (size_t i = 0; i < sizeof campos / sizeof campos[0]; i++)
    sha_add(&sha, (const unsigned char *)campos[i], strlen(campos[i]) + 1);
  sha_fim(&sha, digest);
  hex(digest, sizeof digest, out);
}

static void separarColunas(char *b, char *col[7]) {
  char *fim = b + strlen(b);
  while (fim > b && (fim[-1] == '\n' || fim[-1] == '\r')) *--fim = 0;
  col[0] = b;
  for (int i = 1; i < 7 && col[i - 1]; i++) {
    col[i] = strchr(col[i - 1], '\t');
    if (col[i]) *col[i]++ = 0;
  }
}

static int notaProvaLer(int p, char *const col[7], char out[PROV_VINCULO_TAM]) {
  const char *prova = col[6];
  out[0] = 0;
  if (!prova || !col[0][0] || strcmp(col[1], nuvem_trakt_cliente()) ||
      strlen(col[0]) >= sizeof token || strlen(col[2]) >= sizeof refresh) return 0;
  // Formato anterior: prova somente o bearer exato, sem atestar o refresh.
  if (prov_epoca_valida(prova)) {
    prov_vinculo("trakt", prova, col[0], col[1], out);
    return -1;
  }
  size_t n = PROV_VINCULO_TAM - 1;
  if (strlen(prova) != 2 * n + 1 || prova[n] != '.' ||
      strspn(prova, "0123456789abcdef") != n) return 0;
  char vinculo[PROV_VINCULO_TAM], selo[PROV_VINCULO_TAM];
  memcpy(vinculo, prova, n);
  vinculo[n] = 0;
  notaSelo(p, vinculo, col[0], col[2], selo);
  if (strcmp(selo, prova + n + 1)) return 0;
  memcpy(out, vinculo, sizeof vinculo);
  return 1;
}

static int gravarLinha(int p, const char *tk, const char *rf, long criado,
                       long expira, int pendente, const char *vinculo) {
  char buf[1024];
  char prova[2 * PROV_VINCULO_TAM] = "";
  // Mesmo formato do art/trakt.txt de antes ("token<TAB>clientId"), para o
  // arquivo continuar legivel por quem ja conhecia o de la. A diferenca e o
  // LUGAR: aqui e a pasta da instalacao, nao o pacote.
  // Colunas 3-6 (refresh, created_at, expires_in, pendente) sao novas: sem o
  // refresh guardado o token nao pode ser reenviado a conta depois de um
  // reinicio, e o push falhado ficava perdido para sempre.
  if (strpbrk(tk, "\t\r\n") || strpbrk(rf, "\t\r\n")) return 0;
  if (prov_epoca_valida(vinculo)) {
    snprintf(prova, sizeof prova, "%s", vinculo);
  } else if (vinculo && vinculo[0]) {
    char selo[PROV_VINCULO_TAM];
    notaSelo(p, vinculo, tk, rf, selo);
    snprintf(prova, sizeof prova, "%s.%s", vinculo, selo);
  }
  int n = snprintf(buf, sizeof buf, "%s\t%s\t%s\t%ld\t%ld\t%d\t%s\n",
                   tk, nuvem_trakt_cliente(), rf, criado, expira, pendente, prova);
  if (n < 0 || (size_t)n >= sizeof buf) return 0;
  return dados_gravar(arqToken(p).s, buf);
}

static int gravar(void) {
  return gravarLinha(perfil, token, refresh, criadoEm, expiraSeg, pushPendente,
                    notaRenovavel ? notaVinculo : notaEpocaLegada);
}

// Zera o que e do perfil em memoria. NAO apaga arquivo nem mexe em trakt.c.
static void zerarEstado(void) {
  token[0] = refresh[0] = url[0] = erro[0] = 0;
  deviceCode[0] = userCode[0] = 0;
  expiraEm = 0;
  criadoEm = expiraSeg = 0;
  pushPendente = 0;
  renovacaoPend = desconectado = 0;
  tokenNovoEscrever(0);
  tokenNovoPareamento = 0;
  notaVinculo[0] = 0;
  notaEpocaLegada[0] = 0;
  notaRenovavel = 0;
  comecouMs = 0;
  pollMs = recuoMs = TRA_POLL_PADRAO;
  esperaMs = retomarEm = proximoPoll = 0;
  esperaArmada = 0;
  estado = TRA_PARADO;
}

static int carregarSemTrava(void) {
  char *b;
  char *col[7] = {0};
  usuarioCopiar(usuarioEstado);
  migrarLegado();
  b = dados_ler(arqToken(perfil).s);
  if (!b) goto fluxo;
  if (!strcmp(b, "!")) { desconectado = 1; free(b); return 0; }
  separarColunas(b, col);
  int prova = notaProvaLer(perfil, col, notaVinculo);
  notaRenovavel = prova > 0;
  snprintf(notaEpocaLegada, sizeof notaEpocaLegada, "%s", prova < 0 ? col[6] : "");
  if (col[2]) snprintf(refresh, sizeof refresh, "%s", col[2]);
  criadoEm  = col[3] ? atol(col[3]) : 0;
  expiraSeg = col[4] ? atol(col[4]) : 0;
  // Arquivo antigo (2 colunas) nao diz se a conta recebeu: assume que nao e
  // tenta uma vez — o servidor responde, e a resposta fica no log.
  pushPendente = col[5] ? atoi(col[5]) : 1;
  if (b[0]) {
    snprintf(token, sizeof token, "%s", b);
    // Vencido no papel: criadoEm+expiraSeg ja passaram. Definir este token faria
    // cada chamada do primeiro ciclo de descoberta sair para a rede e voltar
    // 401 — segundos por chamada, no pool que o resto da home tambem usa. Com
    // refresh na mao a renovacao resolve antes; o passo aplica o token novo e
    // manda remontar as fileiras.
    if (refresh[0] && criadoEm > 0 && expiraSeg > 0 &&
        (long)time(NULL) >= criadoEm + expiraSeg - 300) {
      renovacaoPend = 1;
      printf("[trakt] token vencido no arquivo — renovando antes do 401\n");
    } else {
      trakt_definir_restauracao(token, nuvem_trakt_cliente(), perfil, notaVinculo);
    }
    estado = TRA_LIGADO;
  }
  free(b);
  // Migracoes duraveis deste perfil sobreviveram a quedas: entram na fila em
  // memoria e o passo as consome na ordem certa. Perfis nunca abertos nao
  // correm risco: o dreno so purga a fila do perfil ativo.
  carregarMigracoesPerfilTravado(perfil);
  if (token[0]) return 1;

fluxo:
  // Sem token, mas pode haver um pedido em andamento de antes do reinicio.
  { char *f = dados_ler(arqFluxo(perfil).s);
    if (f) {
      char *c[4] = { f, NULL, NULL, NULL };
      int i;
      for (i = 1; i < 4 && c[i - 1]; i++) {
        c[i] = strchr(c[i - 1], '\t');
        if (c[i]) *c[i]++ = 0;
      }
      { char *fim = f + strlen(f);
        while (fim > f && (fim[-1] == '\n' || fim[-1] == '\r')) *--fim = 0; }
      if (c[3]) {
        long agora = (long)time(NULL);
        long ate = atol(c[3]);
        if (ate > agora + 5) {
          snprintf(deviceCode, sizeof deviceCode, "%s", c[0]);
          snprintf(userCode, sizeof userCode, "%s", c[1]);
          snprintf(url, sizeof url, "%s", c[2]);
          expiraEm = ate;
          estado = TRA_AGUARDANDO;
          printf("[trakt] retomando o pedido pendente (%lds restantes)\n", ate - agora);
        } else {
          dados_apagar(arqFluxo(perfil).s);
        }
      }
      free(f);
    } }
  return 0;
}

int traktauth_carregar(void) {
  pthread_mutex_lock(&trava);
  int ligado = carregarSemTrava();
  pthread_mutex_unlock(&trava);
  return ligado;
}

int traktauth_carregar_perfil(int p) {
  pthread_mutex_lock(&trava);
  perfil = p > 0 ? p : 1;
  geracao++;
  zerarEstado();
  int ligado = carregarSemTrava();
  pthread_mutex_unlock(&trava);
  return ligado;
}

int traktauth_trocar_perfil(int p) {
  int antes;
  if (p <= 0) p = 1;
  if (p == perfil) return 0;
  antes = trakt_ativo() || token[0];
  // A credencial EM USO sai inteira, venha ela deste arquivo ou da conta
  // (sync.c, temTraktRem): descartar zera o token de trakt.c e as tabelas
  // da ultima leitura. O que o perfil novo tiver chega por traktauth_carregar
  // (vinculo local) ou pelo proximo ciclo de sync (credencial da conta dele).
  trakt_descartar_sessao();
  traktauth_carregar_perfil(p);
  printf("[trakt] perfil %d: %s\n", perfil,
         token[0] ? "vinculo deste perfil carregado" : "sem vinculo neste perfil");
  fflush(stdout);
  return antes || trakt_ativo() || token[0];
}

int traktauth_perfil(void) { return perfil; }

int traktauth_token_de(int p, char *tok, size_t tam) {
  char *b, *col[7] = {0};
  long criado, expira;
  int ok = 0;
  if (!tok || tam < 2 || p < 1) return 0;
  tok[0] = 0;
  b = dados_ler(arqToken(p).s);
  if (!b) return 0;
  separarColunas(b, col);
  criado = col[3] ? atol(col[3]) : 0;
  expira = col[4] ? atol(col[4]) : 0;
  if (b[0] && strlen(b) < tam) {
    if (criado > 0 && expira > 0 && (long)time(NULL) >= criado + expira - 60)
      printf("[trakt] perfil %d: token desta TV vencido; a trava nao marca la\n", p);
    else { snprintf(tok, tam, "%s", b); ok = 1; }
  }
  free(b);
  return ok;
}

int traktauth_desconectado(void) { return desconectado; }

void traktauth_desconectar(void) {
  int pRevog;
  pthread_mutex_lock(&trava);
  pRevog = perfil;
  geracao++;
  // Mesmo se o disco recusar o opt-out, este refresh não pode regravar
  // o par de tokens do perfil desconectado.
  if (perfil == perfilFio) origemRefreshFio[0] = vinculoRefreshFio[0] = 0;
  pushGeracaoAtual++;
  descartarMigracoesRenovacaoTravado();
  zerarEstado();
  desconectado = 1;
  dados_gravar(arqToken(perfil).s, "!"); // Persist local opt-out from account sync.
  dados_apagar(arqFluxo(perfil).s);
  pthread_mutex_unlock(&trava);
  // Desconexao so DESTE perfil (o cabecalho documenta): a fila de notas dos
  // demais perfis fica intacta — o vinculo deles continua valendo. Depois
  // descarta a sessao em uso SEM a revogacao ampla de trakt_esquecer (que
  // e o caminho da saida da conta).
  if (diario_provedor_revogar(0, pRevog) < 0)
    printf("[trakt] reenvio de notas isolado: revogacao sem marca confirmada\n");
  trakt_descartar_sessao();
}

void traktauth_esquecer(void) {
  int p;
  if (diario_provedor_revogar(0, -1) < 0)
    printf("[trakt] reenvio de notas isolado: revogacao sem marca confirmada\n");
  pthread_mutex_lock(&trava);
  geracao++;
  geracaoLogout = geracao;
  descartarMigracoesRenovacaoTravado();
  origemRefreshFio[0] = vinculoRefreshFio[0] = 0;
  zerarEstado();
  // LOGOUT: o vinculo de TODOS os perfis sai, e o arquivo antigo tambem. O
  // proximo a entrar comeca no perfil 1 da conta dele (perfis_esquecer), e um
  // trakt-p1.txt que sobrasse seria o Trakt de quem saiu.
  for (p = 0; p <= TRA_PERFIS; p++) {
    dados_apagar(arqToken(p).s);
    dados_apagar(arqFluxo(p).s);
  }
  dados_apagar(TRA_ARQ_LEGADO);
  dados_apagar(TRA_FLUXO_LEGADO);
  perfil = 1;
  pthread_mutex_unlock(&trava);
}

// 1 quando o fio ainda fala pelo perfil em vigor. Chamar com a trava.
static int fioAtual(void) { return gerFio == geracao; }
static int fioDesconectado(void) {
  char *b;
  // Um fio iniciado antes do logout nunca prova continuidade para a conta
  // que entrar depois: mesmo um refresh 2xx fica so no passado do vinculo.
  if (gerFio < geracaoLogout) return 1;
  b = dados_ler(arqToken(perfilFio).s);
  int saiu = !fioAtual() && b && !strcmp(b, "!");
  free(b);
  return saiu;
}

// ---------------------------------------------------------------- fluxo

static void *fioPedir(void *u) {
  Jsw w;
  char *r;
  int st = 0, retry = 0;
  char dc[128] = "", uc[32] = "", vu[160] = "";
  unsigned novoPoll = 0, novoLimite = 600000u;
  (void)u;

  if (!nuvem_trakt_cliente()[0] || !nuvem_trakt_segredo()[0]) {
    // Caso de COMPILACAO, nao do usuario: o pacote saiu sem as chaves do
    // aplicativo. Dizer isso evita a pessoa tentar de novo para sempre.
    pthread_mutex_lock(&trava);
    if (!codigoCancelado && fioAtual() && mesmaConta(usuarioFio)) {
      snprintf(erro, sizeof erro, "pacote sem as chaves do Trakt");
      printf("[trakt] erro: pacote sem chaves\n"); fflush(stdout);
      estado = TRA_ERRO;
    }
    pthread_mutex_unlock(&trava);
    fioPronto = 1;
    return NULL;
  }

  jsw_iniciar(&w);
  jsw_obj_ini(&w);
  jsw_cs(&w, "client_id", nuvem_trakt_cliente());
  jsw_obj_fim(&w);
  r = postar("/oauth/device/code", jsw_texto_final(&w), &st, &retry);
  jsw_livre(&w);

  if (r && st >= 200 && st < 300) {
    const char *fim = r + strlen(r);
    double intervalo, expira;
    js_texto(r, fim, "device_code", dc, sizeof dc);
    js_texto(r, fim, "user_code", uc, sizeof uc);
    js_texto(r, fim, "verification_url", vu, sizeof vu);
    intervalo = js_num(r, fim, "interval", 0);
    expira = js_num(r, fim, "expires_in", 0);
    if (intervalo >= 1.0 && intervalo <= 60.0) novoPoll = (unsigned)(intervalo * 1000.0);
    if (expira > 30.0 && expira < 3600.0) novoLimite = (unsigned)(expira * 1000.0);
  }
  printf("[trakt] pedido de codigo HTTP %d; intervalo %u ms; validade %u ms\n",
         st, novoPoll ? novoPoll : TRA_POLL_PADRAO, novoLimite);
  fflush(stdout);
  pthread_mutex_lock(&trava);
  // Pedido de um perfil que ja nao esta na tela: o codigo nao e mostrado a
  // ninguem, entao nao ha o que guardar.
  if (codigoCancelado || !fioAtual() || !mesmaConta(usuarioFio)) {
    pthread_mutex_unlock(&trava);
    free(r);
    fioPronto = 1;
    return NULL;
  }
  erro[0] = 0;
  snprintf(deviceCode, sizeof deviceCode, "%s", dc);
  snprintf(userCode, sizeof userCode, "%s", uc);
  snprintf(url, sizeof url, "%s", vu);
  if (novoPoll) pollMs = novoPoll;
  limiteMs = novoLimite;
  if (!deviceCode[0] || !userCode[0]) {
    if (st == 429) { esperar429(retry); estado = TRA_PEDINDO; }
    else {
      snprintf(erro, sizeof erro, i18n("nao consegui pedir o codigo ao Trakt (HTTP %d)"), st);
      printf("[trakt] erro ao pedir codigo HTTP %d\n", st); fflush(stdout);
      estado = TRA_ERRO;
    }
  } else {
    if (!url[0]) snprintf(url, sizeof url, "https://trakt.tv/activate");
    expiraEm = (long)time(NULL) + (long)(limiteMs / 1000u);
    gravarFluxo();
    estado = TRA_AGUARDANDO;
  }
  pthread_mutex_unlock(&trava);
  free(r);
  fioPronto = 1;
  return NULL;
}

static void *fioPoll(void *u) {
  Jsw w;
  char *r;
  int st = 0, retry = 0;
  (void)u;

  jsw_iniciar(&w);
  jsw_obj_ini(&w);
  jsw_cs(&w, "code", deviceCodeFio);
  jsw_cs(&w, "client_id", nuvem_trakt_cliente());
  jsw_cs(&w, "client_secret", nuvem_trakt_segredo());
  jsw_obj_fim(&w);
  r = postar("/oauth/device/token", jsw_texto_final(&w), &st, &retry);
  jsw_livre(&w);

  pthread_mutex_lock(&trava);
  if (codigoCancelado || !mesmaConta(usuarioFio)) {
    pthread_mutex_unlock(&trava);
    free(r);
    fioPronto = 1;
    return NULL;
  }
  if (fioDesconectado()) {
    pthread_mutex_unlock(&trava); free(r); fioPronto = 1; return NULL;
  }
  if (!fioAtual()) {
    // O perfil mudou com o poll no ar. Autorizado: o vinculo e do perfil que
    // pediu o codigo, e vai para o arquivo DELE — o perfil em vigor nao ve
    // nada. Qualquer outra resposta e so descartada.
    char t[300], rf[300] = "";
    if (r && st >= 200 && st < 300 &&
        js_texto(r, r + strlen(r), "access_token", t, sizeof t)) {
      js_texto(r, r + strlen(r), "refresh_token", rf, sizeof rf);
      gravarLinha(perfilFio, t, rf,
                  (long)js_num(r, r + strlen(r), "created_at", (double)time(NULL)),
                  (long)js_num(r, r + strlen(r), "expires_in", 86400), 1, "");
      dados_apagar(arqFluxo(perfilFio).s);
      printf("[trakt] autorizacao do perfil %d chegou depois da troca; guardada no arquivo dele\n",
             perfilFio);
    }
    pthread_mutex_unlock(&trava);
    free(r);
    fioPronto = 1;
    return NULL;
  }
  if (st != 400 || pollsPendentes++ % 10u == 0) {
    printf("[trakt] poll HTTP %d\n", st); fflush(stdout);
  }
  if (r && st >= 200 && st < 300) {
    char t[300];
    if (js_texto(r, r + strlen(r), "access_token", t, sizeof t)) {
      snprintf(token, sizeof token, "%s", t);
      // O refresh vai junto para a conta: sem ele, o vinculo morre no dia em
      // que o access token vencer e o app web nao teria como renovar.
      if (!js_texto(r, r + strlen(r), "refresh_token", refresh, sizeof refresh))
        refresh[0] = 0;
      // O web guarda created_at e expires_in na conta e e por eles que decide
      // renovar. Sem os dois o servidor recusa a linha (HTTP 400) e o vinculo
      // fica so nesta TV.
      criadoEm  = (long)js_num(r, r + strlen(r), "created_at", (double)time(NULL));
      expiraSeg = (long)js_num(r, r + strlen(r), "expires_in", 86400);
      tokenNovoEscrever(1);
      tokenNovoPareamento = 1;
      esquecerFluxo();
      printf("[trakt] autorizado\n"); fflush(stdout);
      estado = TRA_LIGADO;
    } else {
      snprintf(erro, sizeof erro, "o Trakt respondeu sem token");
      estado = TRA_ERRO;
    }
  } else if (st == 400) {
    recuoMs = TRA_POLL_PADRAO;
    /* ainda nao autorizado: seguir perguntando */
  } else if (st == 429) {
    esperar429(retry);
  } else if (st == 409) {
    snprintf(erro, sizeof erro, "este código já foi usado");
    estado = TRA_ERRO;
  } else if (st == 410) {
    snprintf(erro, sizeof erro, "o código expirou");
    estado = TRA_ERRO;
  } else if (st == 418) {
    snprintf(erro, sizeof erro, "autorizacao negada no Trakt");
    estado = TRA_ERRO;
  } else if (st) {
    snprintf(erro, sizeof erro, i18n("falha ao trocar o codigo (HTTP %d)"), st);
    estado = TRA_ERRO;
  }
  if (estado == TRA_ERRO) {
    esquecerFluxo();   // um erro terminal também encerra a retomada no disco
    printf("[trakt] erro no poll HTTP %d: %s\n", st, erro); fflush(stdout);
  }
  pthread_mutex_unlock(&trava);
  free(r);
  fioPronto = 1;
  return NULL;
}

// Manda o token para a CONTA, para os outros aparelhos da pessoa herdarem o
// vinculo. A forma do credential_json e a do app web (credentialJsonFromState):
// access_token, refresh_token, token_type, created_at, expires_in.
static void empurrarParaConta(void) {
  Jsw c;
  if (!token[0] || !sessao_logada() || !mesmaConta(usuarioEstado)) return;
  jsw_iniciar(&c);
  jsw_obj_ini(&c);
  jsw_cs(&c, "access_token", token);
  if (refresh[0]) jsw_cs(&c, "refresh_token", refresh);
  jsw_cs(&c, "token_type", "bearer");
  jsw_ci(&c, "created_at", (int)(criadoEm ? criadoEm : (long)time(NULL)));
  jsw_ci(&c, "expires_in", (int)(expiraSeg > 0 ? expiraSeg : 86400));
  jsw_obj_fim(&c);
  // Fora do laco (#203): rede sincrona aqui travava o quadro. O resultado volta
  // por credfio_resultado, lido em traktauth_passo.
  // Recusa 4xx tambem encerra a pendencia: este servidor nao aceita "trakt"
  // (400 22023, igual ao que o web ve) e insistir a cada ciclo seria ruido.
  // O vinculo continua valendo nesta TV, guardado em disco.
  if (credfio_iniciar("trakt", jsw_texto_final(&c))) pushGeracao = pushGeracaoAtual;
  jsw_livre(&c);
}

// RENOVAR PELO REFRESH TOKEN. O refresh sempre foi GRAVADO (coluna 3 do
// trakt.txt) mas nunca usado — um access token vencido ficava para sempre,
// e a tela dizia "conectado" com tudo voltando 401. grant_type padrao OAuth;
// o Trakt responde com um refresh NOVO (rotacao), que vai junto para a conta.
static int refreshOrigemEmDisco(int *comProva) {
  char *b = dados_ler(arqToken(perfilFio).s);
  int mesma = 0;
  *comProva = 0;
  if (b) {
    char *col[7] = {0}, origem[PROV_VINCULO_TAM], prova[PROV_VINCULO_TAM];
    separarColunas(b, col);
    if (col[2] && !strcmp(col[1], nuvem_trakt_cliente())) {
      notaSelo(perfilFio, "", col[0], col[2], origem);
      mesma = !strcmp(origem, origemRefreshFio);
      *comProva = mesma && vinculoRefreshFio[0] &&
                  notaProvaLer(perfilFio, col, prova) > 0 && !strcmp(prova, vinculoRefreshFio);
    }
    free(b);
  }
  return mesma;
}

static void *fioRenovar(void *u) {
  Jsw w;
  char *r;
  int st = 0, retry = 0;
  (void)u;
  jsw_iniciar(&w);
  jsw_obj_ini(&w);
  jsw_cs(&w, "refresh_token", refreshFio);
  jsw_cs(&w, "client_id", nuvem_trakt_cliente());
  jsw_cs(&w, "client_secret", nuvem_trakt_segredo());
  jsw_cs(&w, "redirect_uri", "urn:ietf:wg:oauth:2.0:oob");
  jsw_cs(&w, "grant_type", "refresh_token");
  jsw_obj_fim(&w);
  r = postar("/oauth/token", jsw_texto_final(&w), &st, &retry);
  jsw_livre(&w);

  pthread_mutex_lock(&trava);
  if (!mesmaConta(usuarioFio)) {
    pthread_mutex_unlock(&trava);
    free(r);
    fioPronto = 1;
    return NULL;
  }
  if (fioDesconectado()) {
    pthread_mutex_unlock(&trava); free(r); fioPronto = 1; return NULL;
  }
  if (r && st >= 200 && st < 300) {
    char t[300], rf[300] = "";
    const char *fim = r + strlen(r);
    if (js_texto(r, fim, "access_token", t, sizeof t) && t[0]) {
      int comProva, mesmaOrigem = refreshOrigemEmDisco(&comProva);
      int atual = fioAtual();
      if (!atual && perfil == perfilFio && mesmaOrigem) {
        // Ida e volta ao perfil enquanto o refresh estava no transporte.
        char origem[PROV_VINCULO_TAM];
        notaSelo(perfil, "", token, refresh, origem);
        atual = !strcmp(origem, origemRefreshFio);
      }
      // Uma origem comprovada não pode ser sobrescrita se o par mudou no
      // disco. Uma credencial sem prova ainda pode se renovar normalmente.
      if (mesmaOrigem || (atual && !vinculoRefreshFio[0])) {
        js_texto(r, fim, "refresh_token", rf, sizeof rf);
        long criado = (long)js_num(r, fim, "created_at", (double)time(NULL));
        long expira = (long)js_num(r, fim, "expires_in", 86400);
        // A resposta 2xx do grant refresh_token prova continuidade do vinculo:
        // o par de access tokens (velho -> novo) reassina a fila de Salvos.
        // A migracao vai para o disco ANTES da credencial: uma queda no meio
        // deixa prova duravel da continuidade, e o consumo confere o pareamento.
        int provaDuravel = enfileirarMigracaoRenovacao(perfilFio, accessFio, t);
        // Ordem dura: prova ANTES da credencial — se a prova nao aterrissou no
        // disco, a credencial nova NAO se persiste nem ativa. Sem isso uma
        // queda depois da gravacao da credencial deixaria o arranque com
        // token novo e sem prova: a fila de Salvos assinada com a velha seria
        // purgada como estranha. A renovacao perdida sai de novo no passo
        // seguinte — e a fila continua pertencendo a conta em disco.
        if (!provaDuravel) {
          printf("[trakt] prova de continuidade nao gravou; renovacao descartada sem tocar em nada\n");
          fflush(stdout);
          pthread_mutex_unlock(&trava); free(r); fioPronto = 1; return NULL;
        }
        // Persiste no perfil de origem mesmo se a UI ainda não consumiu a
        // resposta. Uma troca de perfil ou queda nesse intervalo é segura.
        int salvo = gravarLinha(perfilFio, t, rf, criado, expira, 1,
                                comProva ? vinculoRefreshFio : NULL);
        if (atual && estado != TRA_PEDINDO && estado != TRA_AGUARDANDO) {
          snprintf(token, sizeof token, "%s", t);
          snprintf(refresh, sizeof refresh, "%s", rf);
          criadoEm = criado;
          expiraSeg = expira;
          notaRenovavel = salvo && comProva;
          snprintf(notaVinculo, sizeof notaVinculo, "%s", notaRenovavel ? vinculoRefreshFio : "");
          notaEpocaLegada[0] = 0;
          tokenNovoEscrever(1);
          tokenNovoPareamento = 0;
          estado = TRA_LIGADO;
          printf("[trakt] credencial renovada pelo refresh token\n");
        } else if (salvo) {
          printf("[trakt] renovacao guardada no perfil de origem %d\n", perfilFio);
        }
      }
    } else if (fioAtual()) {
      snprintf(erro, sizeof erro, "a renovacao veio sem token");
      estado = TRA_INVALIDO; trakt_sessao_morta();
    }
  } else if (fioAtual() && st == 429) {
    esperar429(retry);
  } else if (fioAtual() && (st == 400 || st == 401 || st == 403 || st == 404)) {
    // invalid_grant: o refresh tambem morreu — so re-pareando.
    snprintf(erro, sizeof erro, "%s",
             i18n("a sessão do Trakt expirou — conecte de novo"));
    estado = TRA_INVALIDO; trakt_sessao_morta();
  }
  // Falha de TRANSPORTE (st==0): estado nao muda; traktauth_passo tenta de
  // novo, porque uma TV sem rede por um minuto nao e sessao morta.
  pthread_mutex_unlock(&trava);
  free(r);
  fioPronto = 1;
  return NULL;
}

static void soltar(void *(*rotina)(void *)) {
  if (fioVivo) return;
  codigoCancelado = 0;
  usuarioCopiar(usuarioFio);
  if (strcmp(usuarioFio, usuarioEstado)) return;
  fioPronto = 0;
  gerFio = geracao;
  perfilFio = perfil;
  snprintf(accessFio, sizeof accessFio, "%s", token);
  snprintf(refreshFio, sizeof refreshFio, "%s", refresh);
  if (rotina == fioRenovar) {
    notaSelo(perfil, "", token, refresh, origemRefreshFio);
    snprintf(vinculoRefreshFio, sizeof vinculoRefreshFio, "%s", notaRenovavel ? notaVinculo : "");
  }
  snprintf(deviceCodeFio, sizeof deviceCodeFio, "%s", deviceCode);
  if (pthread_create(&fio, NULL, rotina, NULL) == 0) { pthread_detach(fio); fioVivo = 1; }
  else {
    snprintf(erro, sizeof erro, "sem fio para falar com o Trakt");
    printf("[trakt] erro: sem fio\n"); fflush(stdout);
    estado = TRA_ERRO;
  }
}

void traktauth_comecar(void) {
  if (estado == TRA_PEDINDO || estado == TRA_AGUARDANDO) return;
  usuarioCopiar(usuarioEstado);
  erro[0] = 0;
  comecouMs = 0;
  pollMs = TRA_POLL_PADRAO;
  pollsPendentes = 0;
  estado = TRA_PEDINDO;
  if (!esperaMs && !esperaArmada) soltar(fioPedir);
}

void traktauth_passo(unsigned agoraMs) {
  // Inclui tokenNovo e o resultado de um push que esperavam o proximo quadro.
  // Logout nao pode fazer esses caminhos recriarem o arquivo apagado.
  if (!mesmaConta(usuarioEstado)) {
    descartarMigracoesRenovacao();
    if (fioVivo && fioPronto) { fioVivo = 0; fioPronto = 0; }
    return;
  }
  // Com tokenNovo pendente, esperar o bloco de ativacao: reassinar antes sem
  // trocar a credencial abriria uma janela em que a fila nova parece estranha
  // a conta antiga ainda ativa. Sem token novo (renovacao de outro perfil),
  // aplicar ja e seguro porque aquele perfil nao esta drenando.
  aplicarMigracoesRenovacao(NULL);
  { int res;   // resultado do push de credencial que saiu em fio proprio (#203)
    if (credfio_resultado("trakt", &res) && res != 0) {
      pthread_mutex_lock(&trava);
      // A renovacao persiste o token antes de avancar a geracao na ativacao.
      if (!tokenNovoLer() && pushGeracao == pushGeracaoAtual) {
        pushPendente = 0; gravar();
      }
      pthread_mutex_unlock(&trava);
    } }
  if (fioVivo && fioPronto) { fioVivo = 0; fioPronto = 0; }
  if (fioVivo) return;
  if (estado == TRA_AGUARDANDO && expiraEm && (long)time(NULL) >= expiraEm) {
    snprintf(erro, sizeof erro, "o código expirou");
    printf("[trakt] erro: codigo expirou\n"); fflush(stdout);
    esquecerFluxo();
    esperaMs = 0; esperaArmada = 0;
    estado = TRA_ERRO;
    return;
  }
  if (esperaMs) {
    retomarEm = agoraMs + esperaMs;
    esperaMs = 0; esperaArmada = 1;
  }
  if (esperaArmada) {
    if ((int)(agoraMs - retomarEm) < 0) return;
    esperaArmada = 0;
  }
  // PEDINDO sem fio no ar: o pedido foi feito enquanto um fio do perfil
  // anterior ainda respondia, e soltar() recusou. Sai agora.
  if (estado == TRA_PEDINDO) { soltar(fioPedir); return; }

  // 401 NA SESSAO: a rede marcou a credencial como recusada. Com refresh
  // guardado, renova — uma tentativa por minuto, porque falha de transporte
  // nao derruba o estado. Sem refresh (credencial do pacote ou vinda da conta
  // sem ele), nao ha caminho: o estado cai para INVALIDO e a tela finalmente
  // diz a verdade ("expirou", nao "conectado").
  //
  // A guarda nao e `estado == TRA_LIGADO`: um token carregado do pacote deixa
  // o estado em PARADO com trakt_ativo() ligado, e era justamente esse o caso
  // que mostrava "conectado" com tudo falhando.
  if (!tokenNovo && ((trakt_recusada() && trakt_ativo()) || renovacaoPend) &&
      estado != TRA_PEDINDO && estado != TRA_AGUARDANDO &&
      estado != TRA_INVALIDO) {
    // ultimaRenovacao==0 e "nunca tentei", nao "tentei no instante zero" —
    // sem este caso um 401 no primeiro minuto de app so renovava depois dos
    // 60 s de uptime, que era o "demora para o Trakt aparecer".
    static unsigned ultimaRenovacao;
    if (refresh[0]) {
      if (!ultimaRenovacao || agoraMs - ultimaRenovacao > 60000u) {
        ultimaRenovacao = agoraMs;
        soltar(fioRenovar);
        if (fioVivo) return;
      }
    } else {
      snprintf(erro, sizeof erro, "%s",
               i18n("a sessão do Trakt expirou — conecte de novo"));
      estado = TRA_INVALIDO; trakt_sessao_morta();
    }
  }

  // Token que a conta ainda nao tem (push falhou, ou veio de um arquivo antigo):
  // uma tentativa por ciclo de sync concluido, nunca em laco.
  { static unsigned ultimaTentativa;
    if (!tokenNovoLer() && pushPendente && token[0] && estado == TRA_LIGADO && sync_estado() == SYNC_PRONTO
        && agoraMs - ultimaTentativa > 60000u) { ultimaTentativa = agoraMs; empurrarParaConta(); } }

  // Aplicar o token no LACO PRINCIPAL, nunca no fio: trakt.c e lido pela UI.
  if (tokenNovoLer()) {
    tokenNovoEscrever(0);
    aplicarMigracoesRenovacao(token);
    desconectado = 0;
    renovacaoPend = 0;
    if (tokenNovoPareamento) {
      tokenNovoPareamento = 0;
      notaVinculo[0] = notaEpocaLegada[0] = 0;
      notaRenovavel = 0;
      if (diario_provedor_revogar(0, perfil) >= 0) {
        char epoca[PROV_EPOCA_TAM];
        dados_uuid(epoca, sizeof epoca);
        notaRenovavel = prov_vinculo("trakt", epoca, token, nuvem_trakt_cliente(), notaVinculo);
      }
      pushPendente = 1;
      if (!gravar()) { notaRenovavel = 0; notaVinculo[0] = 0; }
    }
    pushPendente = 1;
    pushGeracaoAtual++;
    trakt_definir_restauracao(token, nuvem_trakt_cliente(), perfil, notaVinculo);
    empurrarParaConta();
    // O catalogo foi montado SEM Trakt: continuar assistindo, "entre amigos" e
    // as listas dele nao existem nas fileiras que estao na tela. Sem esta
    // remontagem, vincular so tinha efeito visivel no proximo arranque.
    desc_repetir();
    printf("[trakt] vinculado nesta TV (perfil %d)\n", perfil);
    fflush(stdout);
  }

  if (estado != TRA_AGUARDANDO) return;
  if (!comecouMs) comecouMs = agoraMs;
  if (agoraMs >= proximoPoll) {
    proximoPoll = agoraMs + pollMs;
    soltar(fioPoll);
  }
}

void traktauth_cancelar(void) {
  pthread_mutex_lock(&trava);
  if (estado == TRA_PEDINDO || estado == TRA_AGUARDANDO || estado == TRA_ERRO) {
    if (fioAtual()) codigoCancelado = 1;
    if (deviceCode[0]) esquecerFluxo();  // não retomar após um cancelamento explícito
    estado = token[0] ? TRA_LIGADO : TRA_PARADO;
  }
  pthread_mutex_unlock(&trava);
}

TraEstado   traktauth_estado(void) { return estado; }
const char *traktauth_codigo(void) { return userCode; }
const char *traktauth_url(void)    { return url; }
int traktauth_restante_s(int *total) {
  long r = expiraEm - (long)time(NULL);
  if (total) *total = limiteMs ? (int)(limiteMs / 1000u) : 600;
  return estado != TRA_AGUARDANDO || !expiraEm ? -1 : r > 0 ? (int)r : 0;
}
int traktauth_aguardando(void) { return esperaMs || esperaArmada; }
const char *traktauth_erro(void)   { return traktauth_aguardando() ? i18n("Trakt limitou os pedidos; tentando de novo…") : erro; }
