// Ver celular.h para o porque e as regras de seguranca.
#include "celular.h"
#include "posterprov.h"
#include <string.h>

#if defined(__EMSCRIPTEN__) || defined(_WIN32)
int  celular_disponivel(void) { return 0; }
int  celular_abrir(const char *t) { (void)t; return 0; }
int  celular_abrir_digitar(const char *t) { (void)t; return 0; }
int celular_abrir_relatorio(const char *p) { (void)p; return 0; }
const char *celular_motivo(void) { return ""; }
void celular_relatorio_fixo(const char *t, int p) { (void)t; (void)p; }
int  celular_gerar_token(char *d, size_t n) { if (d && n) d[0] = 0; return 0; }
int  celular_abrir_link(const char *t,const char *d) { (void)t;(void)d;return 0; }
int celular_abrir_pagina(const char *t,const char *h,const char *e){(void)t;(void)h;(void)e;return 0;}
int  celular_abrir_sessao(const char *t,const char *h){(void)t;(void)h;return 0;}
void celular_sessao_opcoes(int v,int i){(void)v;(void)i;}
int  celular_sessao_renovar(const char *p, const char *s) { (void)p; (void)s; return 0; }
int  celular_sessao_rede(void) { return 0; }
int  celular_sessao_ip_mudou(void) { return 0; }
void celular_status(const char *s){(void)s;}
void celular_fechar(void) {}
int  celular_estado(void) { return CEL_PARADO; }
int  celular_conectado(void) { return 0; }
const char *celular_url(void) { return ""; }
int  celular_pegar(char *d, size_t n) { (void)d; (void)n; return 0; }
int  celular_segredo_disponivel(void) { return 0; }
int  celular_abrir_segredo(const char *t) { (void)t; return 0; }
void celular_teste_validade_s(int s) { (void)s; }
int celular_restante_s(void) { return 0; }
int  celular_reivindicar_regen(void) { return 0; }
int  celular_porta(void) { return 0; }
#else

#include "idioma.h"
int ajustes_idioma(void);   // ajustes.h puxa SDL; so o idioma interessa aqui
#include "idiomacod.h"
#include <arpa/inet.h>
#include <ctype.h>
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <poll.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdatomic.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0   // Mac: SO_NOSIGPIPE no socket
#endif

#define CEL_TOKEN_N   8
#define CEL_CAB_MAX   8192     // cabecalhos de um pedido
#define CEL_PRAZO_MS  5000     // um pedido inteiro, do accept ao fim do corpo

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static pthread_t fio;
static int fioVivo, ouvir = -1, acorda[2] = { -1, -1 }, porta;
static atomic_int estado = CEL_PARADO;
static char token[CEL_TOKEN_N + 1], url[96], hostLan[64], hostLocal[64], origem[96];
static char recebido[CEL_CORPO_MAX + 1];
static int  temRecebido;
static time_t expira;
static FILE *relatorio; /* Sanitized, immutable snapshot; never the original log. */
/* Diagnostics only: the same address every time (owner, 06/11/2026), so the
 * computer keeps it as a bookmark. Set by celbotao.c from the saved token. */
static char tokenFixo[CEL_TOKEN_N + 1];
static int portaFixa;
static int lanFixoAtivo;
static long envioPrazo;
// WHY THE LAST OPENING FAILED ("Could not load" said nothing): short,
// technical, shown in the Download log card and logged.
static char motivoFalha[160];
const char *celular_motivo(void) { return motivoFalha; }
// Montadas na thread do app (i18n). A pagina da sessao pode mudar sob trava.
static char pagina[24576], pagEnviado[8192], pagUsado[8192];
static const char *proximaPagina, *proximaEnviado;
/* Session mode (guided setup): server survives POSTs; statusTxt is the short
 * public status the page polls (counts and state only, never credentials). */
static atomic_int sessao, conectado;
static int proximaSessao;
static char statusTxt[16384];
static unsigned rodada;
/* Next session only (celular_sessao_opcoes): its own lifetime, and whether the
 * page may load https images (posters). Both reset when the server closes. */
static int proximaValidade, proximaImagens, imagens;
static int proximaSegredo, segredo, testeValidadeS;

static void zerarBytes(void *p, size_t n) {
  volatile unsigned char *vp = (volatile unsigned char *)p;
  if (!vp || !n) return;
  while (n--) *vp++ = 0;
}

// --- TLS efemero sob demanda (dlopen OpenSSL 1.1 / 3.x) ----------------------
typedef struct CelTls {
  int carregado, disponivel;
  void *hCrypto, *hSsl;
  void *(*evp_pkey_ctx_new_id)(int id, void *e);
  void (*evp_pkey_ctx_free)(void *ctx);
  int  (*evp_pkey_keygen_init)(void *ctx);
  int  (*evp_pkey_ctx_ctrl_str)(void *ctx, const char *type, const char *value);
  int  (*evp_pkey_keygen)(void *ctx, void **ppkey);
  void (*evp_pkey_free)(void *pkey);
  const void *(*evp_sha256)(void);
  void *(*x509_new)(void);
  void (*x509_free)(void *x);
  int  (*x509_set_version)(void *x, long version);
  void *(*x509_get_serialNumber)(void *x);
  int  (*asn1_integer_set)(void *a, long v);
  void *(*x509_gmtime_adj)(void *s, long adj);
  void *(*x509_get_notBefore)(void *x);
  void *(*x509_get_notAfter)(void *x);
  int  (*x509_set_pubkey)(void *x, void *pkey);
  void *(*x509_get_subject_name)(void *x);
  int  (*x509_name_add_entry_by_txt)(void *name, const char *field, int type,
                                     const unsigned char *bytes, int len, int loc, int set);
  int  (*x509_set_issuer_name)(void *x, void *name);
  int  (*x509_sign)(void *x, void *pkey, const void *md);
  const void *(*tls_server_method)(void);
  void *(*ssl_ctx_new)(const void *meth);
  void (*ssl_ctx_free)(void *ctx);
  int  (*ssl_ctx_use_certificate)(void *ctx, void *x);
  int  (*ssl_ctx_use_privatekey)(void *ctx, void *pkey);
  void *(*ssl_new)(void *ctx);
  void (*ssl_free)(void *ssl);
  int  (*ssl_set_fd)(void *ssl, int fd);
  int  (*ssl_accept)(void *ssl);
  int  (*ssl_read)(void *ssl, void *buf, int num);
  int  (*ssl_write)(void *ssl, const void *buf, int num);
  int  (*ssl_shutdown)(void *ssl);
  int  (*ssl_get_error)(const void *ssl, int ret);
} CelTls;

static CelTls tlsApi;
static void *tlsCtx;

static void *dlSymQualquer(void *h, const char *const *nomes) {
  void *p = NULL;
  for (int i = 0; nomes[i] && !p; i++) p = dlsym(h, nomes[i]);
  return p;
}

