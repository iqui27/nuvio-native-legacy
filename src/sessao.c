#include <stdatomic.h>
#include "sessao.h"
#include "trava.h"
#include "idioma.h"
#include "nuvem.h"
#include "rede.h"
#include "dados.h"
#include "js.h"
#include "jsw.h"
#include "perfisessao.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <pthread.h>
#include <errno.h>

// Isolated session fixtures may omit the profile producer; complete apps
// always link it. Token boundaries invalidate ownership without UI callbacks.
#if defined(__APPLE__) && (defined(__GNUC__) || defined(__clang__))
extern void perfis_invalidar_sessao(void) __attribute__((weak_import));
extern int rede_deve_parar(void) __attribute__((weak_import));
#elif defined(__GNUC__) || defined(__clang__)
extern void perfis_invalidar_sessao(void) __attribute__((weak));
extern int rede_deve_parar(void) __attribute__((weak));
#else
#include "perfis.h"
#endif
extern void farol_fileiras_usuario_esquecer(void) NV_PERFIL_OPCIONAL;

static void invalidarPerfil(void) {
  if (perfis_invalidar_sessao) perfis_invalidar_sessao();
}
#if defined(__GNUC__) || defined(__clang__)
extern void perfis_invalidar_token(void);
__attribute__((weak)) void perfis_invalidar_token(void) { invalidarPerfil(); }
#endif
static void invalidarToken(void) {
  perfis_invalidar_token();
}
static void identidadePerfilTravar(void) {
  uint64_t geracao;
  do { geracao = nv_perfil_sessao_ler(); } while (!nv_perfil_sessao_travar(geracao));
}

#define ARQ_SESSAO "sessao.txt"
// MEDIDO: a propria resposta do start traz `poll_interval_seconds` (3 no
// servidor de hoje). Este valor e so o padrao de quando ela nao vier — o
// intervalo real vem do servidor, que e quem sabe o custo que ele aguenta.
#define POLL_MS      3000
// Depois disto o codigo do servidor expira de qualquer jeito; continuar
// perguntando so gasta bateria do aparelho e mostra um codigo morto na tela.
#define LOGIN_LIMITE_MS 600000
// FALHA DE REDE PERSISTENTE NO POLL (codigo ja emitido): uma volta sem
// resposta e tolerada (Wi-Fi da TV oscila), mas esta quantidade SEGUIDA vira
// SES_ERRO com motivo REDE, nunca "expirou". Qualquer status valido zera.
#define POLL_FALHAS_REDE 5
// FALHA DE REDE PERSISTENTE NA TROCA (autorizado, troca sem resposta): contada
// a parte do poll. Uma troca 5xx/0 volta a AGUARDANDO e o poll seguinte tenta
// de novo; esta quantidade SEGUIDA vira SES_ERRO motivo REDE.
#define TROCA_FALHAS_REDE 3

// ESTADO DO TOKEN, guardado por tokTrava (#203). Renovacao e RPC rodam em
// varios fios ao mesmo tempo (sync.c, contapend.c, visto.c, perfilsel.c via
// perfis.c, o fio do login) e quem monta "Bearer <token>" le de outros fios
// (recomenda.c, avisos.c). Sem trava, um leitor podia pegar o JWT pela metade
// (401 falso -> mais renovacoes) e dois fios renovavam com o MESMO refresh
// token (o segundo leva 400 e desloga todo mundo).
//
// REGRAS DA TRAVA:
//  - tokTrava NUNCA fica presa durante rede (nuvem_post/nuvem_tabela). Quem vai
//    falar com o servidor copia o token para um buffer local e solta.
//  - Ordem de travas: tokTrava -> dadosTrava (gravarSessao/dados_apagar sob
//    tokTrava). A mudanca de identidade tambem toma a trava de publicacao
//    do perfil; seus consumidores nao chamam sessao_* com ela presa. dados.c nunca
//    chama de volta aqui. Quem segura trava de outro modulo pode chamar
//    sessao_* (tokTrava e folha), mas nao o contrario.
//  - Renovacao e de UM fio so por vez (renovando + tokCond): ver renovarToken.
static pthread_mutex_t tokTrava = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  tokCond  = PTHREAD_COND_INITIALIZER;
static int      renovando;        // um fio esta no meio da renovacao
static unsigned rodada;           // +1 a cada renovacao terminada
static int      rodadaRes;        // resultado da ultima rodada (1/0/-1)
static int      rodadaSt;         // HTTP da ultima rodada

#define TOKMAX 3000
static char acesso[TOKMAX];
static char renovar[TOKMAX];
static char sub[80];
static int  anonima;              // 1 quando o token e da sessao anonima
static long expiraEm;             // `exp` do JWT, em segundos

static _Atomic SesEstado estado = SES_DESLOGADO;
static char codigo[64];
static char urlLogin[400];
static char nonce[64];
static char erro[240];

static unsigned pollMs = POLL_MS;

// Login por e-mail (#216). Os dois textos vivem so ate o pedido sair: a fila
// e do laco principal, e ao soltar o fio eles PASSAM para o LoginPedido dele
// (copiados e apagados daqui). Um fio nunca le nem apaga esta fila.
static char emailPend[256], senhaPend[256];
static int  emailPedido;          // pedido guardado ate o fio do QR acabar
static char erroEmail[240];
static SesEmailErro erroEmailClasse;
// RESULTADO TARDIO NUNCA GRAVA (Fluxo 00, Lote 1). Toda troca de modalidade
// (QR novo, envio do e-mail, Back, cancelar, sair, QR vencido) sobe
// loginGeracao. Cada fio de login (pedido do codigo, poll/troca, e-mail) leva
// no proprio LoginPedido a geracao do momento em que saiu, e REVALIDA sob
// loginTrava depois de cada HTTP e no ponto exato em que grava tokens ou
// publica estado. As trocas de modalidade do laco principal correm sob a
// mesma trava: um Back nunca perde a corrida para uma resposta 200 retida.
// Ordem das travas: loginTrava -> tokTrava.
static int loginGeracao;
static pthread_mutex_t loginTrava = PTHREAD_MUTEX_INITIALIZER;
typedef struct {
  int  geracao;
  char codigo[64], nonce[64];       // poll/troca: copia do codigo desta tentativa
  char email[256], senha[256];      // e-mail: posse transferida da fila
} LoginPedido;
// O QR pedido com um fio ainda em voo (o do e-mail cancelado): sai no passo
// seguinte ao fim do fio, em vez de ficar em SES_PEDINDO para sempre.
static int pedirPendente;
// Por que o QR caiu em SES_ERRO: vencido aqui (LOGIN_LIMITE_MS), vencido no
// servidor (poll "expired"/"cancelled"), rede ou recusa. A tela le o motivo.
static SesQrMotivo qrMotivo;

static pthread_t fio;
static int fioVivo;
static int passoPronto;           // o fio terminou; a proxima etapa pode ir
static unsigned proximoPoll;
// PRAZO DA TENTATIVA QR num relogio MONOTONICO proprio (nao o do quadro): o
// codigo emitido marca o inicio e cada fio confere o prazo no seu proprio
// instante, sob loginTrava. Um laco parado (app em pausa) nao estica o prazo
// de um 200 que chega depois dele. Testes injetam o relogio
// (sessao_teste_relogio). 0 = prazo nao armado.
static unsigned loginComecouMs;
static unsigned loginValidadeMs = LOGIN_LIMITE_MS;
static int convidadoPendente;
static int pollFalhas;            // voltas seguidas do poll sem status
static int trocaFalhas;           // trocas seguidas sem resposta do servidor

static unsigned relogioReal(void) {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (unsigned)ts.tv_sec * 1000u + (unsigned)(ts.tv_nsec / 1000000L);
}
static unsigned (*relogioFn)(void) = relogioReal;
static unsigned relogioMs(void) { unsigned m = relogioFn(); return m ? m : 1u; }
void sessao_teste_relogio(unsigned (*relogio)(void)) { relogioFn = relogio ? relogio : relogioReal; }

// ---------------------------------------------------------------- JWT

// base64url -> bytes. So o necessario para ler o payload do JWT: nem valida
// assinatura nem tenta ser geral. Um JWT invalido aqui vira "sem sub e sem
// exp", que os chamadores ja tratam.
static int b64url(const char *s, size_t n, char *dst, size_t tam) {
  static const char *tab =
      "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
  unsigned acc = 0;
  int bits = 0;
  size_t i, w = 0;
  for (i = 0; i < n; i++) {
    const char *p = strchr(tab, s[i]);
    if (!p) continue;
    acc = (acc << 6) | (unsigned)(p - tab);
    bits += 6;
    if (bits >= 8) {
      bits -= 8;
      if (w + 1 >= tam) return 0;
      dst[w++] = (char)((acc >> bits) & 0xFF);
    }
  }
  dst[w] = 0;
  return 1;
}

