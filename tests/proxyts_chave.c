// A URL local do proxy so serve a quem a recebeu: o loopback e de todos os apps
// do aparelho, e o numero da sessao se adivinha. Fonte falsa, sem rede de fora.
#include "../src/proxyts.c"
#include <assert.h>

int ajustes_livetv_resolucao(void) { return 0; }
#define FONTE "http://painel.invalid/live/usuario/senha/9.ts"

static int fonteTs;
char *rede_baixar_trecho_st(const char *url, int segundos, long long ini, long long fim,
                            long *n, int *st, int *erro, char *final, unsigned nf) {
  char *b = calloc(1, 188 * 5);
  (void)url; (void)segundos; (void)ini; (void)fim; (void)nf;
  assert(b);
  for (int i = 0; fonteTs && i < 5; i++) b[i * 188] = 0x47;
  *n = 188 * 5; *st = 200; *erro = 0; final[0] = 0;
  return b;
}
int rede_url_final_cab(const char *url, int segundos, const char *const *cab, char *dst, unsigned tam, int *st) {
  (void)url; (void)segundos; (void)cab; (void)st;
  if (dst && tam) dst[0] = 0;
  return 0;
}
int rede_baixar_fluxo(const char *url, int segundos, const char *const *cab,
                      int (*cb)(const char *dados, size_t n, void *u), void *u,
                      long long maxBytes, int *status, long long *bytes) {
  char b[188 * 20] = {0};
  (void)url; (void)segundos; (void)cab; (void)maxBytes;
  for (int i = 0; i < 20; i++) b[i * 188] = 0x47;
  *status = 200; *bytes = 0;
  while (cb(b, sizeof b, u)) usleep(5000);
  return 1;
}
char *rede_baixar_bin_medido_controle(const char *url, int segundos, const char *const *cab,
                                      const RedeControle *ctl, long *n, RedeMedida *md) {
  (void)url; (void)segundos; (void)cab; (void)ctl; (void)md;
  *n = 0; return NULL;
}
void rede_parar_quando(int (*fn)(void *), void *u) { (void)fn; (void)u; }
const char *i18n(const char *s) { return s; }

// O status HTTP de um GET de verdade; `resp` fica com o comeco da resposta.
static int pedir(const char *caminho, const char *extra, char *resp, size_t nr) {
  struct sockaddr_in a = { .sin_family = AF_INET };
  struct timeval tv = {5, 0};
  char req[600];
  size_t tot = 0;
  ssize_t r;
  int s = socket(AF_INET, SOCK_STREAM, 0), st = 0;
  a.sin_port = htons((unsigned short)porta);
  a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  assert(s >= 0 && !connect(s, (struct sockaddr *)&a, sizeof a));
  setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
  snprintf(req, sizeof req, "GET %s HTTP/1.1\r\nHost: 127.0.0.1\r\n%s\r\n", caminho, extra);
  assert(send(s, req, strlen(req), 0) == (ssize_t)strlen(req));
  while (tot + 1 < nr && (r = recv(s, resp + tot, nr - 1 - tot, 0)) > 0) {
    tot += (size_t)r; resp[tot] = 0;
    if (strstr(resp, "\r\n\r\n")) break;
  }
  resp[tot] = 0;
  close(s);
  sscanf(resp, "HTTP/1.1 %d", &st);
  return st;
}
static const char *caminho(const char *url) { return strstr(url, "/live.ts"); }

int main(void) {
  char url[96], outra[96], tsu[96], p[200], r[1024];
  char *k;
  signal(SIGPIPE, SIG_IGN);
  assert(!proxyts_url(FONTE, url, 79));   // nunca uma URL cortada
  assert(proxyts_url(FONTE, url, sizeof url) && proxyts_e_url(url));
  k = strstr(url, "&k=");
  assert(k && strlen(k) == 3 + 16);

  // 1. A fonte vira 302 com o endereco do painel: so para quem tem a chave.
  snprintf(p, sizeof p, "/live.ts?s=%u", atomic_load(&sessaoAtual));
  assert(pedir(p, "", r, sizeof r) == 404 && !strstr(r, "senha"));
  strcat(p, "&k=");
  assert(pedir(p, "", r, sizeof r) == 404);
  strcat(p, "0");
  assert(pedir(p, "", r, sizeof r) == 404);
  snprintf(p, sizeof p, "%s", caminho(url));
  p[strlen(p) - 1] = p[strlen(p) - 1] == '0' ? '1' : '0';
  assert(pedir(p, "", r, sizeof r) == 404 && !strstr(r, "senha"));
  // Fora da linha do pedido a chave nao vale.
  snprintf(p, sizeof p, "/live.ts?s=%u", atomic_load(&sessaoAtual));
  { char cab[120]; snprintf(cab, sizeof cab, "Referer: x%s\r\n", k); assert(pedir(p, cab, r, sizeof r) == 404); }
  assert(pedir(caminho(url), "", r, sizeof r) == 302 && strstr(r, "Location: " FONTE));

  // 2. O fluxo, e a volta ao vivo do timeshift com a chave da mesma sessao.
  fonteTs = 1;
  assert(proxyts_url_t(FONTE, 4294967000.0, outra, sizeof outra) && strstr(outra, "&t=4294967000"));
  assert(strcmp(strstr(url, "&k="), strstr(outra, "&k=")));   // chave nova por sessao
  assert(pedir(caminho(outra), "", r, sizeof r) == 200 && strstr(r, "video/mp2t"));
  assert(proxyts_timeshift_url(0, tsu, sizeof tsu) && strstr(tsu, "&atras=0"));
  assert(pedir(caminho(tsu), "", r, sizeof r) == 200);
  *strstr(tsu, "&k=") = 0; strcat(tsu, "&atras=0");
  assert(pedir(caminho(tsu), "", r, sizeof r) == 404);
  // 3. A chave da sessao anterior nao abre a nova.
  snprintf(p, sizeof p, "/live.ts?s=%u%s", atomic_load(&sessaoAtual), k);
  assert(pedir(p, "", r, sizeof r) == 404);
  proxyts_parar();
  assert(pedir(caminho(outra), "", r, sizeof r) == 404);
  puts("proxyts_chave: PASS");
  return 0;
}