static int tlsCarregar(void) {
  static const char *const CRYPTOS[] = {
#ifdef __APPLE__
    "libcrypto.3.dylib",
    "/opt/homebrew/opt/openssl@3/lib/libcrypto.3.dylib",
    "/usr/local/opt/openssl@3/lib/libcrypto.3.dylib",
    "libcrypto.1.1.dylib",
#endif
    "libcrypto.so.3", "libcrypto.so.1.1", "libcrypto.so", NULL
  };
  static const char *const SSLS[] = {
#ifdef __APPLE__
    "libssl.3.dylib",
    "/opt/homebrew/opt/openssl@3/lib/libssl.3.dylib",
    "/usr/local/opt/openssl@3/lib/libssl.3.dylib",
    "libssl.1.1.dylib",
#endif
    "libssl.so.3", "libssl.so.1.1", "libssl.so", NULL
  };
  static const char *const NB_SYMS[] = { "X509_getm_notBefore", "X509_get_notBefore", NULL };
  static const char *const NA_SYMS[] = { "X509_getm_notAfter", "X509_get_notAfter", NULL };
  static const char *const METH_SYMS[] = { "TLS_server_method", "SSLv23_server_method", NULL };

  if (tlsApi.carregado) return tlsApi.disponivel;
  tlsApi.carregado = 1;
  for (int i = 0; CRYPTOS[i] && !tlsApi.hCrypto; i++)
    tlsApi.hCrypto = dlopen(CRYPTOS[i], RTLD_NOW | RTLD_GLOBAL);
  for (int i = 0; SSLS[i] && !tlsApi.hSsl; i++)
    tlsApi.hSsl = dlopen(SSLS[i], RTLD_NOW | RTLD_LOCAL);
  if (!tlsApi.hCrypto) tlsApi.hCrypto = tlsApi.hSsl;
  if (!tlsApi.hCrypto || !tlsApi.hSsl) return 0;

  *(void **)(&tlsApi.evp_pkey_ctx_new_id) = dlsym(tlsApi.hCrypto, "EVP_PKEY_CTX_new_id");
  *(void **)(&tlsApi.evp_pkey_ctx_free) = dlsym(tlsApi.hCrypto, "EVP_PKEY_CTX_free");
  *(void **)(&tlsApi.evp_pkey_keygen_init) = dlsym(tlsApi.hCrypto, "EVP_PKEY_keygen_init");
  *(void **)(&tlsApi.evp_pkey_ctx_ctrl_str) = dlsym(tlsApi.hCrypto, "EVP_PKEY_CTX_ctrl_str");
  *(void **)(&tlsApi.evp_pkey_keygen) = dlsym(tlsApi.hCrypto, "EVP_PKEY_keygen");
  *(void **)(&tlsApi.evp_pkey_free) = dlsym(tlsApi.hCrypto, "EVP_PKEY_free");
  *(void **)(&tlsApi.evp_sha256) = dlsym(tlsApi.hCrypto, "EVP_sha256");
  *(void **)(&tlsApi.x509_new) = dlsym(tlsApi.hCrypto, "X509_new");
  *(void **)(&tlsApi.x509_free) = dlsym(tlsApi.hCrypto, "X509_free");
  *(void **)(&tlsApi.x509_set_version) = dlsym(tlsApi.hCrypto, "X509_set_version");
  *(void **)(&tlsApi.x509_get_serialNumber) = dlsym(tlsApi.hCrypto, "X509_get_serialNumber");
  *(void **)(&tlsApi.asn1_integer_set) = dlsym(tlsApi.hCrypto, "ASN1_INTEGER_set");
  *(void **)(&tlsApi.x509_gmtime_adj) = dlsym(tlsApi.hCrypto, "X509_gmtime_adj");
  *(void **)(&tlsApi.x509_get_notBefore) = dlSymQualquer(tlsApi.hCrypto, NB_SYMS);
  *(void **)(&tlsApi.x509_get_notAfter) = dlSymQualquer(tlsApi.hCrypto, NA_SYMS);
  *(void **)(&tlsApi.x509_set_pubkey) = dlsym(tlsApi.hCrypto, "X509_set_pubkey");
  *(void **)(&tlsApi.x509_get_subject_name) = dlsym(tlsApi.hCrypto, "X509_get_subject_name");
  *(void **)(&tlsApi.x509_name_add_entry_by_txt) = dlsym(tlsApi.hCrypto, "X509_NAME_add_entry_by_txt");
  *(void **)(&tlsApi.x509_set_issuer_name) = dlsym(tlsApi.hCrypto, "X509_set_issuer_name");
  *(void **)(&tlsApi.x509_sign) = dlsym(tlsApi.hCrypto, "X509_sign");

  *(void **)(&tlsApi.tls_server_method) = dlSymQualquer(tlsApi.hSsl, METH_SYMS);
  *(void **)(&tlsApi.ssl_ctx_new) = dlsym(tlsApi.hSsl, "SSL_CTX_new");
  *(void **)(&tlsApi.ssl_ctx_free) = dlsym(tlsApi.hSsl, "SSL_CTX_free");
  *(void **)(&tlsApi.ssl_ctx_use_certificate) = dlsym(tlsApi.hSsl, "SSL_CTX_use_certificate");
  *(void **)(&tlsApi.ssl_ctx_use_privatekey) = dlsym(tlsApi.hSsl, "SSL_CTX_use_PrivateKey");
  *(void **)(&tlsApi.ssl_new) = dlsym(tlsApi.hSsl, "SSL_new");
  *(void **)(&tlsApi.ssl_free) = dlsym(tlsApi.hSsl, "SSL_free");
  *(void **)(&tlsApi.ssl_set_fd) = dlsym(tlsApi.hSsl, "SSL_set_fd");
  *(void **)(&tlsApi.ssl_accept) = dlsym(tlsApi.hSsl, "SSL_accept");
  *(void **)(&tlsApi.ssl_read) = dlsym(tlsApi.hSsl, "SSL_read");
  *(void **)(&tlsApi.ssl_write) = dlsym(tlsApi.hSsl, "SSL_write");
  *(void **)(&tlsApi.ssl_shutdown) = dlsym(tlsApi.hSsl, "SSL_shutdown");
  *(void **)(&tlsApi.ssl_get_error) = dlsym(tlsApi.hSsl, "SSL_get_error");

  tlsApi.disponivel =
    tlsApi.evp_pkey_ctx_new_id && tlsApi.evp_pkey_ctx_free &&
    tlsApi.evp_pkey_keygen_init && tlsApi.evp_pkey_ctx_ctrl_str &&
    tlsApi.evp_pkey_keygen && tlsApi.evp_pkey_free && tlsApi.evp_sha256 &&
    tlsApi.x509_new && tlsApi.x509_free && tlsApi.x509_set_version &&
    tlsApi.x509_get_serialNumber && tlsApi.asn1_integer_set &&
    tlsApi.x509_gmtime_adj && tlsApi.x509_get_notBefore && tlsApi.x509_get_notAfter &&
    tlsApi.x509_set_pubkey && tlsApi.x509_get_subject_name &&
    tlsApi.x509_name_add_entry_by_txt && tlsApi.x509_set_issuer_name &&
    tlsApi.x509_sign && tlsApi.tls_server_method && tlsApi.ssl_ctx_new &&
    tlsApi.ssl_ctx_free && tlsApi.ssl_ctx_use_certificate &&
    tlsApi.ssl_ctx_use_privatekey && tlsApi.ssl_new && tlsApi.ssl_free &&
    tlsApi.ssl_set_fd && tlsApi.ssl_accept && tlsApi.ssl_read &&
    tlsApi.ssl_write && tlsApi.ssl_shutdown && tlsApi.ssl_get_error;
  return tlsApi.disponivel;
}

static void *criarTlsCtxEphemeral(void) {
  void *pctx = NULL, *pkey = NULL, *cert = NULL, *ctx = NULL;
  const void *meth;
  if (!tlsCarregar()) return NULL;
  pctx = tlsApi.evp_pkey_ctx_new_id(408 /* EVP_PKEY_EC */, NULL);
  if (!pctx) goto erro;
  if (tlsApi.evp_pkey_keygen_init(pctx) <= 0 ||
      tlsApi.evp_pkey_ctx_ctrl_str(pctx, "ec_paramgen_curve", "prime256v1") <= 0 ||
      tlsApi.evp_pkey_keygen(pctx, &pkey) <= 0 || !pkey) goto erro;
  cert = tlsApi.x509_new();
  if (!cert) goto erro;
  if (!tlsApi.x509_set_version(cert, 2) ||
      !tlsApi.asn1_integer_set(tlsApi.x509_get_serialNumber(cert), 1) ||
      !tlsApi.x509_gmtime_adj(tlsApi.x509_get_notBefore(cert), 0) ||
      !tlsApi.x509_gmtime_adj(tlsApi.x509_get_notAfter(cert), 86400) ||
      !tlsApi.x509_set_pubkey(cert, pkey)) goto erro;
  {
    void *nome = tlsApi.x509_get_subject_name(cert);
    if (!nome ||
        !tlsApi.x509_name_add_entry_by_txt(nome, "CN", 0x1001 /* MBSTRING_ASC */,
                                           (const unsigned char *)"nuvio.local", -1, -1, 0) ||
        !tlsApi.x509_set_issuer_name(cert, nome) ||
        tlsApi.x509_sign(cert, pkey, tlsApi.evp_sha256()) <= 0) goto erro;
  }
  meth = tlsApi.tls_server_method();
  if (!meth) goto erro;
  ctx = tlsApi.ssl_ctx_new(meth);
  if (!ctx ||
      tlsApi.ssl_ctx_use_certificate(ctx, cert) != 1 ||
      tlsApi.ssl_ctx_use_privatekey(ctx, pkey) != 1) {
    if (ctx) tlsApi.ssl_ctx_free(ctx);
    ctx = NULL;
  }
erro:
  if (cert) tlsApi.x509_free(cert);
  if (pkey) tlsApi.evp_pkey_free(pkey);
  if (pctx) tlsApi.evp_pkey_ctx_free(pctx);
  return ctx;
}