// Le `sub` e `exp` do payload. Sem isto o app nao sabe de quem e a sessao nem
// quando ela vence, e so descobriria pelo 401 — depois de a operacao ja ter
// falhado uma vez.
// Chamar com tokTrava presa (ou antes de existir outro fio, em
// sessao_iniciar). `sub` so e reescrito quando MUDA: sessao_usuario() devolve
// o ponteiro e e lido sem trava por ~30 chamadores; numa renovacao do mesmo
// usuario o texto e identico e nao pode passar por "" no meio.
static void lerJwt(const char *token) {
  const char *p1, *p2;
  char payload[2200], s[sizeof sub];
  long exp = 0;
  s[0] = 0;
  if (token && *token && (p1 = strchr(token, '.')) && (p2 = strchr(p1 + 1, '.')) &&
      b64url(p1 + 1, (size_t)(p2 - p1 - 1), payload, sizeof payload)) {
    const char *fim = payload + strlen(payload);
    js_texto(payload, fim, "sub", s, sizeof s);
    exp = (long)js_num(payload, fim, "exp", 0);
  }
  if (strcmp(sub, s)) {
    identidadePerfilTravar();
    invalidarPerfil();
    snprintf(sub, sizeof sub, "%s", s);
    if (farol_fileiras_usuario_esquecer) farol_fileiras_usuario_esquecer();
    nv_perfil_sessao_destravar();
  }
  expiraEm = exp;
}

// Forma de JWT (tres partes nao vazias, sem espaco): so a FORMA, a assinatura e
// do servidor. Serve para recusar lixo gravado por uma falha no meio do login.
static int jwtValido(const char *t) {
  const char *p1, *p2;
  if (!t || !*t || strpbrk(t, " \t\r\n")) return 0;
  p1 = strchr(t, '.');
  if (!p1 || p1 == t) return 0;
  p2 = strchr(p1 + 1, '.');
  if (!p2 || p2 == p1 + 1 || !p2[1]) return 0;
  return 1;
}

// Folga de 30s, igual a do web: um token que vence durante a requisicao volta
// como 401 e custa a viagem inteira. O Worker (sessao_token_copiar) usa 60s.
// tokTrava presa.
static int vencidoEm(long folga) {
  if (!acesso[0]) return 1;
  if (!expiraEm) return 0;   // sem exp legivel, so o servidor pode dizer
  return expiraEm <= (long)time(NULL) + folga;
}
static int vencido(void) { return vencidoEm(30); }

// FALHA DO SERVIDOR, e nao da pessoa (#215): sem resposta, 429 ou 5xx. Nesses
// casos nada que a TV tem e invalido — o token, o refresh token, o codigo — e
// apagar qualquer um deles transformaria uma queda de horas do servidor numa
// conta perdida neste aparelho.
static int falhaServidor(int st) { return st == 0 || st == 429 || st >= 500; }

// A frase da tela para "o servidor da conta nao respondeu". i18n no FORMATO,
// como o resto deste arquivo: a frase final, com o numero, nunca casaria com
// a chave.
// #418: consume only the numeric curl prefix. Backend error text can contain
// a URL or credentials; neither it nor a server response belongs in this log.
static int loginCurl(int st) {
  int r = 0;
  const char *t = nuvem_ultimo_erro();
  if (!st && t) sscanf(t, "curl %d", &r);
  return r;
}
static const char *loginClasse(int st) {
  int r = loginCurl(st);
  if (st) return st >= 200 && st < 300 ? "response" : "HTTP";
  switch (r) {
    case 28: return "timeout";
    case 5: case 6: return "DNS";
    case 35: case 51: case 53: case 54: case 58: case 59:
    case 60: case 64: case 66: case 77: case 80: case 82:
    case 83: case 90: case 91: return "TLS";
    case 7: case 18: case 52: case 55: case 56: return "connection";
    default: return "transport";
  }
}
static void anexarTransporte(char *dst, unsigned tam, int st) {
  const char *classe = loginClasse(st), *frase = NULL;
  if (st) return;
  if (!strcmp(classe, "timeout")) frase = i18n("O servidor não respondeu dentro do prazo.");
  else if (!strcmp(classe, "TLS")) frase = i18n("A conexão segura (TLS) não fechou.");
  else if (!strcmp(classe, "DNS")) frase = i18n("O nome do servidor não foi encontrado (DNS). Costuma ser rede da casa ou servidor fora do ar.");
  if (frase) snprintf(dst, tam, "%s [%s; curl %d]", frase, classe, loginCurl(st));
  else {
    size_t n = strlen(dst);
    if (n < tam) snprintf(dst + n, tam - n, " [%s; curl %d]", classe, loginCurl(st));
  }
}

// O RESULTADO DA SONDA TLS NA TELA (#737). A sonda ja rodava no fio ao lado
// do login com curl 35, mas o resultado ia so para o log — e quem nao entra
// no app nao tem como enviar log nenhum (o mantenedor da #737 abriu mao do
// codigo de 6 letras por isso). Os tres numeros ficam publicados aqui para a
// vista de erro do QR mostrar: uma foto da tela carrega a mesma evidencia do
// log (bundle/sistema/semca, a ordem de rede_sonda_tls). Pronto zera quando a
// sonda sai de novo, para resultado velho nunca pintar em falha nova.
static volatile int sondaTlsPronto;
static int sondaTlsPub[3];
int sessao_sonda_tls(int r3[3]) {
  if (!r3 || !__atomic_load_n(&sondaTlsPronto, __ATOMIC_ACQUIRE)) return 0;
  r3[0] = sondaTlsPub[0]; r3[1] = sondaTlsPub[1]; r3[2] = sondaTlsPub[2];
  return 1;
}

#if defined(NV_WEBOS) && !defined(__EMSCRIPTEN__)
static void *sondaLoginFio(void *u) {
  char *alvo = (char *)u;
  if (alvo) {
    int r3[3] = { -1, -1, -1 };
    rede_sonda_tls(alvo, r3);
    sondaTlsPub[0] = r3[0]; sondaTlsPub[1] = r3[1]; sondaTlsPub[2] = r3[2];
    __atomic_store_n(&sondaTlsPronto, 1, __ATOMIC_RELEASE);
    free(alvo);
  }
  return NULL;
}
#endif

// Three attempts on the login worker, with 1s/2s backoff. No refresh-token
// retries here: rotating refresh tokens are handled separately in renovarToken.
// Todo envio e reenvio leva o LoginPedido `p` do fio: antes de CADA HTTP
// (inclusive depois do backoff, que corre em fatias curtas) a tentativa e
// revalidada sob loginTrava — geracao e prazo QR. Obsoleta (Back, e-mail,
// QR novo, vencida), nada mais sai: devolve NULL com *st = 0 e o chamador cai
// no proprio caminho de obsoleto/vencido. Um 503 retido nunca reemite um
// pedido antigo nem atrasa o QR novo pelo backoff dele.
static int qrVencidoL(void);
static int pedidoAindaVale(const LoginPedido *p) {
  int vale;
  if (!p) return 1;
  pthread_mutex_lock(&loginTrava);
  vale = p->geracao == loginGeracao && !qrVencidoL();
  pthread_mutex_unlock(&loginTrava);
  return vale;
}
static char *loginPost(const char *etapa, const char *path, const char *body,
                       const char *bearer, int *st, const LoginPedido *p) {
  int tentativa;
  for (tentativa = 1; ; tentativa++) {
    int r, transitorio, espera;
    char *resp;
    if (!pedidoAindaVale(p)) {
      printf("[login] stage=%s class=stale attempt=%d\n", etapa, tentativa);
      fflush(stdout);
      *st = 0;
      return NULL;
    }
    resp = nuvem_post(path, body, bearer, st);
    if (resp && *st >= 200 && *st < 300) return resp;
    r = loginCurl(*st);
    transitorio = *st == 429 || *st >= 500 || (!*st &&
      (r == 0 || r == 5 || r == 6 || r == 7 || r == 18 || r == 28 ||
       r == 35 || r == 52 || r == 55 || r == 56));
    espera = transitorio && tentativa < 3 ? 1 << (tentativa - 1) : 0;
    // Manual login takes priority over further QR retries on the shared worker.
    if (emailPedido && strcmp(etapa, "email")) espera = 0;
    printf("[login] stage=%s class=%s http=%d curl=%d attempt=%d utc=%lld backoff_ms=%d\n",
           etapa, loginClasse(*st), *st, r, tentativa, (long long)time(NULL), espera * 1000);
    fflush(stdout);
    if (!espera) {
#if defined(NV_WEBOS) && !defined(__EMSCRIPTEN__)
      if (!*st && r == 35) {
        char *alvo = malloc(900);
        if (alvo) {
          pthread_t th;
          __atomic_store_n(&sondaTlsPronto, 0, __ATOMIC_RELEASE);
          snprintf(alvo, 900, "%s/auth/v1/token", nuvem_url());
          if (!pthread_create(&th, NULL, sondaLoginFio, alvo)) pthread_detach(th);
          else free(alvo);
        }
      }
#endif
      return resp;
    }
    free(resp);
    { int fatia;
      for (fatia = 0; fatia < espera * 20 && pedidoAindaVale(p); fatia++) {
        struct timespec restante = { 0, 50L * 1000000L };
        while (nanosleep(&restante, &restante) < 0 && errno == EINTR) {}
      } }
  }
}
static char *loginRpc(const char *funcao, const char *body, const char *bearer, int *st,
                      const LoginPedido *p) {
  char path[300];
  snprintf(path, sizeof path, "/rest/v1/rpc/%s", funcao);
  return loginPost(funcao, path, body, bearer, st, p);
}

