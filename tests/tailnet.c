// A rede Tailscale dentro do app: o que ela le do estado, que enderecos sao dela e, com a
// biblioteca e um servidor de contas (tests/tailnet.sh --ao-vivo), a volta inteira.
#include "../src/tailnet.c"
#include <assert.h>
static char dir[256];
const char *dados_dir(void) { return dir; }
char *dados_ler(const char *n) { char p[400]; FILE *f; char *b; snprintf(p, sizeof p, "%s/%s", dir, n); if (!(f = fopen(p, "r"))) return NULL; b = calloc(1, 64); if (fread(b, 1, 63, f) == 0) b[0] = 0; fclose(f); return b; }
int dados_gravar(const char *n, const char *t) { char p[400]; FILE *f; snprintf(p, sizeof p, "%s/%s", dir, n); if (!(f = fopen(p, "w"))) return 0; fputs(t, f); fclose(f); return 1; }
int dados_apagar(const char *n) { char p[400]; snprintf(p, sizeof p, "%s/%s", dir, n); return unlink(p) == 0; }
static int esperar(int e, int s) { TailnetInfo i; int k; for (k = 0; k < s * 10; k++) { tailnet_info(&i); if (i.estado == e) return 1; if (i.estado == TAILNET_ERRO) { puts(i.erro); return 0; } usleep(100000); } printf("parou no estado %d\n", i.estado); return 0; }
static size_t baixar(const char *u) {   // GET pela porta local
  char h[400], b[65536];
  int p, fd, n;
  size_t c = hostDe(u, h, sizeof h, &p), t = 0;
  char *corpo = NULL;
  if ((fd = ligar("127.0.0.1", p)) < 0) return 0;
  n = snprintf(b, sizeof b, "GET %s HTTP/1.0\r\nHost: x\r\n\r\n", u + c);
  if (write(fd, b, (size_t)n) != n) return 0;
  while ((n = (int)read(fd, b, sizeof b - 1)) > 0) { if (!corpo) { b[n] = 0; corpo = strstr(b, "\r\n\r\n"); t += (size_t)n - (size_t)(corpo ? corpo + 4 - b : 0); } else t += (size_t)n; }
  close(fd);
  return t;
}
int main(void) {
  TailnetInfo i;
  char b[600];
  const char *alvo = getenv("NUVIO_TAILNET_ALVO");
  snprintf(dir, sizeof dir, "%s/tn-XXXXXX", getenv("TMPDIR") ? getenv("TMPDIR") : "/tmp"); assert(mkdtemp(dir));
  tailnet_ler_teste("{\"Version\":\"1\",\"BackendState\":\"NeedsLogin\",\"AuthURL\":\"https://login.tailscale.com/a/1b2c\",\"Self\":{\"HostName\":\"nuvio-tv\",\"UserID\":0},\"Peer\":null,\"User\":null}", &i);
  assert(i.estado == TAILNET_AGUARDANDO && !strcmp(i.url, "https://login.tailscale.com/a/1b2c") && !i.nPares);
  tailnet_ler_teste("{\"BackendState\":\"Running\",\"AuthURL\":\"\",\"Self\":{\"HostName\":\"nuvio-tv\",\"UserID\":4611686018427387,\"Online\":true},"
    "\"Peer\":{\"nodekey:aa\":{\"ID\":\"1\",\"HostName\":\"DiskStation\",\"DNSName\":\"nas-sala.tail1.ts.net.\",\"TailscaleIPs\":[\"100.101.2.3\",\"fd7a::1\"],\"CurAddr\":\"10.0.0.2:41641\",\"Active\":true,\"Online\":true},"
    "\"nodekey:bb\":{\"ID\":\"2\",\"HostName\":\"pc\",\"DNSName\":\"\",\"TailscaleIPs\":[\"100.101.2.4\"],\"CurAddr\":\"\",\"Active\":false,\"Online\":false}},"
    "\"User\":{\"4611686018427387\":{\"ID\":4611686018427387,\"LoginName\":\"ana@exemplo.com\"}}}", &i);
  assert(i.estado == TAILNET_CONECTADO && !strcmp(i.conta, "ana@exemplo.com") && !strcmp(i.nome, "nuvio-tv") && i.nPares == 2);
  assert(!strcmp(i.par[0].nome, "nas-sala") && !strcmp(i.par[0].ip, "100.101.2.3") && i.par[0].online && i.par[0].caminho == 1 && !strcmp(i.par[1].nome, "pc") && !i.par[1].online);
  tailnet_ler_teste("{\"BackendState\":\"Starting\"", &i); assert(i.estado == TAILNET_LIGANDO);
  assert(tailnet_e_dela("http://100.64.0.1:8096/x") && tailnet_e_dela("https://u:s@100.127.255.254") && tailnet_e_dela("http://nas.tail1.ts.net/a") && tailnet_e_dela("HTTPS://NAS.TAIL1.TS.NET"));
  assert(!tailnet_e_dela("http://100.128.0.1") && !tailnet_e_dela("http://192.168.0.2") && !tailnet_e_dela("https://ts.net.exemplo.com/") && !tailnet_e_dela("https://exemplo.com/?u=http://100.64.0.1") && !tailnet_e_dela("smb://100.64.0.1") && !tailnet_e_dela(NULL) && !tailnet_e_dela(""));
  assert(!tailnet_proxy("http://100.64.0.1", b, sizeof b)[0] && !strcmp(tailnet_local("http://100.64.0.1/a", b, sizeof b), "http://100.64.0.1/a"));
  if (!alvo) { tailnet_info(&i); assert(i.estado == TAILNET_FORA && !tailnet_conectar()); puts("tailnet: PASS"); rmdir(dir); return 0; }
  // --- ao vivo ---
  { double t0; size_t n; struct timespec a, c; const char *l;
    tailnet_arranque(); tailnet_info(&i); assert(i.estado == TAILNET_DESLIGADO);   // sem marca, nada liga
    assert(tailnet_conectar());
    if (getenv("NUVIO_TAILNET_SO_LINK")) { assert(esperar(TAILNET_AGUARDANDO, 40)); tailnet_info(&i); printf("link com %zu letras\n", strlen(i.url)); tailnet_cancelar(); assert(esperar(TAILNET_DESLIGADO, 20)); usleep(300000); { char *m = dados_ler(MARCA); assert(!m); } puts("tailnet link: PASS"); return 0; }
    assert(esperar(TAILNET_CONECTADO, 40)); usleep(6000000); tailnet_info(&i);
    printf("conta %s, %d aparelhos, %s\n", i.conta, i.nPares, i.nPares ? i.par[0].nome : "-"); assert(i.nPares >= 1 && !strncmp(i.par[0].ip, "100.", 4));
    snprintf(b, sizeof b, "http://%s:8096/filme.bin", i.par[0].ip);
    { char p[200], cmd[900]; assert(!strncmp(tailnet_proxy(b, p, sizeof p), "socks5h://tsnet:", 16)); snprintf(cmd, sizeof cmd, "curl -sf --max-time 30 -x '%s' -o /dev/null -w 'proxy %%{http_code} %%{size_download}\\n' '%s'", p, b); assert(!system(cmd)); }
    { char q[600]; l = tailnet_local(b, q, sizeof q); assert(!strncmp(l, "http://127.0.0.1:", 17) && strstr(l, "/filme.bin"));
      clock_gettime(CLOCK_MONOTONIC, &a); n = baixar(l); clock_gettime(CLOCK_MONOTONIC, &c); t0 = (double)(c.tv_sec - a.tv_sec) + (double)(c.tv_nsec - a.tv_nsec) / 1e9;
      printf("ponte %zu bytes, %.0f Mbps\n", n, (double)n * 8 / 1e6 / t0); assert(n == 30000000);
      { char q2[600]; assert(!strcmp(tailnet_local(b, q2, sizeof q2), l) && nPontes == 1); } }
    tailnet_info(&i); printf("caminho %d\n", i.par[0].caminho);
    { char *m = dados_ler(MARCA); assert(m); free(m); }
    { FILE *f = fopen("/proc/self/status", "r"); char s[200]; while (f && fgets(s, sizeof s, f)) if (!strncmp(s, "VmRSS", 5)) printf("%s", s); if (f) fclose(f); }
    tailnet_sair(); assert(esperar(TAILNET_DESLIGADO, 20)); usleep(300000);
    { char *m = dados_ler(MARCA), p[400]; assert(!m); pasta(p, sizeof p); assert(access(p, F_OK)); }
    puts("tailnet ao vivo: PASS"); }
  return 0;
}