int celular_disponivel(void) { return 1; }
int celular_estado(void) { return atomic_load(&estado); }
int celular_conectado(void) { return atomic_load(&conectado); }
int celular_porta(void) { return porta; }
const char *celular_url(void) {
  int e = atomic_load(&estado);
  return e == CEL_ESPERANDO || (atomic_load(&sessao) && e == CEL_RECEBIDO) ? url : "";
}

int celular_pegar(char *dst, size_t n) {
  int r = 0;
  pthread_mutex_lock(&trava);
  if (temRecebido) {
    if (dst && n) snprintf(dst, n, "%s", recebido);
    zerarBytes(recebido, sizeof recebido);
    temRecebido = 0;
    r = 1;
  }
  pthread_mutex_unlock(&trava);
  return r;
}

int celular_segredo_disponivel(void) {
  // O certificado efemero local nao autentica a TV no navegador do celular.
  return 0;
}

int celular_restante_s(void) {
  time_t agora = time(NULL);
  return celular_url()[0] && expira > agora ? (int)(expira - agora) : 0;
}
void celular_teste_validade_s(int segundos) {
  testeValidadeS = segundos > 0 ? segundos : 0;
}

/* REGERAR SO O QUE NAO TEM VOLTA: vencido, bloqueado ou sem rede (abertura
 * falhou, nenhum fio), e nada recebido. Le e marca sob a mesma trava em que o
 * fio grava o RECEBIDO: um POST ja confirmado nunca e apagado por um retry, e
 * o fio, que so sai depois de gravar EXPIROU/FALHOU, nao aceita mais nada. */
int celular_reivindicar_regen(void) {
  int r = 0;
  pthread_mutex_lock(&trava);
  int e = atomic_load(&estado);
  if (!temRecebido && (e == CEL_EXPIROU || e == CEL_FALHOU || (e == CEL_PARADO && !fioVivo))) {
    atomic_store(&estado, CEL_PARADO);
    r = 1;
  }
  pthread_mutex_unlock(&trava);
  return r;
}

// --- IP da LAN ------------------------------------------------------------------
static int privado(in_addr_t a) {
  unsigned long h = ntohl(a);
  return (h >> 24) == 10 || (h >> 20) == 0xAC1 || (h >> 16) == 0xC0A8;
}
// 100.64.0.0/10, the carrier-grade NAT range: a TV whose only address is one
// of these (a provider handing it to home networks, or a VPN) had no private
// address and the log page never opened. Not reachable from the internet;
// only taken when the TV has no private address, and the page still needs
// the secret in the URL.
static int cgnat(in_addr_t a) {
  unsigned long h = ntohl(a);
  return (h >> 22) == (0x64400000UL >> 22);
}

// A ROTA PADRAO DIZ QUAL INTERFACE A TV USA: connect() num socket UDP so
// escolhe a rota, nao manda pacote nenhum (192.0.2.1 e TEST-NET, ninguem
// responde nem recebe). Sem rota padrao (rede so local), a primeira interface
// IPv4 privada que estiver de pe.
static int ipLan(char *dst, size_t n) {
#ifdef NV_CEL_TEST_LOOPBACK
  /* Explicit test builds only: CI has no LAN interface. Never a runtime option. */
  snprintf(dst, n, "127.0.0.1"); return 1;
#endif
  struct sockaddr_in alvo, eu;
  socklen_t tam = sizeof eu;
  struct ifaddrs *lista = NULL, *i;
  int s = socket(AF_INET, SOCK_DGRAM, 0), ok = 0;
  in_addr_t achou = 0;
  if (s >= 0) {
    memset(&alvo, 0, sizeof alvo);
    alvo.sin_family = AF_INET;
    alvo.sin_port = htons(9);
    inet_pton(AF_INET, "192.0.2.1", &alvo.sin_addr);
    if (!connect(s, (struct sockaddr *)&alvo, sizeof alvo) &&
        !getsockname(s, (struct sockaddr *)&eu, &tam) &&
        (privado(eu.sin_addr.s_addr) || cgnat(eu.sin_addr.s_addr)))
      achou = eu.sin_addr.s_addr;
    close(s);
  }
  if (!achou && !getifaddrs(&lista)) {
    in_addr_t reserva = 0;   /* first CGNAT address: used only with no private one */
    for (i = lista; i; i = i->ifa_next) {
      in_addr_t a;
      if (!i->ifa_addr || i->ifa_addr->sa_family != AF_INET) continue;
      if (!(i->ifa_flags & IFF_UP) || (i->ifa_flags & IFF_LOOPBACK)) continue;
      a = ((struct sockaddr_in *)i->ifa_addr)->sin_addr.s_addr;
      if (privado(a)) { achou = a; break; }
      if (!reserva && cgnat(a)) reserva = a;
    }
    freeifaddrs(lista);
    if (!achou && reserva) {
      achou = reserva;
      puts("[celular] no private address: using the carrier-grade NAT one (100.64.0.0/10)");
    }
  }
  if (achou) {
    struct in_addr a; a.s_addr = achou;
    ok = inet_ntop(AF_INET, &a, dst, (socklen_t)n) != NULL;
  } else {
    /* Say which IPv4 addresses the TV has (none, or only ones outside the
     * private ranges, e.g. 100.64.x.x from a carrier or a VPN). */
    size_t k = (size_t)snprintf(motivoFalha, sizeof motivoFalha, "no local network address");
    int vistos = 0;
    if (!getifaddrs(&lista)) {
      for (i = lista; i && k + 24 < sizeof motivoFalha; i = i->ifa_next) {
        char t[INET_ADDRSTRLEN];
        if (!i->ifa_addr || i->ifa_addr->sa_family != AF_INET || (i->ifa_flags & IFF_LOOPBACK)) continue;
        if (!inet_ntop(AF_INET, &((struct sockaddr_in *)i->ifa_addr)->sin_addr, t, sizeof t)) continue;
        k += (size_t)snprintf(motivoFalha + k, sizeof motivoFalha - k, "%s%s%s", vistos ? ", " : " (TV has ",
                              t, (i->ifa_flags & IFF_UP) ? "" : " down");
        vistos++;
      }
      freeifaddrs(lista);
    }
    if (vistos && k + 2 < sizeof motivoFalha) snprintf(motivoFalha + k, sizeof motivoFalha - k, ")");
    else if (!vistos) snprintf(motivoFalha + k, sizeof motivoFalha - k, " (no IPv4 address)");
  }
  return ok;
}

static int sessaoAtiva(void) {
  return sessao && celular_url()[0] && time(NULL) < expira;
}

static int estadoRedeSessao(void) {
  char ip[48], host[sizeof hostLan];
  if (!sessaoAtiva() || !ipLan(ip, sizeof ip)) return 0;
  snprintf(host, sizeof host, "%s:%d", ip, porta);
  return !strcmp(host, hostLan) ? 1 : -1;
}

int celular_sessao_rede(void) { return estadoRedeSessao() == 1; }
int celular_sessao_ip_mudou(void) { return estadoRedeSessao() < 0; }

// --- token ----------------------------------------------------------------------
// 31 simbolos sem os que se confundem (0/o, 1/l/i): quem nao tem camera digita
// o endereco. 8 deles = 39 bits.
static const char TOKEN_A[] = "abcdefghjkmnpqrstuvwxyz23456789";
static int gerarTokenEm(char *dst) {
  const char *A = TOKEN_A;
  unsigned char b[CEL_TOKEN_N * 2];
  int f = open("/dev/urandom", O_RDONLY), i, k = 0;
  size_t lidos = 0;
  if (f < 0) return 0;
  while (lidos < sizeof b) {
    ssize_t r = read(f, b + lidos, sizeof b - lidos);
    if (r <= 0) { close(f); return 0; }
    lidos += (size_t)r;
  }
  close(f);
  // Rejeicao (248 = 8 x 31) para nao enviesar os primeiros simbolos.
  for (i = 0; i < (int)sizeof b && k < CEL_TOKEN_N; i++)
    if (b[i] < 248) dst[k++] = A[b[i] % 31];
  dst[k] = 0;
  memset(b, 0, sizeof b);
  return k == CEL_TOKEN_N;
}
static int gerarToken(void) { return gerarTokenEm(token); }
static int tokenValido(const char *t) {
  size_t i;
  if (!t || strlen(t) != CEL_TOKEN_N) return 0;
  for (i = 0; i < CEL_TOKEN_N; i++) if (!strchr(TOKEN_A, t[i]) || !t[i]) return 0;
  return 1;
}
int celular_gerar_token(char *dst, size_t n) {
  char t[CEL_TOKEN_N + 1];
  if (!dst || n <= CEL_TOKEN_N || !gerarTokenEm(t)) { if (dst && n) dst[0] = 0; return 0; }
  snprintf(dst, n, "%s", t);
  memset(t, 0, sizeof t);
  return 1;
}
void celular_relatorio_fixo(const char *t, int p) {
  snprintf(tokenFixo, sizeof tokenFixo, "%s", tokenValido(t) ? t : "");
  portaFixa = p > 1024 && p < 65536 ? p : 0;
}