static void erroServidor(int st) {
  if (st) snprintf(erro, sizeof erro,
                   i18n("O servidor da conta Nuvio não respondeu (HTTP %d). Tente de novo em alguns minutos."), st);
  else    snprintf(erro, sizeof erro, "%s",
                   i18n("O servidor da conta Nuvio não respondeu. Tente de novo em alguns minutos."));
  anexarTransporte(erro, sizeof erro, st);
}

// ---------------------------------------------------------------- disco

// tokTrava presa (ordem tokTrava -> dadosTrava).
static void gravarSessao(void) {
  char buf[6400];
  snprintf(buf, sizeof buf, "%s\n%s\n%d\n", acesso, renovar, anonima ? 1 : 0);
  dados_gravar(ARQ_SESSAO, buf);
  // Login novo ou token renovado: sem isto no IndexedDB a proxima abertura
  // nao acha a sessao (ou acha a anterior). Nao espera a vez da descarga —
  // ver dados_sincronizar_logo.
  dados_sincronizar_logo();
}

// tokTrava presa.
static void limpar(void) {
  int mudou = acesso[0] || renovar[0] || sub[0];
  if (mudou) { identidadePerfilTravar(); invalidarPerfil(); }
  acesso[0] = renovar[0] = sub[0] = 0;
  anonima = 0;
  expiraEm = 0;
  if (mudou) {
    if (farol_fileiras_usuario_esquecer) farol_fileiras_usuario_esquecer();
    nv_perfil_sessao_destravar();
  }
}

// ---------------------------------------------------------------- respostas

// Guarda os tokens de uma resposta de autenticacao. Serve para os tres
// formatos que aparecem: /auth/v1/signup, /auth/v1/token e a funcao de troca —
// todos trazem access_token/refresh_token, uns na raiz, outros dentro de
// "session".
// Extrai sem trava; quem grava e gravarTokensL (trava presa).
static int extrairTokens(const char *corpo, char *a, char *r /* TOKMAX cada */) {
  const char *fim, *ses;
  if (!corpo) return 0;
  fim = corpo + strlen(corpo);
  a[0] = r[0] = 0;
  js_texto(corpo, fim, "access_token", a, TOKMAX);
  js_texto(corpo, fim, "refresh_token", r, TOKMAX);
  if (!a[0]) {
    ses = strstr(corpo, "\"session\"");
    if (ses) {
      js_texto(ses, fim, "access_token", a, TOKMAX);
      js_texto(ses, fim, "refresh_token", r, TOKMAX);
    }
  }
  return a[0] && jwtValido(a);
}

// tokTrava presa.
static void gravarTokensL(const char *a, const char *r, int ehAnonima) {
  // ATOMICO (#223): o que ja estava (sessao anterior, anonima) so e trocado
  // quando a resposta nova esta inteira; resposta torta nao deixa meia sessao.
  // E sob tokTrava (#203): nenhum leitor ve metade do JWT.
  snprintf(acesso, sizeof acesso, "%s", a);
  snprintf(renovar, sizeof renovar, "%s", r);
  anonima = ehAnonima ? 1 : 0;
  lerJwt(acesso);
  gravarSessao();
}

static int guardarTokens(const char *corpo, int ehAnonima) {
  char a[TOKMAX], r[TOKMAX];
  a[0] = r[0] = 0;
  if (!extrairTokens(corpo, a, r)) return 0;
  pthread_mutex_lock(&tokTrava);
  gravarTokensL(a, r, ehAnonima);
  pthread_mutex_unlock(&tokTrava);
  return 1;
}

// Copia do token atual para um buffer do chamador (para ir na rede sem trava).
static void copiarAcesso(char *dst, size_t n) {
  pthread_mutex_lock(&tokTrava);
  snprintf(dst, n, "%s", acesso);
  pthread_mutex_unlock(&tokTrava);
}

// Toma loginTrava e diz se o pedido `p` ainda e da tentativa atual. A sessao
// anonima do QR (fioPedir) publica tokens e erro so com o pedido valendo.
static void apagar(volatile char *p, size_t n);
static void pedidoValeTravando(const LoginPedido *p, int *vale) {
  pthread_mutex_lock(&loginTrava);
  *vale = p->geracao == loginGeracao;
}
static void pedidoDestravar(void) { pthread_mutex_unlock(&loginTrava); }

// ---------------------------------------------------------------- anonima

// Tokens de uma resposta, gravados SO se o pedido `p` ainda vale: a conferencia
// e a gravacao correm sob loginTrava (-> tokTrava), sem janela entre elas.
// 1 = gravou, 0 = resposta sem token valido, -1 = pedido obsoleto (nada gravado).
static int guardarTokensDoPedido(const LoginPedido *p, const char *corpo, int ehAnonima) {
  char a[TOKMAX], r[TOKMAX];
  int ok, vale, res;
  a[0] = r[0] = 0;
  ok = extrairTokens(corpo, a, r);
  pedidoValeTravando(p, &vale);
  if (!vale) res = -1;
  else if (!ok) res = 0;
  else {
    pthread_mutex_lock(&tokTrava);
    gravarTokensL(a, r, ehAnonima);
    pthread_mutex_unlock(&tokTrava);
    res = 1;
  }
  pedidoDestravar();
  apagar(a, sizeof a); apagar(r, sizeof r);
  return res;
}

// SESSAO ANONIMA DA TENTATIVA QR `p`. Nada e publicado (tokens em sessao.txt,
// erro, motivo, estado) se a tentativa acabou enquanto o HTTP estava no ar
// (QR -> e-mail, Back, QR novo): 1 = ok, 0 = falhou (erro publicado sob a
// trava), -1 = obsoleto (nada publicado).
static int sessaoAnonima(const LoginPedido *p) {
  char *resp;
  int st = 0, g = 0, vale;
  // Mesmo corpo do web: o `data` marca de onde veio a sessao, e o servidor usa
  // isso nos relatorios dele.
  resp = loginPost("anonymous-signup", "/auth/v1/signup",
                    "{\"data\":{\"tv_client\":\"webos\"}}", NULL, &st, p);
  if (resp && st >= 200 && st < 300) g = guardarTokensDoPedido(p, resp, 1);
  free(resp);
  if (g) {
    if (g < 0) printf("[login] stage=anonymous-response class=stale http=%d\n", st);
    return g;
  }
  // A transport/server failure cannot be fixed by changing the grant. Only
  // an HTTP rejection of signup justifies the legacy anonymous-grant fallback.
  if (falhaServidor(st) || (st >= 200 && st < 300)) {
    pedidoValeTravando(p, &vale);
    if (vale) {
      erroServidor(st);
      if (st >= 200 && st < 300) {
        snprintf(erro, sizeof erro, "HTTP %d [response]", st);
        printf("[login] stage=anonymous-response class=response http=%d curl=0 utc=%lld\n",
               st, (long long)time(NULL));
      }
      qrMotivo = SES_QR_REDE;
      estado = SES_ERRO;
    }
    pedidoDestravar();
    return vale ? 0 : -1;
  }
  pedidoValeTravando(p, &vale);
  pedidoDestravar();
  if (!vale) return -1;   // obsoleto: nem tenta o grant
  resp = loginPost("anonymous-grant", "/auth/v1/token?grant_type=anonymous", "{}", NULL, &st, p);
  g = 0;
  if (resp && st >= 200 && st < 300) g = guardarTokensDoPedido(p, resp, 1);
  free(resp);
  if (g) {
    if (g < 0) printf("[login] stage=anonymous-response class=stale http=%d\n", st);
    return g;
  }
  printf("[sessao] sessao anonima: HTTP %d class=%s\n", st, loginClasse(st));
  pedidoValeTravando(p, &vale);
  if (vale) {
    if (falhaServidor(st)) erroServidor(st);
    else snprintf(erro, sizeof erro, "sessao anonima recusada (HTTP %d)", st);
    qrMotivo = SES_QR_REDE;
    estado = SES_ERRO;
  }
  pedidoDestravar();
  return vale ? 0 : -1;
}

// ---------------------------------------------------------------- renovacao

static void apagar(volatile char *p, size_t n) { while (n--) *p++ = 0; }

// UMA RENOVACAO POR VEZ (#203). `visto` e o token com que o chamador levou o
// 401; NULL quando a renovacao e por vencimento (token vencido antes da RPC).
//   - Se outro fio ja trocou o token (acesso != visto, ou nao esta mais
//     vencido), nao renova: devolve 1 e o chamador repete com o token novo.
//   - Se outro fio esta renovando agora, espera ele terminar (tokCond) e usa o
//     resultado DELE: dez fios com 401 no mesmo segundo fazem UMA renovacao, e
//     com o servidor em 504 fazem UM pedido, nao dez.
//   - So o fio que renova vai a rede, e sem tokTrava presa.
// Sem `visto`, renova so se o token vence em `folga` segundos ou menos.
// 1 = renovado (por este fio ou por outro); 0 = recusado de verdade (sessao
// encerrada); -1 = o servidor nao respondeu: a sessao FICA, e a proxima
// chamada tenta de novo. *stOut recebe o HTTP da renovacao que decidiu.
static int renovarToken(const char *visto, long folga, int *stOut) {
  Jsw w;
  char *resp;
  char r[TOKMAX], a2[TOKMAX], r2[TOKMAX];
  int st = 0, ok, ehAnon;
  *stOut = 0;
  pthread_mutex_lock(&tokTrava);
  for (;;) {
    if (visto ? (acesso[0] && strcmp(acesso, visto)) : (acesso[0] && !vencidoEm(folga))) {
      pthread_mutex_unlock(&tokTrava);
      return 1;
    }
    if (!renovar[0]) { pthread_mutex_unlock(&tokTrava); return 0; }
    if (!renovando) break;
    { unsigned minha = rodada;
      while (renovando && rodada == minha) {
        if (rede_deve_parar && rede_deve_parar()) {
          pthread_mutex_unlock(&tokTrava);
          return -1;
        }
        {
          struct timespec ts;
          clock_gettime(CLOCK_REALTIME, &ts);
          ts.tv_nsec += 50000000L;
          if (ts.tv_nsec >= 1000000000L) {
            ts.tv_sec += ts.tv_nsec / 1000000000L;
            ts.tv_nsec %= 1000000000L;
          }
          pthread_cond_timedwait(&tokCond, &tokTrava, &ts);
        }
      }
      if (rodada != minha && rodadaRes <= 0) {
        // A rodada que esperei falhou: herdo o resultado em vez de bater no
        // servidor de novo com o mesmo refresh token.
        int res = rodadaRes;
        *stOut = rodadaSt;
        pthread_mutex_unlock(&tokTrava);
        return res;
      }
    }
    // Rodada terminou bem (ou foi de outra sessao): reavalia do topo.
  }
  if (rede_deve_parar && rede_deve_parar()) {
    pthread_mutex_unlock(&tokTrava);
    return -1;
  }
  renovando = 1;
  snprintf(r, sizeof r, "%s", renovar);
  ehAnon = anonima;
  pthread_mutex_unlock(&tokTrava);

  jsw_iniciar(&w);
  jsw_obj_ini(&w);
  jsw_cs(&w, "refresh_token", r);
  jsw_obj_fim(&w);
  resp = nuvem_post("/auth/v1/token?grant_type=refresh_token",
                    jsw_texto_final(&w), NULL, &st);
  jsw_livre(&w);
  ok = (resp && st >= 200 && st < 300 && extrairTokens(resp, a2, r2));
  free(resp);

  pthread_mutex_lock(&tokTrava);
  // A SESSAO PODE TER MUDADO durante a rede: sessao_sair, ou um login novo.
  // Resposta de um refresh token que ja nao e o da sessao nao grava nada e,
  // se for recusa, nao apaga a sessao nova de ninguem.
  if (strcmp(renovar, r)) {
    rodadaRes = 1;   // quem esperava reavalia contra a sessao nova
  } else if (ok) {
    gravarTokensL(a2, r2, ehAnon);
    rodadaRes = 1;
  } else if (falhaServidor(st)) {
    rodadaRes = -1;
  } else {
    // Renovacao recusada e o fim da sessao, nao um erro transitorio: insistir
    // com um refresh token invalido devolve 400 para sempre. DECISAO (#203):
    // continua deslogando daqui, de um fio de trabalho — e o mesmo que o app ja
    // fazia, e e o certo SO porque agora (a) e uma recusa 4xx do servidor, nunca
    // falha de transporte (#215), e (b) a renovacao e unica: o 400 de "refresh
    // token ja usado" que a corrida produzia entre dois fios deste app nao
    // acontece mais. Um 4xx aqui e de fato o servidor dizendo que a sessao acabou.
    printf("[sessao] renovacao recusada (HTTP %d): saindo\n", st);
    limpar();
    dados_apagar(ARQ_SESSAO);
    estado = SES_DESLOGADO;
    rodadaRes = 0;
  }
  rodadaSt = st;
  rodada++;
  renovando = 0;
  ok = rodadaRes;
  pthread_cond_broadcast(&tokCond);
  pthread_mutex_unlock(&tokTrava);
  apagar(r, sizeof r);
  *stOut = st;
  if (ok < 0) {
    // O SERVIDOR CAIU, O TOKEN NAO (#215). Ate aqui qualquer falha da
    // renovacao apagava a sessao do disco: com o servidor da conta em 504 por
    // horas, cada TV cujo token vencesse nesse intervalo saia da conta sozinha
    // — e nao conseguia entrar de novo, porque o login fala com o mesmo
    // servidor. So uma RECUSA (4xx) encerra a sessao.
    printf("[sessao] renovacao sem resposta do servidor (HTTP %d): sessao mantida\n", st);
    nuvem_falhou();
  }
  return ok;
}

// ---------------------------------------------------------------- RPC

// Mesma logica para RPC/funcao (POST) e tabela (GET). O token vai para a rede
// como COPIA local, nunca o buffer `acesso` (que outro fio pode reescrever).
static char *pedir(int tabela, const char *a1, const char *a2, int *status) {
  char tok[TOKMAX];
  char *resp;
  int st = 0, precisa, temR;
  if (!nuvem_pronta()) { if (status) *status = 0; return NULL; }
  // Token vencido e servidor sem responder a renovacao: nem tenta a RPC (ela
  // voltaria 401 e pediria outra renovacao). O status e o da renovacao, para
  // quem chamou saber que a falha e do servidor e usar a copia (sync.c).
  pthread_mutex_lock(&tokTrava);
  precisa = vencido() && renovar[0];
  pthread_mutex_unlock(&tokTrava);
  if (precisa) {
    int stR;
    if (renovarToken(NULL, 30, &stR) < 0) { if (status) *status = stR; return NULL; }
  }
  copiarAcesso(tok, sizeof tok);
  resp = tabela ? nuvem_tabela(a1, a2, tok, &st) : nuvem_post(a1, a2, tok, &st);
  pthread_mutex_lock(&tokTrava);
  temR = renovar[0] != 0;
  pthread_mutex_unlock(&tokTrava);
  if (st == 401 && temR) {
    int rr, stR;
    free(resp);
    rr = renovarToken(tok, 30, &stR);
    if (rr <= 0) { if (status) *status = rr < 0 ? stR : 401; return NULL; }
    copiarAcesso(tok, sizeof tok);
    resp = tabela ? nuvem_tabela(a1, a2, tok, &st) : nuvem_post(a1, a2, tok, &st);
  }
  apagar(tok, sizeof tok);
  if (status) *status = st;
  // 429 tambem freia: e o servidor pedindo menos pedidos, e o ciclo de sync
  // mandaria mais dez em seguida.
  if (!resp || st == 0 || st == 429 || st >= 500) nuvem_falhou();
  else nuvem_ok();
  return resp;
}

static char *chamar(const char *caminho, const char *corpo, int *status) {
  return pedir(0, caminho, corpo, status);
}

char *sessao_rpc(const char *funcao, const char *corpoJson, int *status) {
  char caminho[300];
  if (!funcao || !*funcao) return NULL;
  snprintf(caminho, sizeof caminho, "/rest/v1/rpc/%s", funcao);
  return chamar(caminho, corpoJson, status);
}

char *sessao_tabela(const char *tabela, const char *consulta, int *status) {
  return pedir(1, tabela, consulta, status);
}

char *sessao_funcao(const char *nome, const char *corpoJson, int *status) {
  char caminho[300];
  if (!nome || !*nome) return NULL;
  snprintf(caminho, sizeof caminho, "/functions/v1/%s", nome);
  return chamar(caminho, corpoJson, status);
}

// ---------------------------------------------------------------- login

// loginTrava presa.
static int pedidoValeL(const LoginPedido *p) { return p->geracao == loginGeracao; }
// PRAZO DA TENTATIVA QR, sob loginTrava. Vale para AGUARDANDO e TROCANDO:
// um "approved" retido ate depois do prazo nao troca nem grava sessao. O
// instante e o do CHAMADOR (fio ou laco), no relogio monotonico do prazo.
static int qrVencidoL(void) {
  return (estado == SES_AGUARDANDO || estado == SES_ESCANEADO || estado == SES_TROCANDO) && loginComecouMs &&
         relogioMs() - loginComecouMs >= loginValidadeMs;
}
static void qrExpirarLocalL(void) {
  // VENCIDO AQUI: o poll ou a troca que estiver no ar nao grava mais nada.
  snprintf(erro, sizeof erro, "o código expirou");
  qrMotivo = SES_QR_EXPIRADO_LOCAL;
  loginGeracao++;
  estado = SES_ERRO;
  codigo[0] = 0;
}
static LoginPedido *novoPedidoL(void) {
  LoginPedido *p = calloc(1, sizeof *p);
  if (p) {
    p->geracao = loginGeracao;
    snprintf(p->codigo, sizeof p->codigo, "%s", codigo);
    snprintf(p->nonce, sizeof p->nonce, "%s", nonce);
  }
  return p;
}
static void soltarPedido(LoginPedido *p) {
  if (!p) return;
  apagar((volatile char *)p, sizeof *p);
  free(p);
}
// Ultimo ato de todo fio de login: o laco principal ve o fim sob a trava.
static void fioTerminou(void) {
  pthread_mutex_lock(&loginTrava);
  passoPronto = 1;
  pthread_mutex_unlock(&loginTrava);
}