// --- paginas --------------------------------------------------------------------
static void escapar(char *dst, size_t n, const char *s) {
  size_t k = 0;
  for (; s && *s && k + 7 < n; s++) {
    const char *e = NULL;
    switch (*s) {
      case '<': e = "&lt;"; break;   case '>': e = "&gt;"; break;
      case '&': e = "&amp;"; break;  case '"': e = "&quot;"; break;
      case '\'': e = "&#39;"; break;
    }
    if (e) { size_t m = strlen(e); memcpy(dst + k, e, m); k += m; }
    else dst[k++] = *s;
  }
  dst[k] = 0;
}

// A PAGINA NO CELULAR, na linguagem 2.0 (ilha): fundo quase preto com UMA luz
// suave na cor de realce da TV num canto, e o conteudo num cartao-ilha (raio
// grande, sombra curta, sem contorno). A cor de realce entra por variaveis CSS
// (--a, --at, --l: ver estiloAcento). Tudo embutido: a pagina vem da TV pela
// rede local e a CSP abaixo (default-src 'none') nao deixa buscar nada, nem
// fonte nem imagem.
#define CEL_ESTILO \
  "<meta name=viewport content='width=device-width,initial-scale=1'>" \
  "<meta name=theme-color content='#0b0c0f'>" \
  "<style>*{box-sizing:border-box}html{background:#0b0c0f}" \
  "body{margin:0;min-height:100vh;font:17px -apple-system,system-ui,sans-serif;color:#fff;" \
  "background:radial-gradient(90%% 55%% at 100%% 0%%,var(--l) 0%%,rgba(11,12,15,0) 70%%),#0b0c0f;" \
  "background-attachment:fixed;overflow-x:hidden}" \
  "main{max-width:540px;margin:24px auto;width:calc(100%% - 32px);padding:30px 24px 26px;border-radius:28px;" \
  "background:rgba(20,21,25,.86);box-shadow:0 10px 28px rgba(0,0,0,.45)}" \
  ".k{font:600 12px system-ui,sans-serif;letter-spacing:.16em;color:rgba(255,255,255,.5);margin:0 0 10px}" \
  "h1{font-size:26px;line-height:1.2;font-weight:600;margin:0 0 12px;color:#fff}" \
  "p{color:rgba(255,255,255,.62);margin:0 0 20px;line-height:1.45}" \
  "textarea{display:block;width:100%%;min-height:9em;font:19px ui-monospace,monospace;padding:16px;border-radius:18px;" \
  "border:0;background:rgba(255,255,255,.06);color:#fff;outline:0}" \
  "textarea:focus{box-shadow:0 0 0 2px var(--a)}" \
  "textarea::placeholder{color:rgba(255,255,255,.4)}" \
  "button,.link{font:600 18px system-ui,sans-serif;padding:16px 22px;border-radius:999px;border:0;margin-top:14px;cursor:pointer}" \
  ".link{display:block;text-align:center;text-decoration:none}" \
  ".ok{background:var(--a);color:var(--at);width:100%%}" \
  ".ok:active{transform:scale(.98)}" \
  ".sec{background:rgba(255,255,255,.10);color:#fff}.r{display:flex;gap:8px}" \
  ".v{display:flex;flex-direction:column;align-items:center;text-align:center;margin-top:18vh}" \
  ".c{width:84px;height:84px;border-radius:50%%;background:var(--a);color:var(--at);font:700 44px system-ui;" \
  "display:flex;align-items:center;justify-content:center;margin:0 0 22px}" \
  ".v h1{margin:0}</style>"

#define CEL_MARCA "<div class=k>NUVIO LEGACY</div>"

// A cor de realce da TV como variaveis CSS: --a (cor), --at (tinta do rotulo
// sobre ela: preto ou branco pela luminancia) e --l (a luz do canto).
void ajustes_acento(float *r, float *g, float *b);
int  ajustes_tinta_foco(void);
static void estiloAcento(char *dst, size_t n) {
  float r = 0.9f, g = 0.9f, b = 0.9f;
  int R, G, B;
  ajustes_acento(&r, &g, &b);
  R = (int)(r * 255.0f + 0.5f); G = (int)(g * 255.0f + 0.5f); B = (int)(b * 255.0f + 0.5f);
  R = R < 0 ? 0 : R > 255 ? 255 : R; G = G < 0 ? 0 : G > 255 ? 255 : G; B = B < 0 ? 0 : B > 255 ? 255 : B;
  snprintf(dst, n, "<style>:root{--a:#%02x%02x%02x;--at:%s;--l:rgba(%d,%d,%d,.34)}</style>",
           R, G, B, ajustes_tinta_foco() > 128 ? "#fff" : "#111", R, G, B);
}

static void montarPaginas(const char *titulo) {
  char t[256], h1[256], ph[256], colar[96], enviar[128], fim[384], usado[384], cel[128], cv[128];
  int lang = ajustes_idioma();
  estiloAcento(cv, sizeof cv);
  escapar(t, sizeof t, i18n(titulo && *titulo ? titulo : "Digitar pelo celular"));
  escapar(cel, sizeof cel, i18n("Digitar pelo celular"));
  escapar(h1, sizeof h1, i18n("Cole ou digite o texto e envie. Ele aparece no campo da TV."));
  escapar(ph, sizeof ph, i18n("Toque e segure para colar"));
  escapar(colar, sizeof colar, i18n("Colar"));
  escapar(enviar, sizeof enviar, i18n("Enviar para a TV"));
  escapar(fim, sizeof fim, i18n("Enviado. Confira na TV."));
  escapar(usado, sizeof usado, i18n("Este endereço expirou ou já foi usado. Gere outro na TV."));
  // FORMULARIO COMUM, sem fetch: funciona em qualquer navegador de celular, com
  // ou sem JS. O unico JS e o botao Colar, que so aparece onde a area de
  // transferencia existe (no http da LAN o Safari e o Chrome a escondem: la a
  // pessoa toca e segura no campo).
  snprintf(pagina, sizeof pagina,
    "<!doctype html><html lang='%s'><head><meta charset=utf-8><title>%s</title>" CEL_ESTILO "%s"
    "</head><body><main>" CEL_MARCA "<h1>%s</h1><p>%s</p>"
    "<form method=post action='/%s' accept-charset=utf-8>"
    "<textarea name=t id=t maxlength=%d autocapitalize=off autocomplete=off autocorrect=off "
    "spellcheck=false placeholder='%s' autofocus></textarea>"
    "<div class=r><button type=button class=sec id=c hidden>%s</button></div>"
    "<button class=ok>%s</button></form></main>"
    "<script>var c=document.getElementById('c'),t=document.getElementById('t');"
    "if(navigator.clipboard&&navigator.clipboard.readText){c.hidden=false;"
    "c.onclick=function(){navigator.clipboard.readText().then(function(x){t.value=x;}).catch(function(){t.focus();});};}"
    "</script></body></html>",
    idioma_iso(lang), cel, cv, t, h1, token, PP_MODELO_MAX - 1, ph, colar, enviar);
  snprintf(pagEnviado, sizeof pagEnviado,
    "<!doctype html><html lang='%s'><head><meta charset=utf-8><title>%s</title>" CEL_ESTILO "%s"
    "</head><body><main class=v><div class=c>&#10003;</div>" CEL_MARCA
    "<h1>%s</h1></main></body></html>",
    idioma_iso(lang), cel, cv, fim);
  snprintf(pagUsado, sizeof pagUsado,
    "<!doctype html><html lang='%s'><head><meta charset=utf-8><title>%s</title>" CEL_ESTILO "%s"
    "</head><body><main>" CEL_MARCA "<h1>%s</h1></main></body></html>",
    idioma_iso(lang), cel, cv, usado);
}