// Passo 1+2, no fio: sessao anonima e pedido do codigo.
static void *fioPedir(void *u) {
  LoginPedido *p = u;
  Jsw w;
  char *resp;
  char tok[TOKMAX], nonceLoc[64], codLoc[64], urlLoc[400];
  int st = 0, precisaAnon, vale;
  unsigned pollLoc = 0, validadeLoc = LOGIN_LIMITE_MS;
#ifdef NV_TPK40
  nv_tpk40_etapa("note sign-in-thread started");   // rastro do Tizen 4/5 (#180)
#endif
  pthread_mutex_lock(&loginTrava);
  vale = pedidoValeL(p);
  if (vale) { erro[0] = 0; codigo[0] = 0; urlLogin[0] = 0; }
  pthread_mutex_unlock(&loginTrava);
  if (!vale) goto fim;

  pthread_mutex_lock(&tokTrava);
  precisaAnon = !acesso[0] || (anonima && vencido());
  pthread_mutex_unlock(&tokTrava);
  // sessaoAnonima ja publicou (ou descartou, se obsoleta) o erro dela.
  if (precisaAnon && sessaoAnonima(p) != 1) goto fim;
  // A tentativa pode ter acabado durante a sessao anonima: sem pedido de codigo.
  pthread_mutex_lock(&loginTrava);
  vale = pedidoValeL(p);
  pthread_mutex_unlock(&loginTrava);
  if (!vale) { printf("[login] stage=code-request class=stale\n"); goto fim; }
  copiarAcesso(tok, sizeof tok);

  // MEDIDO contra o servidor: `p_redirect_base_url` vazia devolve 400 com
  // "Invalid TV login redirect base URL". Nao ha login sem essa configuracao, e
  // tentar assim mesmo so produziria um erro que a pessoa nao pode resolver.
  if (!nuvem_base_login()[0]) {
    pthread_mutex_lock(&loginTrava);
    if (pedidoValeL(p)) {
      snprintf(erro, sizeof erro, "pacote sem endereco de login configurado");
      qrMotivo = SES_QR_RECUSA;
      estado = SES_ERRO;
    }
    pthread_mutex_unlock(&loginTrava);
    apagar(tok, sizeof tok);
    goto fim;
  }

  // MEDIDO: o nonce TEM de ser um UUID. Com um identificador proprio, mesmo
  // unico, o servidor devolve 400 "Invalid device nonce".
  dados_uuid(nonceLoc, sizeof nonceLoc);

  jsw_iniciar(&w);
  jsw_obj_ini(&w);
  jsw_cs(&w, "p_device_nonce", nonceLoc);
  jsw_cs(&w, "p_redirect_base_url", nuvem_base_login());
  jsw_cs(&w, "p_device_name", "LG webOS (Nuvio nativo)");
  jsw_obj_fim(&w);
  resp = loginRpc("start_tv_login_session", jsw_texto_final(&w), tok, &st, p);

  // Servidor antigo recusa o p_device_name; o web repete sem ele. Sem esta
  // segunda tentativa o login simplesmente nao existe nesses projetos.
  if (resp && nuvem_erro_ausente(resp)) {
    free(resp);
    jsw_livre(&w);
    jsw_iniciar(&w);
    jsw_obj_ini(&w);
    jsw_cs(&w, "p_device_nonce", nonceLoc);
    jsw_cs(&w, "p_redirect_base_url", nuvem_base_login());
    jsw_obj_fim(&w);
    resp = loginRpc("start_tv_login_session", jsw_texto_final(&w), tok, &st, p);
  }
  jsw_livre(&w);

  codLoc[0] = urlLoc[0] = 0;
  if (resp && st >= 200 && st < 300) {
    const char *fimR = resp + strlen(resp);
    double intervalo;
    js_texto(resp, fimR, "code", codLoc, sizeof codLoc);
    // MEDIDO: a resposta ja traz a URL COMPLETA, com o codigo na query. Montar
    // "base + ?code=" a mao daria o mesmo resultado hoje e quebraria no dia em
    // que o servidor mudar o formato — usar o que ele mandou e de graca.
    js_texto(resp, fimR, "web_url", urlLoc, sizeof urlLoc);
    double validade = js_num(resp, fimR, "expires_in_seconds", 0);
    if (validade >= 1 && validade <= LOGIN_LIMITE_MS / 1000.0 && validade == (int)validade)
      validadeLoc = (unsigned)validade * 1000;
    intervalo = js_num(resp, fimR, "poll_interval_seconds", 0);
    if (intervalo >= 1.0 && intervalo <= 60.0) pollLoc = (unsigned)(intervalo * 1000.0);
  }
  pthread_mutex_lock(&loginTrava);
  if (!pedidoValeL(p)) {
    printf("[login] stage=code-response class=stale\n");
  } else if (!codLoc[0]) {
    // Status/class only: a server may echo request data in its error body.
    printf("[login] stage=code-response class=%s http=%d curl=%d utc=%lld\n",
           loginClasse(st), st, loginCurl(st), (long long)time(NULL));
    if (falhaServidor(st)) erroServidor(st);
    else if (st >= 200 && st < 300) snprintf(erro, sizeof erro, "HTTP %d [response]", st);
    else snprintf(erro, sizeof erro,
                  i18n("O servidor da conta Nuvio recusou o pedido do código (HTTP %d). Tente de novo em alguns minutos."), st);
    qrMotivo = falhaServidor(st) || (st >= 200 && st < 300) ? SES_QR_REDE : SES_QR_RECUSA;
    estado = SES_ERRO;
  } else {
    snprintf(codigo, sizeof codigo, "%s", codLoc);
    snprintf(nonce, sizeof nonce, "%s", nonceLoc);
    if (urlLoc[0]) snprintf(urlLogin, sizeof urlLogin, "%s", urlLoc);
    else snprintf(urlLogin, sizeof urlLogin, "%s?code=%s", nuvem_base_login(), codLoc);
    if (pollLoc) pollMs = pollLoc;
    pollFalhas = 0;
    trocaFalhas = 0;
    loginValidadeMs = validadeLoc;
    loginComecouMs = relogioMs();   // o prazo conta do codigo emitido
    proximoPoll = 0;
    qrMotivo = SES_QR_OK;
    estado = SES_AGUARDANDO;
  }
  pthread_mutex_unlock(&loginTrava);
  free(resp);
  apagar(tok, sizeof tok);
fim:
  soltarPedido(p);
  fioTerminou();
  return NULL;
}

// Passo 3: pergunta se ja autorizaram; quando sim, troca pelo token. O codigo
// e o nonce sao os do LoginPedido (desta tentativa), nunca os globais.
static void *fioPoll(void *u) {
  LoginPedido *p = u;
  Jsw w;
  char *resp;
  int st = 0, trocar = 0;
  char status[48];
  char tok[TOKMAX];
  copiarAcesso(tok, sizeof tok);

  jsw_iniciar(&w);
  jsw_obj_ini(&w);
  jsw_cs(&w, "p_code", p->codigo);
  jsw_cs(&w, "p_device_nonce", p->nonce);
  jsw_obj_fim(&w);
  resp = loginRpc("poll_tv_login_session", jsw_texto_final(&w), tok, &st, p);
  jsw_livre(&w);

  status[0] = 0;
  if (resp && st >= 200 && st < 300)
    js_texto(resp, resp + strlen(resp), "status", status, sizeof status);
  free(resp);

  // "approved"/"authorized"/"ready": o servidor nao publica a lista, entao
  // qualquer coisa que NAO seja pendente/expirado tenta a troca. Uma troca
  // recusada nao custa nada; um estado desconhecido tratado como pendente
  // deixaria o usuario preso numa tela que ja podia ter passado.
  pthread_mutex_lock(&loginTrava);
  if (!pedidoValeL(p)) {
    if (status[0]) printf("[login] stage=poll-response class=stale\n");
  } else if (qrVencidoL()) {
    printf("[login] stage=poll-response class=expired-local\n");
    qrExpirarLocalL();
  } else if (!strcmp(status, "scanned")) {
    pollFalhas = 0;
    estado = SES_ESCANEADO;
  } else if (status[0] && strcmp(status, "pending") && strcmp(status, "expired") &&
             strcmp(status, "cancelled")) {
    pollFalhas = 0;
    estado = SES_TROCANDO;
    trocar = 1;
  } else if (!strcmp(status, "expired") || !strcmp(status, "cancelled")) {
    // VENCIDO NO SERVIDOR, mesmo antes do prazo local: e "expirou", nao rede.
    snprintf(erro, sizeof erro, "o código expirou");
    qrMotivo = SES_QR_EXPIRADO_REMOTO;
    codigo[0] = 0;
    estado = SES_ERRO;
    loginGeracao++;
  } else if (status[0]) {
    pollFalhas = 0;   // "pending": o servidor respondeu
  } else if (++pollFalhas >= POLL_FALHAS_REDE) {
    // Sem resposta valida POLL_FALHAS_REDE voltas seguidas, com o codigo ja
    // emitido: a TV nao fala com o servidor. E rede (ou recusa), nao expirou.
    int rede = falhaServidor(st) || (st >= 200 && st < 300);
    printf("[login] stage=poll-response class=%s http=%d curl=%d falhas=%d\n",
           loginClasse(st), st, loginCurl(st), pollFalhas);
    if (falhaServidor(st)) erroServidor(st);
    else snprintf(erro, sizeof erro, "HTTP %d [poll]", st);
    qrMotivo = rede ? SES_QR_REDE : SES_QR_RECUSA;
    codigo[0] = 0;
    estado = SES_ERRO;
    loginGeracao++;
  }
  pthread_mutex_unlock(&loginTrava);

  if (trocar) {
    jsw_iniciar(&w);
    jsw_obj_ini(&w);
    jsw_cs(&w, "code", p->codigo);
    jsw_cs(&w, "device_nonce", p->nonce);
    jsw_obj_fim(&w);
    resp = loginPost("exchange", "/functions/v1/tv-logins-exchange", jsw_texto_final(&w),
                      tok, &st, p);
    jsw_livre(&w);
    pthread_mutex_lock(&loginTrava);
    if (!pedidoValeL(p)) {
      // A pessoa trocou de modalidade (e-mail, Back, QR novo) enquanto a troca
      // estava no ar: a resposta e de uma tentativa que ja nao existe.
      printf("[login] stage=exchange-response class=stale http=%d\n", st);
    } else if (qrVencidoL()) {
      // Autorizado, mas a resposta da troca chegou depois do prazo da tentativa.
      printf("[login] stage=exchange-response class=expired-local http=%d\n", st);
      qrExpirarLocalL();
    } else if (resp && st >= 200 && st < 300 && guardarTokens(resp, 0)) {
      estado = SES_LOGADO;
      codigo[0] = 0;
      qrMotivo = SES_QR_OK;
      trocaFalhas = 0;
      printf("[sessao] logado como %s\n", sub[0] ? sub : "(sem sub)");
    } else if (falhaServidor(st) && ++trocaFalhas < TROCA_FALHAS_REDE) {
      // AUTORIZADO, mas o servidor nao respondeu a troca: o codigo continua
      // valendo, entao a TV continua esperando e a proxima volta do poll tenta
      // a troca de novo — a pessoa nao precisa escanear outra vez.
      printf("[sessao] troca do codigo sem resposta do servidor (HTTP %d, %d/%d): tento de novo\n",
             st, trocaFalhas, TROCA_FALHAS_REDE);
      estado = SES_AGUARDANDO;
    } else if (falhaServidor(st)) {
      // TROCA_FALHAS_REDE trocas seguidas sem resposta: e rede, nao "expirou".
      printf("[login] stage=exchange-response class=%s http=%d curl=%d falhas=%d\n",
             loginClasse(st), st, loginCurl(st), trocaFalhas);
      erroServidor(st);
      qrMotivo = SES_QR_REDE;
      codigo[0] = 0;
      estado = SES_ERRO;
      loginGeracao++;
    } else {
      printf("[sessao] troca do codigo recusada (HTTP %d)\n", st);
      snprintf(erro, sizeof erro, i18n("troca de codigo recusada (HTTP %d)"), st);
      qrMotivo = SES_QR_RECUSA;
      estado = SES_ERRO;
    }
    pthread_mutex_unlock(&loginTrava);
    if (resp) { apagar(resp, strlen(resp)); free(resp); }
  }
  apagar(tok, sizeof tok);
  soltarPedido(p);
  fioTerminou();
  return NULL;
}

// ---------------------------------------------------------------- e-mail


// A FRASE, nunca o corpo cru: o corpo de erro do GoTrue nao traz segredo, mas
// vem em ingles e com codigo interno. Dois formatos convivem: o antigo
// {"error":"invalid_grant","error_description":"Invalid login credentials"} e
// o novo {"error_code":"invalid_credentials","msg":"..."}.
static void emailErroCampos(const char *corpo, char *cod, size_t nCod, char *desc, size_t nDesc) {
  const char *fim;
  cod[0] = desc[0] = 0;
  if (!corpo) return;
  fim = corpo + strlen(corpo);
  js_texto(corpo, fim, "error_code", cod, nCod);
  if (!cod[0]) js_texto(corpo, fim, "error", cod, nCod);
  js_texto(corpo, fim, "error_description", desc, nDesc);
  if (!desc[0]) js_texto(corpo, fim, "msg", desc, nDesc);
  if (!desc[0]) js_texto(corpo, fim, "message", desc, nDesc);
}

SesEmailErro sessao_email_erro_classe_de(int st, const char *corpo) {
  char cod[80], desc[200];
  emailErroCampos(corpo, cod, sizeof cod, desc, sizeof desc);
  if (st == 0 || st >= 500) return SES_EMAIL_ERRO_SERVIDOR;
  if (st == 429 || !strcmp(cod, "over_request_rate_limit") ||
      !strcmp(cod, "over_email_send_rate_limit")) return SES_EMAIL_ERRO_LIMITE;
  if (!strcmp(cod, "email_not_confirmed") || strstr(desc, "not confirmed"))
    return SES_EMAIL_ERRO_NAO_CONFIRMADO;
  if (!strcmp(cod, "invalid_credentials") || !strcmp(cod, "invalid_grant") ||
      strstr(desc, "Invalid login credentials") || st == 400) return SES_EMAIL_ERRO_CREDENCIAL;
  return SES_EMAIL_ERRO_RECUSA;
}

void sessao_email_erro_de(int st, const char *corpo, char *dst, unsigned tam) {
  switch (sessao_email_erro_classe_de(st, corpo)) {
  case SES_EMAIL_ERRO_SERVIDOR:
    if (st) snprintf(dst, tam, i18n("O servidor da conta Nuvio não respondeu (HTTP %d). Tente de novo em alguns minutos."), st);
    else    snprintf(dst, tam, "%s", i18n("O servidor da conta Nuvio não respondeu. Tente de novo em alguns minutos."));
    break;
  case SES_EMAIL_ERRO_LIMITE:
    snprintf(dst, tam, "%s", i18n("Muitas tentativas. Espere um minuto e tente de novo."));
    break;
  case SES_EMAIL_ERRO_NAO_CONFIRMADO:
    snprintf(dst, tam, "%s", i18n("Este e-mail ainda não foi confirmado. Abra o link que a Nuvio mandou e tente de novo."));
    break;
  case SES_EMAIL_ERRO_CREDENCIAL:
    snprintf(dst, tam, "%s", i18n("E-mail ou senha incorretos."));
    break;
  default:
    snprintf(dst, tam, i18n("O servidor da conta Nuvio recusou o login (HTTP %d)."), st);
    break;
  }
}

static void *fioEmail(void *u) {
  LoginPedido *p = u;
  Jsw w;
  char *resp;
  int st = 0;
  jsw_iniciar(&w);
  jsw_obj_ini(&w);
  jsw_cs(&w, "email", p->email);
  jsw_cs(&w, "password", p->senha);
  jsw_obj_fim(&w);
  apagar(p->senha, sizeof p->senha);
  resp = loginPost("email", "/auth/v1/token?grant_type=password", jsw_texto_final(&w), NULL, &st, p);
  { char *t = (char *)jsw_texto_final(&w); if (t) apagar(t, strlen(t)); }
  jsw_livre(&w);
  pthread_mutex_lock(&loginTrava);
  if (!pedidoValeL(p)) {
    // Cancelado (Back) ou substituido por outro pedido: so os dados DESTE
    // pedido somem (soltarPedido); a fila e o estado da tentativa nova ficam.
    printf("[login] stage=email-response class=cancelled\n");
  } else if (resp && st >= 200 && st < 300 && guardarTokens(resp, 0)) {
    erroEmail[0] = 0;
    erroEmailClasse = SES_EMAIL_ERRO_NENHUM;
    codigo[0] = 0;
    estado = SES_LOGADO;
    printf("[sessao] logado por e-mail como %s\n", sub[0] ? sub : "(sem sub)");
  } else {
    // So o status vai para o log: o corpo de erro do GoTrue repete o e-mail
    // em algumas versoes ("User with email x not found").
    printf("[login] stage=email-response class=%s http=%d curl=%d utc=%lld\n",
           loginClasse(st), st, loginCurl(st), (long long)time(NULL));
    sessao_email_erro_de(st == 200 ? 0 : st, resp, erroEmail, sizeof erroEmail);
    erroEmailClasse = sessao_email_erro_classe_de(st == 200 ? 0 : st, resp);
    anexarTransporte(erroEmail, sizeof erroEmail, st);
    if (st >= 200 && st < 300) {
      snprintf(erroEmail, sizeof erroEmail, "%s [response]", i18n("O servidor da conta Nuvio não respondeu. Tente de novo em alguns minutos."));
      erroEmailClasse = SES_EMAIL_ERRO_SERVIDOR;
    }
    estado = SES_DESLOGADO;
  }
  pthread_mutex_unlock(&loginTrava);
  if (resp) { apagar(resp, strlen(resp)); free(resp); }
  soltarPedido(p);
  fioTerminou();
  return NULL;
}