static void montarPaginaSegredo(const char *titulo) {
  char t[256], h1[256], enviar[128], fim[384], usado[384], cel[128], cv[128];
  int lang = ajustes_idioma();
  estiloAcento(cv, sizeof cv);
  escapar(t, sizeof t, i18n(titulo && *titulo ? titulo : "Chave da API"));
  escapar(cel, sizeof cel, i18n("Chave da API"));
  escapar(h1, sizeof h1, i18n("Fica só nesta TV. Nunca sobe para a conta."));
  escapar(enviar, sizeof enviar, i18n("Enviar para a TV"));
  escapar(fim, sizeof fim, i18n("Enviado. Confira na TV."));
  escapar(usado, sizeof usado, i18n("Este endereço expirou ou já foi usado. Gere outro na TV."));
  snprintf(pagina, sizeof pagina,
    "<!doctype html><html lang='%s'><head><meta charset=utf-8><title>%s</title>" CEL_ESTILO "%s"
    "<style>input[type=password]{display:block;width:100%%;font:19px ui-monospace,monospace;padding:16px;"
    "border-radius:18px;border:0;background:rgba(255,255,255,.06);color:#fff;outline:0}"
    "input[type=password]:focus{box-shadow:0 0 0 2px var(--a)}</style>"
    "</head><body><main>" CEL_MARCA "<h1>%s</h1><p>%s</p>"
    "<form method=post action='/%s' accept-charset=utf-8>"
    "<input type=password name=t id=t maxlength=512 autocomplete=off autocapitalize=off autocorrect=off "
    "spellcheck=false autofocus>"
    "<button class=ok>%s</button></form></main></body></html>",
    idioma_iso(lang), cel, cv, t, h1, token, enviar);
  snprintf(pagEnviado, sizeof pagEnviado,
    "<!doctype html><html lang='%s'><head><meta charset=utf-8><title>%s</title>" CEL_ESTILO "%s"
    "</head><body><main class=v><div class=c>&#10003;</div>" CEL_MARCA
    "<h1>%s</h1></main></body></html>",
    idioma_iso(lang), cel, cv, fim);
  snprintf(pagUsado, sizeof pagUsado,
    "<!doctype html><html lang='%s'><head><meta charset=utf-8><title>%s</title>" CEL_ESTILO "%s"
    "</head><body><main>" CEL_MARCA "<h1>%s</h1></main></body></html>",
    idioma_iso(lang), cel, cv, usado);
}

// --- HTTP / HTTPS ---------------------------------------------------------------
static long agoraMs(void) {
  struct timeval tv;
  gettimeofday(&tv, NULL);
  return tv.tv_sec * 1000L + tv.tv_usec / 1000;
}

// Espera `fd` ficar legivel (eventos = POLLIN ou POLLOUT) ate `prazo` (ms absolutos).
static int esperarEv(int fd, short eventos, long prazo) {
  for (;;) {
    struct pollfd p[2];
    long falta = prazo - agoraMs();
    int r;
    if (falta <= 0) return 0;
    p[0].fd = fd; p[0].events = eventos; p[0].revents = 0;
    p[1].fd = acorda[0]; p[1].events = POLLIN; p[1].revents = 0;
    r = poll(p, 2, (int)(falta > 500 ? 500 : falta));
    if (r < 0 && errno == EINTR) continue;
    if (r < 0 || (p[1].revents & POLLIN)) return 0;
    if (p[0].revents & (eventos | POLLHUP | POLLERR | POLLNVAL)) return 1;
  }
}

static int esperar(int fd, long prazo) {
  return esperarEv(fd, POLLIN, prazo);
}

static ssize_t receberCanal(int c, void *ssl, char *buf, size_t cap, long prazo) {
  if (!ssl) {
    if (!esperar(c, prazo)) return 0;
    return recv(c, buf, cap, 0);
  }
  for (;;) {
    int n = tlsApi.ssl_read(ssl, buf, (int)cap);
    if (n > 0) return n;
    int err = tlsApi.ssl_get_error(ssl, n);
    if (err == 2 /* WANT_READ */) {
      if (!esperarEv(c, POLLIN, prazo)) return 0;
      continue;
    }
    if (err == 3 /* WANT_WRITE */) {
      if (!esperarEv(c, POLLOUT, prazo)) return 0;
      continue;
    }
    return -1;
  }
}

static int enviarTudo(int c, void *ssl, const char *b, size_t n) {
  while (n) {
    ssize_t w;
    if (!ssl) {
      w = send(c, b, n, MSG_NOSIGNAL);
      if (w < 0 && errno == EINTR) continue;
      if (w < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
        struct pollfd p[2] = {{c, POLLOUT, 0}, {acorda[0], POLLIN, 0}};
        long left = envioPrazo - agoraMs();
        if (left <= 0 || poll(p, 2, left > 250 ? 250 : (int)left) < 0 ||
            p[1].revents || (p[0].revents & (POLLERR | POLLHUP | POLLNVAL))) return 0;
        continue;
      }
      if (w <= 0) return 0;
    } else {
      int r = tlsApi.ssl_write(ssl, b, (int)(n > 16384 ? 16384 : n));
      if (r <= 0) {
        int err = tlsApi.ssl_get_error(ssl, r);
        if (err == 2 || err == 3) {
          if (!esperarEv(c, err == 2 ? POLLIN : POLLOUT, envioPrazo)) return 0;
          continue;
        }
        return 0;
      }
      w = r;
    }
    b += w; n -= (size_t)w;
  }
  return 1;
}

static void responder(int c, void *ssl, int cod, const char *corpo) {
  char cab[768];
  const char *txt = cod == 200 ? "OK" : cod == 403 ? "Forbidden" : cod == 404 ? "Not Found"
                  : cod == 405 ? "Method Not Allowed" : cod == 410 ? "Gone"
                  : cod == 413 ? "Payload Too Large" : "Bad Request";
  size_t n = corpo ? strlen(corpo) : 0;
  int k = snprintf(cab, sizeof cab,
    "HTTP/1.1 %d %s\r\nContent-Type: text/html; charset=utf-8\r\nContent-Length: %zu\r\n"
    "Cache-Control: no-store\r\nX-Content-Type-Options: nosniff\r\nReferrer-Policy: same-origin\r\n"
    "X-Frame-Options: DENY\r\n"
    "Content-Security-Policy: default-src 'none'; style-src 'unsafe-inline'; %s"
    "%sform-action 'self'; frame-ancestors 'none'\r\n"
    "%sConnection: close\r\n\r\n", cod, txt, n,
    imagens ? "img-src https:; " : "",
    segredo ? "" : "script-src 'unsafe-inline'; connect-src 'self'; ",
    cod == 405 ? (relatorio ? "Allow: GET, HEAD\r\n" : "Allow: GET, HEAD, POST\r\n") : "");
  enviarTudo(c, ssl, cab, (size_t)k);
  if (n) enviarTudo(c, ssl, corpo, n);
}

/* No log data is interpolated into HTML or script. textContent prevents XSS.
 * The browser owns filtering memory, not the TV. No external services/assets. */