static void soltar(void *(*rotina)(void *), LoginPedido *p);

void sessao_login_email(const char *email, const char *senha) {
  if (!nuvem_pronta()) {
    snprintf(erroEmail, sizeof erroEmail, "%s", i18n("Este pacote foi montado sem servidor."));
    erroEmailClasse = SES_EMAIL_ERRO_SERVIDOR;
    return;
  }
  pthread_mutex_lock(&loginTrava);
  if (estado == SES_EMAIL || emailPedido) { pthread_mutex_unlock(&loginTrava); return; }
  snprintf(emailPend, sizeof emailPend, "%s", email ? email : "");
  snprintf(senhaPend, sizeof senhaPend, "%s", senha ? senha : "");
  erroEmail[0] = 0;
  erroEmailClasse = SES_EMAIL_ERRO_NENHUM;
  pedirPendente = 0;
  // O QR para aqui: a geracao nova invalida o pedido do codigo, o poll e a
  // troca que estiverem no ar (resposta tardia nao grava), e com o estado fora
  // de AGUARDANDO o poll nao e reagendado. O fio do e-mail so sai com fioVivo
  // em 0 — dois fios nunca escrevem os tokens ao mesmo tempo.
  loginGeracao++;
  __atomic_store_n(&sondaTlsPronto, 0, __ATOMIC_RELEASE);
  codigo[0] = 0;
  estado = SES_EMAIL;
  emailPedido = 1;
  pthread_mutex_unlock(&loginTrava);
  sessao_passo(0);
}

const char *sessao_erro_email(void) { return erroEmail; }
SesEmailErro sessao_erro_email_classe(void) { return erroEmailClasse; }
SesQrMotivo sessao_qr_motivo(void) { return estado == SES_ERRO ? qrMotivo : SES_QR_OK; }
int sessao_qr_expirou(void) {
  SesQrMotivo m = sessao_qr_motivo();
  return m == SES_QR_EXPIRADO_LOCAL || m == SES_QR_EXPIRADO_REMOTO;
}

void sessao_login_email_cancelar(void) {
  pthread_mutex_lock(&loginTrava);
  if (emailPedido) {
    emailPedido = 0;
    apagar(emailPend, sizeof emailPend); apagar(senhaPend, sizeof senhaPend);
  } else if (estado != SES_EMAIL) {
    pthread_mutex_unlock(&loginTrava);
    return;
  }
  loginGeracao++;
  erroEmail[0] = 0;
  erroEmailClasse = SES_EMAIL_ERRO_NENHUM;
  estado = SES_DESLOGADO;
  pthread_mutex_unlock(&loginTrava);
  printf("[login] stage=email class=cancelled\n");
}

// Solta o fio com o pedido dele (a posse passa para o fio). Sem fio, o
// pedido e apagado aqui.
static void soltar(void *(*rotina)(void *), LoginPedido *p) {
  if (fioVivo) { soltarPedido(p); return; }
  if (!p) {
    if (rotina == fioPedir) {
      pthread_mutex_lock(&loginTrava);
      if (estado == SES_PEDINDO) {
        snprintf(erro, sizeof erro, "sem fio para falar com o servidor");
        qrMotivo = SES_QR_REDE;
        estado = SES_ERRO;
      }
      pthread_mutex_unlock(&loginTrava);
    }
    return;
  }
  pthread_mutex_lock(&loginTrava);
  passoPronto = 0;
  pthread_mutex_unlock(&loginTrava);
  if (pthread_create(&fio, NULL, rotina, p) == 0) {
    pthread_detach(fio);
    fioVivo = 1;
  } else {
    soltarPedido(p);
    pthread_mutex_lock(&loginTrava);
    snprintf(erro, sizeof erro, "sem fio para falar com o servidor");
    qrMotivo = SES_QR_REDE;
    estado = SES_ERRO;
    pthread_mutex_unlock(&loginTrava);
  }
}

void sessao_iniciar(void) {
  char *buf = dados_ler(ARQ_SESSAO);
  char *l1, *l2, *l3;
  if (!buf) return;
  l1 = buf;
  l2 = strchr(l1, '\n');
  if (l2) { *l2++ = 0; l3 = strchr(l2, '\n'); if (l3) *l3++ = 0; } else l3 = NULL;
  snprintf(acesso, sizeof acesso, "%s", l1);
  snprintf(renovar, sizeof renovar, "%s", l2 ? l2 : "");
  anonima = (l3 && atoi(l3) == 1);
  free(buf);
  // SESSAO PELA METADE nunca vira estado (#223): arquivo truncado, token que
  // nao e JWT, ou conta sem `sub`. Descarta de memoria e de disco e cai na tela
  // de login — antes o app subia "logado" sem conta e a tela ficava em branco
  // ate a pessoa limpar os dados.
  lerJwt(acesso);
  if (acesso[0] && (!jwtValido(acesso) || (!anonima && !sub[0]))) {
    printf("[sessao] sessao gravada invalida: descartada, indo para o login\n");
    limpar();
    dados_apagar(ARQ_SESSAO);
    return;
  }
  // Sessao anonima gravada NAO conta como conta: ela existe so como degrau para
  // pedir o codigo, e tratar isso como "logado" faria o app pular a tela de
  // login e depois falhar em todo sync com 401 sem explicar nada.
  if (acesso[0] && !anonima) {
    estado = SES_LOGADO;
    printf("[sessao] sessao restaurada (%s)\n", sub[0] ? sub : "sem sub");
  }
}

SesEstado   sessao_estado(void)   { return estado; }
// Ter conta e uma questao de TOKEN, nao do estado da tela: se a pessoa abre a
// tela de login estando logada e a tentativa falha, o estado vira SES_ERRO mas
// a sessao anterior continua boa. Amarrar isto ao estado deslogaria alguem por
// causa de um erro que nao tocou na sessao dela.
int sessao_logada(void) {
  int r;
  pthread_mutex_lock(&tokTrava);
  r = acesso[0] != 0 && !anonima;
  pthread_mutex_unlock(&tokTrava);
  return r;
}
int sessao_convidado(void) {
  int r;
  pthread_mutex_lock(&tokTrava);
  r = acesso[0] != 0 && anonima && estado == SES_CONVIDADO;
  pthread_mutex_unlock(&tokTrava);
  return r;
}
const char *sessao_codigo(void)   { return codigo; }
const char *sessao_url_login(void){ return urlLogin; }
const char *sessao_erro(void)     { return erro; }
// Ponteiro sem trava, de proposito (~30 chamadores): `sub` so muda quando a
// CONTA muda (login/saida, no laco principal); a renovacao do mesmo usuario nao
// reescreve o texto (ver lerJwt).
const char *sessao_usuario(void)  { return sub; }
// "" para sessao anonima de proposito — ver a nota em sessao.h.
// Quem chama e um fio de trabalho (recomenda, avisos, atividade) e pode estar
// na rede: a renovacao roda AQUI, no fio de quem pediu, sem tokTrava presa.
// Nunca chamar com trava de outro modulo presa (ver a regra de ordem la em cima).
int sessao_token_copiar(char *dst, size_t n) {
  int tem, precisa, st = 0;
  if (!dst || !n) return 0;
  dst[0] = 0;
  pthread_mutex_lock(&tokTrava);
  precisa = acesso[0] != 0 && !anonima && vencidoEm(60);
  pthread_mutex_unlock(&tokTrava);
  if (precisa && renovarToken(NULL, 60, &st) <= 0) return 0;
  pthread_mutex_lock(&tokTrava);
  tem = acesso[0] != 0 && !anonima;
  if (tem && snprintf(dst, n, "%s", acesso) >= (int)n) {
    // Um token cortado e um 401 certo em TODA rota, sem explicacao: melhor
    // falhar aqui, onde o log ainda diz o tamanho, do que cortar em silencio.
    printf("[sessao] token (%zu) maior que o buffer do chamador (%zu): recusado\n",
           strlen(acesso), n);
    dst[0] = 0;
    tem = 0;
  }
  pthread_mutex_unlock(&tokTrava);
  return tem && dst[0];
}