static const char paginaRelatorio[] =
  "<!doctype html><html lang=en><meta charset=utf-8>"
  "<meta name=viewport content='width=device-width,initial-scale=1'>"
  "<title>Nuvio diagnostics</title><style>body{background:#11151c;color:#e8edf4;"
  "font:16px system-ui;margin:24px}header{position:sticky;top:0;background:#11151c;padding:12px 0}"
  "input,a,button{font:inherit;padding:10px;border-radius:8px;margin:4px;color:inherit;background:#263449}"
  "pre{white-space:pre-wrap;overflow-wrap:anywhere;font:13px ui-monospace,monospace;line-height:1.6}"
  "input{width:min(420px,80vw)}p{color:#aebaca}</style><header><h1>Nuvio diagnostics</h1>"
  "<p>All categories. Frozen snapshot, not live. Recognized secrets are masked. Review before sharing.</p>"
  "<a href='?download=1'>Download .txt</a><button id=copy>Copy filtered log</button><br>"
  "<input id=q placeholder='Filter, e.g. dts, error, failover, playback-diag'><span id=count></span>"
  "</header><pre id=log>Loading snapshot...</pre><script>"
  "let lines=[],shown='';const log=document.getElementById('log'),q=document.getElementById('q');"
  "function show(){let term=q.value.toLowerCase(),a=lines.filter(x=>x.toLowerCase().includes(term));"
  "shown=a.join('\\n');log.textContent=shown;document.getElementById('count').textContent=a.length+' lines';}"
  "q.oninput=show;fetch('?text=1',{cache:'no-store'}).then(r=>{if(!r.ok)throw Error();return r.text()})"
  ".then(t=>{lines=t.split('\\n');show()}).catch(()=>{log.textContent='Snapshot unavailable. Reopen export on TV.'});"
  "document.getElementById('copy').onclick=()=>{if(navigator.clipboard){navigator.clipboard.writeText(shown)"
  ".catch(()=>alert('Use Download .txt or select the text.'));}else alert('Use Download .txt or select the text.');};"
  "</script></html>";

static void responderRelatorio(int c, int text, int download, int head) {
  char cab[1024], b[8192];
  size_t n;
  long length;
  if (text || download) {
    if (fseek(relatorio, 0, SEEK_END) || (length = ftell(relatorio)) < 0 ||
        fseek(relatorio, 0, SEEK_SET)) { responder(c, NULL, 400, NULL); return; }
  } else length = (long)strlen(paginaRelatorio);
  n = (size_t)snprintf(cab, sizeof cab,
    "HTTP/1.1 200 OK\r\nContent-Type: %s; charset=utf-8\r\nContent-Length: %ld\r\n"
    "Cache-Control: no-store\r\nX-Content-Type-Options: nosniff\r\nReferrer-Policy: no-referrer\r\n"
    "X-Frame-Options: DENY\r\nContent-Security-Policy: default-src 'none'; "
    "style-src 'unsafe-inline'; script-src 'unsafe-inline'; connect-src 'self'; frame-ancestors 'none'\r\n"
    "%sConnection: close\r\n\r\n", text || download ? "text/plain" : "text/html", length,
    download ? "Content-Disposition: attachment; filename=\"nuvio-diagnostics.txt\"\r\n" : "");
  if (!enviarTudo(c, NULL, cab, n) || head) return;
  if (!text && !download) { enviarTudo(c, NULL, paginaRelatorio, (size_t)length); return; }
  while ((n = fread(b, 1, sizeof b, relatorio))) if (!enviarTudo(c, NULL, b, n)) break;
}

// Valor do cabecalho `nome` (sem diferenciar caixa) em `cab`, copiado para dst.
static int cabecalho(const char *cab, const char *nome, char *dst, size_t n) {
  size_t m = strlen(nome);
  const char *p = cab;
  while ((p = strstr(p, "\r\n")) != NULL) {
    p += 2;
    if (!strncasecmp(p, nome, m) && p[m] == ':') {
      const char *v = p + m + 1, *f;
      while (*v == ' ' || *v == '\t') v++;
      f = strstr(v, "\r\n");
      if (!f) f = v + strlen(v);
      snprintf(dst, n, "%.*s", (int)(f - v), v);
      return 1;
    }
  }
  return 0;
}

static int hex(int c) {
  return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10
       : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
}

// Campo `t` de um corpo x-www-form-urlencoded, decodificado no lugar em dst.
static void campoT(const char *corpo, char *dst, size_t n) {
  const char *p = corpo;
  size_t k = 0;
  dst[0] = 0;
  while (p && *p) {
    if (p[0] == 't' && p[1] == '=') {
      p += 2;
      while (*p && *p != '&' && k + 1 < n) {
        if (*p == '+') { dst[k++] = ' '; p++; }
        else if (*p == '%' && hex(p[1]) >= 0 && hex(p[2]) >= 0) {
          dst[k++] = (char)(hex(p[1]) * 16 + hex(p[2])); p += 3;
        } else dst[k++] = *p++;
      }
      break;
    }
    p = strchr(p, '&');
    if (p) p++;
  }
  dst[k] = 0;
}

// Tira espaco/quebra das pontas: o celular cola "chave\n" e o teclado do
// Android completa com espaco.
static void aparar(char *s) {
  size_t i = 0, n = strlen(s);
  while (n && isspace((unsigned char)s[n - 1])) s[--n] = 0;
  while (s[i] && isspace((unsigned char)s[i])) i++;
  if (i) memmove(s, s + i, n - i + 1);
}

// Sob trava, junto com a leitura do estado ou a entrega do POST. Antes da
// primeira renovacao continuam valendo os pedidos sem versao (Guia, editor).
static int rodadaConfere(const char *consulta) {
  char esperada[16];
  if (!rodada) return 1;
  snprintf(esperada, sizeof esperada, "r=%u", rodada);
  return consulta && !strcmp(consulta, esperada);
}

// Atende UMA conexao. 1 = recebeu o texto (o servidor pode fechar).
static int atender(int c, void *ssl, int *erros) {
  static char cab[CEL_CAB_MAX + 1], corpo[CEL_CORPO_MAX * 3 + 1];
  char metodo[8], caminho[128], host[96], orig[128], tam[24], tipo[96];
  char copia[sizeof pagina];
  long prazo = agoraMs() + CEL_PRAZO_MS, cl;
  size_t n = 0, fimCab, temCorpo = 0;
  char *sep, *consulta;
  int r = 0, download = 0, text = 0;
  envioPrazo = agoraMs() + 30000;
  memset(cab, 0, sizeof cab);
  for (;;) {
    ssize_t k;
    if (n >= CEL_CAB_MAX) { responder(c, ssl, 400, NULL); goto limpar; }
    k = receberCanal(c, ssl, cab + n, CEL_CAB_MAX - n, prazo);
    if (k <= 0) goto limpar;
    n += (size_t)k; cab[n] = 0;
    if ((sep = strstr(cab, "\r\n\r\n")) != NULL) break;
  }
  fimCab = (size_t)(sep - cab) + 4;
  temCorpo = n - fimCab;
  *sep = 0;   // cab agora e so a linha do pedido + cabecalhos
  if (sscanf(cab, "%7s %127s", metodo, caminho) != 2) { responder(c, ssl, 400, NULL); goto limpar; }

  // HOST E ORIGIN: so o endereco do QR (ou o 127.0.0.1 dos testes). Um site
  // aberto no celular que tentasse falar com a TV por outro nome (rebinding)
  // ou de outra origem para aqui.
  if (!cabecalho(cab, "Host", host, sizeof host) ||
      (strcmp(host, hostLan) && strcmp(host, hostLocal))) {
    puts("[celular] recusado: Host de fora");
    responder(c, ssl, 403, pagUsado);
    goto limpar;
  }
  if (cabecalho(cab, "Origin", orig, sizeof orig)) {
    char o2[96];
    snprintf(o2, sizeof o2, "%s://%s", segredo ? "https" : "http", hostLocal);
    // "Referrer-Policy: same-origin" (e nao no-referrer) e o que faz o
    // navegador mandar o Origin de verdade no POST do formulario: com
    // no-referrer o Chrome manda "Origin: null" e o envio era recusado
    // (medido no Chrome, 02/10).
    if (strcmp(orig, origem) && strcmp(orig, o2)) {
      puts("[celular] recusado: Origin de fora");
      responder(c, ssl, 403, pagUsado);
      goto limpar;
    }
  }
  consulta = strchr(caminho, '?');
  if (consulta) {
    *consulta++ = 0;
    download = !strcmp(consulta, "download=1");
    text = !strcmp(consulta, "text=1");
  }
  if (sessao && !relatorio && !segredo) {
    char cam[CEL_TOKEN_N + 4];
    snprintf(cam, sizeof cam, "/%s/s", token);
    if (!strcmp(caminho, cam)) {
      if (strcmp(metodo, "GET") && strcmp(metodo, "HEAD")) { responder(c, ssl, 405, NULL); goto limpar; }
      if (metodo[0] == 'G') atomic_store(&conectado, 1);
      pthread_mutex_lock(&trava);
      if (consulta && !rodadaConfere(consulta)) {
        pthread_mutex_unlock(&trava);
        responder(c, ssl, 410, NULL);
        goto limpar;
      }
      snprintf(copia, sizeof copia, "%s", statusTxt);
      pthread_mutex_unlock(&trava);
      responder(c, ssl, 200, metodo[0] == 'G' ? copia : NULL);
      goto limpar;
    }
  }
  if (caminho[0] != '/' || strcmp(caminho + 1, token)) {
    if (strcmp(caminho, "/favicon.ico")) (*erros)++;
    responder(c, ssl, 404, NULL);
    goto limpar;
  }
  if (relatorio) {
    if (strcmp(metodo, "GET") && strcmp(metodo, "HEAD")) { responder(c, ssl, 405, NULL); goto limpar; }
    responderRelatorio(c, text, download, !strcmp(metodo, "HEAD"));
    goto limpar;
  }
  if (!strcmp(metodo, "GET") || !strcmp(metodo, "HEAD")) {
    // Sem IP de quem pediu: so que a pagina chegou ao celular. E esta linha
    // que diz, no log de uma LG/Samsung, se a rede da TV deixa entrar.
    if (metodo[0] == 'G') { atomic_store(&conectado, 1); puts("[celular] pagina aberta"); }
    // O envio pode esperar pelo celular. Nunca segurar a trava durante a rede.
    pthread_mutex_lock(&trava);
    snprintf(copia, sizeof copia, "%s", pagina);
    pthread_mutex_unlock(&trava);
    responder(c, ssl, 200, metodo[0] == 'G' ? copia : NULL);
    goto limpar;
  }
  if (strcmp(metodo, "POST")) { responder(c, ssl, 405, NULL); goto limpar; }

  // POST: tamanho declarado, dentro do teto, e corpo de formulario.
  if (!cabecalho(cab, "Content-Length", tam, sizeof tam)) { responder(c, ssl, 400, pagUsado); goto limpar; }
  cl = strtol(tam, NULL, 10);
  // Urlencoded triplica no pior caso (%XX); o teto e do texto DECODIFICADO.
  if (cl < 0 || cl > CEL_CORPO_MAX * 3) { responder(c, ssl, 413, NULL); goto limpar; }
  if (cabecalho(cab, "Content-Type", tipo, sizeof tipo) &&
      strncasecmp(tipo, "application/x-www-form-urlencoded", 33)) { responder(c, ssl, 400, NULL); goto limpar; }
  if (temCorpo > (size_t)cl) temCorpo = (size_t)cl;
  memcpy(corpo, cab + fimCab, temCorpo);
  while ((long)temCorpo < cl) {
    ssize_t k = receberCanal(c, ssl, corpo + temCorpo, (size_t)cl - temCorpo, prazo);
    if (k <= 0) goto limpar;
    temCorpo += (size_t)k;
  }
  corpo[temCorpo] = 0;
  pthread_mutex_lock(&trava);
  if (!rodadaConfere(consulta)) {
    pthread_mutex_unlock(&trava);
    responder(c, ssl, 410, NULL);
    goto limpar;
  }
  if(temRecebido){
    pthread_mutex_unlock(&trava);
    responder(c,ssl,409,NULL);goto limpar;
  }
  campoT(corpo, recebido, sizeof recebido);
  if (!segredo) aparar(recebido);
  r = recebido[0] != 0;
  temRecebido = r;
  if (r) atomic_store(&estado, CEL_RECEBIDO);
  else snprintf(copia, sizeof copia, "%s", pagina);
  if (!segredo) printf("[celular] recebido %zu bytes\n", strlen(recebido));
  pthread_mutex_unlock(&trava);
  responder(c, ssl, 200, r ? pagEnviado : copia);
limpar:
  zerarBytes(cab, sizeof cab);
  zerarBytes(corpo, sizeof corpo);
  return r;
}

static int tlsAceitarComPrazo(void *ssl, int c, long prazo) {
  for (;;) {
    int r = tlsApi.ssl_accept(ssl);
    if (r == 1) return 1;
    int err = tlsApi.ssl_get_error(ssl, r);
    if (err == 2 || err == 3) {
      if (!esperarEv(c, err == 2 ? POLLIN : POLLOUT, prazo)) return 0;
      continue;
    }
    return 0;
  }
}

static void *servir(void *arg) {
  int erros = 0;
  (void)arg;
  for (;;) {
    int e = atomic_load(&estado);
    if (!(e == CEL_ESPERANDO || (atomic_load(&sessao) && e == CEL_RECEBIDO))) break;
    struct pollfd p[2];
    int r;
    if (time(NULL) >= expira) {
      pthread_mutex_lock(&trava);
      atomic_store(&estado, CEL_EXPIROU);
      pthread_mutex_unlock(&trava);
      puts("[celular] expirou");
      break;
    }
    p[0].fd = ouvir; p[0].events = POLLIN; p[0].revents = 0;
    p[1].fd = acorda[0]; p[1].events = POLLIN; p[1].revents = 0;
    r = poll(p, 2, 200);
    if (r < 0 && errno == EINTR) continue;
    if (r < 0 || (p[1].revents & POLLIN)) break;
    if (p[0].revents & POLLIN) {
      int c = accept(ouvir, NULL, NULL);
      if (c < 0) continue;
      fcntl(c, F_SETFL, fcntl(c, F_GETFL, 0) | O_NONBLOCK);
#ifdef SO_NOSIGPIPE
      { int um = 1; setsockopt(c, SOL_SOCKET, SO_NOSIGPIPE, &um, sizeof um); }
#endif
      if (segredo && tlsCtx) {
        void *ssl = tlsApi.ssl_new(tlsCtx);
        int fim = 0;
        if (ssl) {
          tlsApi.ssl_set_fd(ssl, c);
          if (tlsAceitarComPrazo(ssl, c, agoraMs() + CEL_PRAZO_MS)) {
            fim = atender(c, ssl, &erros);
            tlsApi.ssl_shutdown(ssl);
          }
          tlsApi.ssl_free(ssl);
        }
        close(c);
        if (fim) break;
      } else {
        if (atender(c, NULL, &erros) && !sessao) { close(c); break; }
        close(c);
      }
      if (erros >= CEL_ERROS_MAX) {
        pthread_mutex_lock(&trava);
        atomic_store(&estado, CEL_FALHOU);
        pthread_mutex_unlock(&trava);
        puts("[celular] caminhos errados demais: servidor fechado");
        break;
      }
    }
  }
  return NULL;
}

void celular_fechar(void) {
  if (fioVivo) {
    if (acorda[1] >= 0) { char b = 1; ssize_t w = write(acorda[1], &b, 1); (void)w; }
    pthread_join(fio, NULL);
    fioVivo = 0;
  }
  if (tlsCtx) { tlsApi.ssl_ctx_free(tlsCtx); tlsCtx = NULL; }
  if (relatorio) { fclose(relatorio); relatorio = NULL; }
  if (ouvir >= 0) { close(ouvir); ouvir = -1; }
  if (acorda[0] >= 0) { close(acorda[0]); close(acorda[1]); acorda[0] = acorda[1] = -1; }
  pthread_mutex_lock(&trava);
  zerarBytes(recebido, sizeof recebido);
  temRecebido = 0;
  statusTxt[0] = 0;
  rodada = 0;
  pthread_mutex_unlock(&trava);
  sessao = 0;
  segredo = 0;
  imagens = 0;
  atomic_store(&conectado, 0);
  zerarBytes(token, sizeof token);
  zerarBytes(pagina, sizeof pagina);
  url[0] = 0;
  porta = 0;
  atomic_store(&estado, CEL_PARADO);
}

int celular_abrir_pagina(const char *titulo,const char *html,const char *enviado) {
  celular_fechar();
  proximaPagina=html;proximaEnviado=enviado;
  int ok=celular_abrir(titulo);
  proximaPagina=proximaEnviado=NULL;
  return ok;
}

int celular_abrir_sessao(const char *titulo,const char *html) {
  proximaSessao=1;
  int ok=celular_abrir_pagina(titulo,html,"ok");
  proximaSessao=0;
  return ok;
}

void celular_sessao_opcoes(int validade_s, int imgs) {
  proximaValidade = validade_s > 0 ? validade_s : 0;
  proximaImagens = imgs != 0;
}