int sessao_identidade_local_copiar(char *usuario, size_t nUsuario, char *jwt, size_t nJwt) {
  if (!usuario || !nUsuario || !jwt || !nJwt) return 0;
  usuario[0] = jwt[0] = 0;
  pthread_mutex_lock(&tokTrava);
  int tem = !anonima && acesso[0] && sub[0] && strlen(sub) < nUsuario && strlen(acesso) < nJwt;
  if (tem) {
    snprintf(usuario, nUsuario, "%s", sub);
    snprintf(jwt, nJwt, "%s", acesso);
  }
  pthread_mutex_unlock(&tokTrava);
  return tem;
}

void sessao_token_recusado(const char *tok) {
  int st = 0;
  if (!tok || !*tok) return;
  pthread_mutex_lock(&tokTrava);
  if (!strcmp(tok, acesso)) invalidarToken();
  pthread_mutex_unlock(&tokTrava);
  renovarToken(tok, 30, &st);
}

void sessao_login_comecar(void) {
  LoginPedido *p;
  if (!nuvem_pronta()) {
    pthread_mutex_lock(&loginTrava);
    snprintf(erro, sizeof erro, "app sem configuracao de servidor");
    qrMotivo = SES_QR_RECUSA;
    estado = SES_ERRO;
    pthread_mutex_unlock(&loginTrava);
    return;
  }
  pthread_mutex_lock(&loginTrava);
  if (estado == SES_PEDINDO || estado == SES_AGUARDANDO || estado == SES_ESCANEADO || estado == SES_TROCANDO ||
      estado == SES_EMAIL || emailPedido) { pthread_mutex_unlock(&loginTrava); return; }
  loginGeracao++;
  // Tentativa nova nao herda a sonda da anterior (#737, R1): sem isto um
  // "Tentar de novo" que caisse em outra falha TLS (ex.: curl 60, que nao
  // dispara sonda propria) mostrava os numeros medidos na tentativa velha.
  __atomic_store_n(&sondaTlsPronto, 0, __ATOMIC_RELEASE);
  erro[0] = 0;
  codigo[0] = 0;
  qrMotivo = SES_QR_OK;
  estado = SES_PEDINDO;
  loginComecouMs = 0;
  if (fioVivo) { pedirPendente = 1; pthread_mutex_unlock(&loginTrava); return; }
  p = novoPedidoL();
  pthread_mutex_unlock(&loginTrava);
  soltar(fioPedir, p);
}

static void *fioConvidado(void *u) {
  LoginPedido *p = u;
  pthread_mutex_lock(&tokTrava);
  int reusar = anonima && acesso[0] && !vencido();
  pthread_mutex_unlock(&tokTrava);
  int ok = reusar || sessaoAnonima(p) > 0;
  pthread_mutex_lock(&loginTrava);
  if (pedidoValeL(p)) estado = ok ? SES_CONVIDADO : SES_ERRO;
  pthread_mutex_unlock(&loginTrava);
  soltarPedido(p);
  fioTerminou();
  return NULL;
}

void sessao_convidado_comecar(void) {
  if (!nuvem_pronta()) return;
  pthread_mutex_lock(&loginTrava);
  if (estado == SES_CONVIDADO_PEDINDO || sessao_logada()) {
    pthread_mutex_unlock(&loginTrava);
    return;
  }
  loginGeracao++;
  codigo[0] = urlLogin[0] = 0;
  loginComecouMs = 0;
  pedirPendente = 0;
  qrMotivo = SES_QR_OK;
  convidadoPendente = 1;
  estado = SES_CONVIDADO_PEDINDO;
  pthread_mutex_unlock(&loginTrava);
  sessao_passo(0);
}

void sessao_convidado_cancelar(void) {
  pthread_mutex_lock(&loginTrava);
  if (estado == SES_CONVIDADO_PEDINDO) {
    loginGeracao++;
    convidadoPendente = 0;
    estado = SES_DESLOGADO;
  }
  pthread_mutex_unlock(&loginTrava);
}

void sessao_passo(unsigned agoraMs) {
  LoginPedido *p = NULL;
  // O PRAZO vem ANTES do "fio no ar": um poll ou uma troca em voo nao segura a
  // tentativa viva alem de LOGIN_LIMITE_MS (a geracao nova descarta a resposta).
  // O prazo usa o relogio monotonico da sessao; `agoraMs` (o do quadro) so
  // agenda o poll. agoraMs 0 = chamada interna (sessao_login_email).
  pthread_mutex_lock(&loginTrava);
  if (qrVencidoL()) qrExpirarLocalL();
  if (fioVivo && passoPronto) { fioVivo = 0; passoPronto = 0; }
  if (fioVivo) { pthread_mutex_unlock(&loginTrava); return; }
  if (convidadoPendente) {
    convidadoPendente = 0;
    if (estado == SES_CONVIDADO_PEDINDO) {
      p = novoPedidoL();
      pthread_mutex_unlock(&loginTrava);
      soltar(fioConvidado, p);
      if (!fioVivo) {
        pthread_mutex_lock(&loginTrava);
        if (estado == SES_CONVIDADO_PEDINDO) estado = SES_ERRO;
        pthread_mutex_unlock(&loginTrava);
      }
      return;
    }
  }
  if (pedirPendente) {
    pedirPendente = 0;
    if (estado == SES_PEDINDO && !emailPedido) {
      p = novoPedidoL();
      pthread_mutex_unlock(&loginTrava);
      soltar(fioPedir, p);
      return;
    }
  }
  if (emailPedido) {
    emailPedido = 0;
    // Um fio do QR que acabou depois do pedido pode ter mexido no estado.
    if (sessao_logada() && estado == SES_LOGADO) {
      apagar(emailPend, sizeof emailPend); apagar(senhaPend, sizeof senhaPend);
      pthread_mutex_unlock(&loginTrava);
      return;
    }
    estado = SES_EMAIL;
    p = novoPedidoL();
    if (p) {
      // POSSE TRANSFERIDA: a fila e apagada aqui e o fio fica com a copia.
      memcpy(p->email, emailPend, sizeof p->email);
      memcpy(p->senha, senhaPend, sizeof p->senha);
    }
    apagar(emailPend, sizeof emailPend); apagar(senhaPend, sizeof senhaPend);
    pthread_mutex_unlock(&loginTrava);
    soltar(fioEmail, p);
    if (!fioVivo) {
      pthread_mutex_lock(&loginTrava);
      snprintf(erroEmail, sizeof erroEmail, "%s", i18n("O servidor da conta Nuvio não respondeu. Tente de novo em alguns minutos."));
      erroEmailClasse = SES_EMAIL_ERRO_SERVIDOR;
      estado = SES_DESLOGADO;
      pthread_mutex_unlock(&loginTrava);
    }
    return;
  }

  if ((estado == SES_AGUARDANDO || estado == SES_ESCANEADO) && agoraMs) {
    if (agoraMs >= proximoPoll) {
      proximoPoll = agoraMs + pollMs;
      p = novoPedidoL();
      pthread_mutex_unlock(&loginTrava);
      soltar(fioPoll, p);
      return;
    }
  }
  pthread_mutex_unlock(&loginTrava);
}

void sessao_cancelar(void) {
  pthread_mutex_lock(&loginTrava);
  if (estado == SES_PEDINDO || estado == SES_AGUARDANDO ||
      estado == SES_ESCANEADO || estado == SES_TROCANDO || estado == SES_ERRO) {
    loginGeracao++;
    codigo[0] = 0;
    erro[0] = 0;
    qrMotivo = SES_QR_OK;
    pedirPendente = 0;
    loginComecouMs = 0;
    pollFalhas = 0;
    trocaFalhas = 0;
    estado = sessao_logada() ? SES_LOGADO : SES_DESLOGADO;
  }
  pthread_mutex_unlock(&loginTrava);
}

// TRANSICOES REAIS DA TELA (Fluxo 00, Lote 1, revisao C rodada 3). Abrir o
// formulario encerra a tentativa QR sob loginTrava: o pedido do codigo, o
// poll e a troca no ar ficam com geracao velha e nao publicam nada enquanto a
// pessoa digita (nem depois de um Back sem envio). Voltar ao QR cancela o
// e-mail em voo e comeca uma tentativa NOVA (geracao nova, codigo novo).
void sessao_login_ui_email(void) { sessao_cancelar(); }
void sessao_login_ui_qr(void) {
  sessao_login_email_cancelar();
  sessao_convidado_cancelar();
  sessao_cancelar();
  if (!sessao_logada()) sessao_login_comecar();
}

void sessao_sair(void) {
  trava_invalidar_autorizacoes();
  pthread_mutex_lock(&loginTrava);
  loginGeracao++;
  pthread_mutex_unlock(&loginTrava);
  pthread_mutex_lock(&tokTrava);
  limpar();
  dados_apagar(ARQ_SESSAO);
  pthread_mutex_unlock(&tokTrava);
  codigo[0] = 0;
  erro[0] = 0;
  estado = SES_DESLOGADO;
  printf("[sessao] sessao encerrada e apagada do disco\n");
}