int celular_sessao_renovar(const char *html, const char *status) {
  char *marca;
  size_t nHtml = html ? strlen(html) : 0;
  size_t nStatus = status ? strlen(status) : 0;
  if (!nHtml || nHtml >= sizeof pagina || !nStatus || nStatus >= sizeof statusTxt) return 0;

  pthread_mutex_lock(&trava);
  if (!sessaoAtiva()) {
    pthread_mutex_unlock(&trava);
    return 0;
  }
  rodada++;
  memcpy(pagina, html, nHtml + 1);
  marca = strstr(pagina, CEL_SESSAO_RODADA);
  if (marca) {
    char atributo[sizeof CEL_SESSAO_RODADA];
    snprintf(atributo, sizeof atributo, "data-rodada=\"%010u\"", rodada);
    memcpy(marca, atributo, sizeof atributo - 1);
  }
  memcpy(statusTxt, status, nStatus + 1);
  zerarBytes(recebido, sizeof recebido);
  temRecebido = 0;
  atomic_store(&estado, CEL_ESPERANDO);
  pthread_mutex_unlock(&trava);
  return 1;
}

void celular_status(const char *s) {
  pthread_mutex_lock(&trava);
  snprintf(statusTxt,sizeof statusTxt,"%s",s&&strlen(s)<sizeof statusTxt?s:"{\"s\":\"err\"}");
  pthread_mutex_unlock(&trava);
}

static int abrir(const char *titulo,const char *destino,const char *snapshot) {
  struct sockaddr_in a;
  socklen_t tam = sizeof a;
  char ip[48];
  int um = 1;
  int ehSeg = proximaSegredo && !destino && !snapshot;
  proximaSegredo = 0;
  celular_fechar();
  motivoFalha[0] = 0;
  if (ehSeg) {
    tlsCtx = criarTlsCtxEphemeral();
    if (!tlsCtx) { snprintf(motivoFalha, sizeof motivoFalha, "tls unavailable"); return 0; }
    segredo = 1;
  }
  if (!ipLan(ip, sizeof ip)) { printf("[celular] sem IP de rede local: %s\n", motivoFalha); celular_fechar(); return 0; }
  if ((snapshot && tokenValido(tokenFixo)) || (lanFixoAtivo && tokenValido(tokenFixo)))
    snprintf(token, sizeof token, "%s", tokenFixo);
  else if (!gerarToken()) { snprintf(motivoFalha, sizeof motivoFalha, "no random source"); celular_fechar(); return 0; }
  if (pipe(acorda)) { acorda[0] = acorda[1] = -1; snprintf(motivoFalha, sizeof motivoFalha, "pipe errno %d", errno); celular_fechar(); return 0; }
  ouvir = socket(AF_INET, SOCK_STREAM, 0);
  if (ouvir < 0) { snprintf(motivoFalha, sizeof motivoFalha, "socket errno %d", errno); celular_fechar(); return 0; }
  setsockopt(ouvir, SOL_SOCKET, SO_REUSEADDR, &um, sizeof um);
  memset(&a, 0, sizeof a);
  a.sin_family = AF_INET;
  a.sin_addr.s_addr = htonl(INADDR_ANY);   // a LAN e o 127.0.0.1 dos testes
  a.sin_port = 0;                          // porta livre, do sistema
  // DIAGNOSTICO: a porta fixa primeiro (endereco de favorito); ocupada, a do
  // sistema, e o cartao mostra o endereco novo.
  if ((snapshot && portaFixa) || (lanFixoAtivo && portaFixa)) {
    a.sin_port = htons((unsigned short)portaFixa);
    if (bind(ouvir, (struct sockaddr *)&a, sizeof a)) {
      printf("[celular] porta fixa %d ocupada (errno %d): porta do sistema\n", portaFixa, errno);
      close(ouvir);
      ouvir = socket(AF_INET, SOCK_STREAM, 0);
      if (ouvir < 0) { snprintf(motivoFalha, sizeof motivoFalha, "socket errno %d", errno); celular_fechar(); return 0; }
      setsockopt(ouvir, SOL_SOCKET, SO_REUSEADDR, &um, sizeof um);
      a.sin_port = 0;
    } else goto ligado;
  }
  if (bind(ouvir, (struct sockaddr *)&a, sizeof a)) goto falhou;
ligado:
  if (listen(ouvir, 4) ||
      getsockname(ouvir, (struct sockaddr *)&a, &tam)) {
falhou:
    snprintf(motivoFalha, sizeof motivoFalha, "no free port (errno %d)", errno);
    printf("[celular] servidor nao subiu (errno %d)\n", errno);
    celular_fechar();
    return 0;
  }
  porta = ntohs(a.sin_port);
  snprintf(hostLan, sizeof hostLan, "%s:%d", ip, porta);
  snprintf(hostLocal, sizeof hostLocal, "127.0.0.1:%d", porta);
  snprintf(origem, sizeof origem, "%s://%s", segredo ? "https" : "http", hostLan);
  snprintf(url, sizeof url, "%s://%s/%s", segredo ? "https" : "http", hostLan, token);
  if (snapshot) {
    relatorio = fopen(snapshot, "rb");
    if (!relatorio) { snprintf(motivoFalha, sizeof motivoFalha, "log copy unreadable (errno %d)", errno); celular_fechar(); return 0; }
  } else if (segredo) {
    montarPaginaSegredo(titulo);
  } else {
    montarPaginas(titulo);
    if(destino) {
      char escaped[16384], title[512], label[512], cv[128];
      escapar(escaped,sizeof escaped,destino); escapar(title,sizeof title,titulo);
      escapar(label,sizeof label,i18n("Abrir no celular"));
      estiloAcento(cv, sizeof cv);
      snprintf(pagina, sizeof pagina,
        "<!doctype html><html lang='%s'><head><meta charset=utf-8><title>%s</title>" CEL_ESTILO "%s"
        "</head><body><main><h1>%s</h1><a class=\"ok link\" rel=\"noreferrer noopener\" href=\"%s\">%s</a>"
        "</main></body></html>", idioma_iso(ajustes_idioma()), title, cv, title, escaped, label);
    }
    if(proximaPagina)snprintf(pagina,sizeof pagina,"%s",proximaPagina);
    if(proximaEnviado)snprintf(pagEnviado,sizeof pagEnviado,"%s",proximaEnviado);
    proximaPagina=proximaEnviado=NULL;
  }
  expira = time(NULL) + (snapshot ? CEL_VALIDADE_RELATORIO_S : (testeValidadeS > 0 ? testeValidadeS : CEL_VALIDADE_S));
  atomic_store(&estado, CEL_ESPERANDO);
  atomic_store(&sessao, snapshot ? 0 : proximaSessao);
  if (sessao) {
    if (proximaValidade) expira = time(NULL) + proximaValidade;
    imagens = proximaImagens;
  }
  proximaValidade = proximaImagens = 0;
  if (pthread_create(&fio, NULL, servir, NULL)) { snprintf(motivoFalha, sizeof motivoFalha, "no thread"); celular_fechar(); return 0; }
  fioVivo = 1;
  // Sem IP nem token no log: so que subiu.
  printf("[celular] servidor no ar (porta %d)\n", porta);
  return 1;
}
int celular_abrir(const char *titulo) { return abrir(titulo,NULL,NULL); }
int celular_abrir_digitar(const char *titulo) {
  int ok;
  lanFixoAtivo = portaFixa || tokenFixo[0];
  ok = abrir(titulo, NULL, NULL);
  lanFixoAtivo = 0;
  return ok;
}
int celular_abrir_relatorio(const char *snapshot) {
  return snapshot && *snapshot ? abrir("Export diagnostics", NULL, snapshot) : 0;
}
int celular_abrir_link(const char *titulo,const char *destino) {
  if(!destino || strlen(destino)>2047 || (strncmp(destino,"https://",8) && strncmp(destino,"http://",7))) return 0;
  const char *p=strstr(destino,"://")+3, *end=p+strcspn(p,"/?#");
  if(p==end || memchr(p,'@',end-p)) return 0;
  for(const unsigned char *q=(const unsigned char *)destino;*q;q++) if(*q<=32 || *q==127 || *q=='\\') return 0;
  return abrir(titulo,destino,NULL);
}

int celular_abrir_segredo(const char *titulo) {
  int ok;
  if (!celular_segredo_disponivel()) {
    snprintf(motivoFalha, sizeof motivoFalha, "trusted TLS identity unavailable");
    return 0;
  }
  proximaSegredo = 1;
  ok = abrir(titulo, NULL, NULL);
  proximaSegredo = 0;
  return ok;
}
#endif
