#include "lugares.h"
#include <string.h>
#ifdef __EMSCRIPTEN__
void lugares_medir(int ja) { (void)ja; }
int lugares_ler(Lugar o[LUGAR_N]) { memset(o, 0, sizeof(Lugar) * LUGAR_N); return 0; }
int lugares_limpar(int quais) { (void)quais; return 0; }
int lugares_limpando(void) { return 0; }
int lugares_testar(void) { return 0; }
int lugares_velocidade(int *g, int *l) { *g = *l = 0; return 0; }
void lugares_copiar(const char *t, int ja) { (void)t; (void)ja; }
char *lugares_copia_ler(char *d, size_t n) { if (n) d[0] = 0; return NULL; }
int lugares_copia_data(char *d, size_t n) { if (n) d[0] = 0; return 0; }
int lugares_passo(uint32_t a, int b, int c) { (void)a; (void)b; (void)c; return 0; }
#else
#include "cachearte.h"
#include "dados.h"
#include "directcache.h"
#include "dvr.h"
#include "p2pmotor.h"
#include "tex_cache.h"
#include <SDL2/SDL.h>
#include <dirent.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <time.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>
#ifdef _WIN32
#define lstat stat
#endif

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static Lugar medida[LUGAR_N];
static int pronta, vivo, pedida, limpar;   // tudo com a trava
static Uint32 quando;
static int testar, velEstado, velG, velL, copiarJa;
static char *copia, ultima[16];

// Um pendrive lento ou cheio de arquivos nao pode prender o fio: a conta para no
// prazo e o que faltou aparece como "outros".
static uint64_t somar(const char *p, int fundo, Uint32 ate, int *n) {
  struct stat st;
  struct dirent *e;
  uint64_t soma = 0;
  DIR *d;
  if (fundo > 8 || ++*n > 60000 || (Sint32)(SDL_GetTicks() - ate) > 0 || lstat(p, &st)) return 0;
  if (!S_ISDIR(st.st_mode)) {
#ifdef _WIN32
    return (uint64_t)st.st_size;
#else
    return (uint64_t)st.st_blocks * 512u;   // o cache do P2P e esparso: conta o que ocupa
#endif
  }
  if (!(d = opendir(p))) return 0;
  while ((e = readdir(d))) {
    char f[1200];
    if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
    if (snprintf(f, sizeof f, "%s/%s", p, e->d_name) < (int)sizeof f) soma += somar(f, fundo + 1, ate, n);
  }
  closedir(d);
  return soma;
}
static uint64_t pasta(const char *base, const char *sub) {
  char p[1000];
  int n = 0;
  if (snprintf(p, sizeof p, "%s%s%s", base, sub[0] ? "/" : "", sub) >= (int)sizeof p) return 0;
  return somar(p, 0, SDL_GetTicks() + 4000u, &n);
}
static int espaco(const char *p, Lugar *l) {
  struct statvfs v;
  if (statvfs(p, &v)) return 0;
  l->total = (uint64_t)v.f_blocks * (uint64_t)v.f_frsize;
  l->livre = (uint64_t)v.f_bavail * (uint64_t)v.f_frsize;
  return l->total > 0;
}
// Uma pasta p2p/ sem a nossa marca (USB_DONO, p2pmotor.c) e da pessoa: conta como outros.
static int nossoP2p(const char *usb) {
  char p[800];
  return snprintf(p, sizeof p, "%s/p2p/.nuvio", usb) < (int)sizeof p && access(p, F_OK) == 0;
}
static void medir(Lugar *o) {
  const char *d = dados_dir(), *g = dvr_pasta(), *p2p = NULL;
  char usb[700];
  long img;
  memset(o, 0, sizeof(Lugar) * LUGAR_N);
  if (d && d[0]) {
    Lugar *l = &o[LUGAR_TV];
    l->existe = espaco(d, l);
#ifdef NV_ANDROID
    p2p = getenv("NUVIO_P2P_CACHE");
#endif
    l->filmes = pasta(p2p && p2p[0] ? p2p : d, "p2p");
    if (g && g[0]) l->gravacoes = pasta(g, "");
    img = tex_cache_disco_bytes();
    l->imagens = img > 0 ? (uint64_t)img : 0;
  }
  if (p2pmotor_usb_volume(usb, sizeof usb)) {
    Lugar *l = &o[LUGAR_USB];
    l->existe = espaco(usb, l);
    l->filmes = pasta(usb, "wa");
    if (nossoP2p(usb)) l->filmes += pasta(usb, "p2p");
    l->pausa = pasta(usb, "nuvio-timeshift");
    l->gravacoes = pasta(usb, "Nuvio/Gravacoes");
  }
}
static void apagar(int quais) {
  char usb[700];
  if (quais & LUGAR_FILMES) {
    if (p2pmotor_usb_volume(usb, sizeof usb)) directcache_limpar(usb);
    p2pmotor_parar();         // a parada apaga a pasta dele
    p2pmotor_limpar_sobra();  // e a que sobrou de outra sessao, em outro fio
    SDL_Delay(700);
  }
  if (quais & LUGAR_IMAGENS) cachearte_nativo_limpar(NULL);
}
// --- VELOCIDADE ----------------------------------------------------------------
#define TESTE_MB 32
static void velocidade(void) {
  char usb[700], p[800];
  static char b[1 << 20];
  Uint32 t0, t1, t2;
  int fd, i, ok = 0, g = 0, l = 0;
  if (p2pmotor_usb_volume(usb, sizeof usb)) {
    snprintf(p, sizeof p, "%s/.nuvio-teste.tmp", usb);
    memset(b, 0x5a, sizeof b);
    t0 = SDL_GetTicks();
    if ((fd = open(p, O_CREAT | O_TRUNC | O_WRONLY, 0600)) >= 0) {
      for (i = 0; i < TESTE_MB && write(fd, b, sizeof b) == (ssize_t)sizeof b; i++) {}
#ifndef _WIN32
      if (fsync(fd)) i = 0;
#endif
#if defined(__linux__)
      posix_fadvise(fd, 0, 0, POSIX_FADV_DONTNEED);   // senao a leitura vem da memoria
#endif
      close(fd); t1 = SDL_GetTicks();
      if (i == TESTE_MB && (fd = open(p, O_RDONLY)) >= 0) {
        for (i = 0; i < TESTE_MB && read(fd, b, sizeof b) == (ssize_t)sizeof b; i++) {}
        close(fd); t2 = SDL_GetTicks();
        ok = i == TESTE_MB;
        g = (int)(TESTE_MB * 8000u / (t1 > t0 ? t1 - t0 : 1u)); l = (int)(TESTE_MB * 8000u / (t2 > t1 ? t2 - t1 : 1u));
      }
      unlink(p);
    }
  }
  pthread_mutex_lock(&trava); velEstado = ok ? 2 : 3; velG = g; velL = l; pthread_mutex_unlock(&trava);
}
// --- COPIA DOS AJUSTES -----------------------------------------------------------
#define COPIA_PRE "ajustes-"
static int nomeCopia(const char *n) {   // ajustes-AAAA-MM-DD.txt
  return strlen(n) == 22 && !strncmp(n, COPIA_PRE, 8) && !strcmp(n + 18, ".txt") && n[12] == '-' && n[15] == '-';
}
static int copias(const char *usb, char v[16][24]) {   // da mais nova para a mais antiga
  char p[800];
  struct dirent *e;
  DIR *d;
  int n = 0, i, j;
  snprintf(p, sizeof p, "%s/Nuvio/Copias", usb);
  if (!(d = opendir(p))) return 0;
  while ((e = readdir(d)) && n < 16) if (nomeCopia(e->d_name)) snprintf(v[n++], 24, "%s", e->d_name);
  closedir(d);
  for (i = 1; i < n; i++) for (j = i; j > 0 && strcmp(v[j], v[j - 1]) > 0; j--) { char t[24]; memcpy(t, v[j], 24); memcpy(v[j], v[j - 1], 24); memcpy(v[j - 1], t, 24); }
  return n;
}
static void copiar(const char *texto, int ja) {
  char usb[700], p[840], f[900], tmp[920], v[16][24];
  time_t t = time(NULL);
  struct tm m;
  int n, i, ok;
  FILE *a;
  if (!p2pmotor_usb_volume(usb, sizeof usb) || !texto[0]) return;
  n = copias(usb, v);
  if (n && !ja) {   // uma por semana
    memset(&m, 0, sizeof m);
    if (sscanf(v[0] + 8, "%d-%d-%d", &m.tm_year, &m.tm_mon, &m.tm_mday) == 3) { m.tm_year -= 1900; m.tm_mon--; m.tm_hour = 12; if (difftime(t, mktime(&m)) < 6.5 * 86400) return; }
  }
  snprintf(p, sizeof p, "%s/Nuvio", usb); mkdir(p, 0755);
  snprintf(p, sizeof p, "%s/Nuvio/Copias", usb); mkdir(p, 0755);
  localtime_r(&t, &m);
  snprintf(f, sizeof f, "%s/" COPIA_PRE "%04d-%02d-%02d.txt", p, m.tm_year + 1900, m.tm_mon + 1, m.tm_mday);
  snprintf(tmp, sizeof tmp, "%s.tmp", f);
  if (!(a = fopen(tmp, "wb"))) return;
  ok = fputs(texto, a) >= 0;
  if (fclose(a)) ok = 0;
#ifdef _WIN32
  if (ok) unlink(f);
#endif
  if (!ok || rename(tmp, f)) { unlink(tmp); return; }
  for (n = copias(usb, v), i = 4; i < n; i++) { snprintf(tmp, sizeof tmp, "%s/%s", p, v[i]); unlink(tmp); }
}
static void lerUltima(void) {
  char usb[700], v[16][24], d[16] = "";
  if (p2pmotor_usb_volume(usb, sizeof usb) && copias(usb, v)) snprintf(d, sizeof d, "%.10s", v[0] + 8);
  pthread_mutex_lock(&trava); memcpy(ultima, d, sizeof ultima); pthread_mutex_unlock(&trava);
}
static void *fio(void *u) {
  Lugar o[LUGAR_N];
  int q, vel, cj;
  char *cp;
  (void)u;
  pthread_mutex_lock(&trava);
  while (pedida || limpar || testar || copia) {
    q = limpar; pedida = 0; vel = testar; testar = 0; cp = copia; copia = NULL; cj = copiarJa; copiarJa = 0;
    pthread_mutex_unlock(&trava);
    if (q) apagar(q);
    if (vel) velocidade();
    if (cp) { copiar(cp, cj); free(cp); }
    lerUltima();
    medir(o);
    pthread_mutex_lock(&trava);
    memcpy(medida, o, sizeof medida);
    pronta = 1; quando = SDL_GetTicks();
    limpar &= ~q;
  }
  vivo = 0;
  pthread_mutex_unlock(&trava);
  return NULL;
}
static void acordar(void) {   // com a trava
  pthread_t t;
  if (vivo) return;
  if (pthread_create(&t, NULL, fio, NULL)) { pedida = limpar = testar = 0; free(copia); copia = NULL; return; }
  pthread_detach(t);
  vivo = 1;
}
void lugares_medir(int ja) {
  pthread_mutex_lock(&trava);
  if (!vivo && (ja || !pronta || SDL_GetTicks() - quando > 15000u)) { pedida = 1; acordar(); }
  pthread_mutex_unlock(&trava);
}
int lugares_ler(Lugar o[LUGAR_N]) {
  int p;
  pthread_mutex_lock(&trava);
  memcpy(o, medida, sizeof medida); p = pronta;
  pthread_mutex_unlock(&trava);
  return p;
}
int lugares_limpar(int quais) {
  int ok = 0;
  pthread_mutex_lock(&trava);
  if (!limpar && quais) { limpar = quais; acordar(); ok = limpar != 0; }
  pthread_mutex_unlock(&trava);
  return ok;
}
int lugares_limpando(void) {
  int q;
  pthread_mutex_lock(&trava); q = limpar; pthread_mutex_unlock(&trava);
  return q;
}
int lugares_testar(void) {
  int ok = 0;
  pthread_mutex_lock(&trava);
  if (velEstado != 1) { testar = 1; velEstado = 1; acordar(); ok = testar || vivo; if (!ok) velEstado = 3; }
  pthread_mutex_unlock(&trava);
  return ok;
}
int lugares_velocidade(int *g, int *l) {
  int e;
  pthread_mutex_lock(&trava); e = velEstado; *g = velG; *l = velL; pthread_mutex_unlock(&trava);
  return e;
}
void lugares_copiar(const char *texto, int ja) {
  char *t = texto && texto[0] ? strdup(texto) : NULL;
  if (!t) return;
  pthread_mutex_lock(&trava);
  free(copia); copia = t; copiarJa |= ja; acordar();
  pthread_mutex_unlock(&trava);
}
int lugares_copia_data(char *d, size_t n) {
  pthread_mutex_lock(&trava); snprintf(d, n, "%s", ultima); pthread_mutex_unlock(&trava);
  return d[0] != 0;
}
char *lugares_copia_ler(char *data, size_t n) {
  char usb[700], v[16][24], p[840], *b = NULL;
  FILE *f;
  long t;
  if (n) data[0] = 0;
  if (!p2pmotor_usb_volume(usb, sizeof usb) || !copias(usb, v)) return NULL;
  snprintf(p, sizeof p, "%s/Nuvio/Copias/%s", usb, v[0]);
  if (!(f = fopen(p, "rb"))) return NULL;
  if (!fseek(f, 0, SEEK_END) && (t = ftell(f)) > 0 && t < (1 << 20) && !fseek(f, 0, SEEK_SET) && (b = malloc((size_t)t + 1))) b[fread(b, 1, (size_t)t, f)] = 0;
  fclose(f);
  if (b) snprintf(data, n, "%.10s", v[0] + 8);
  return b;
}
// Os discos montados mudaram? Ler /proc/mounts nao toca no pendrive, e procurar por ele
// grava um arquivo de prova: so se procura quando algo mudou.
static uint32_t montagens(void) {
  uint32_t h = 2166136261u;
  char l[700];
  FILE *f = fopen("/proc/mounts", "r");
  if (!f) return 0;
  while (fgets(l, sizeof l, f)) {
    const char *p = l;
    if (!strstr(l, "/tmp/usb") && !strstr(l, "/media/") && !strstr(l, "/storage/") && !strstr(l, "/media_rw/")) continue;
    for (; *p; p++) h = (h ^ (unsigned char)*p) * 16777619u;
  }
  fclose(f);
  return h;
}
int lugares_passo(uint32_t agora, int autoLimpar, int ocupado) {
  static uint32_t vez, visto, rev;
  static int tinha = -1;
  Lugar o[LUGAR_N];
  uint32_t m;
  int ev = 0, i;
  if (vez && agora - vez < 5000u) return 0;
  vez = agora ? agora : 1;
  if (agora < 20000u) return 0;   // a abertura do app tem prioridade
  m = montagens();
  if (m != visto || !rev) { visto = m; rev = 1; lugares_medir(1); return 0; }
  if (lugares_limpando()) return 0;
  pthread_mutex_lock(&trava); i = vivo; pthread_mutex_unlock(&trava);
  if (i || !lugares_ler(o)) return 0;
  if (tinha >= 0 && o[LUGAR_USB].existe != tinha) ev = o[LUGAR_USB].existe ? 1 : -1;
  tinha = o[LUGAR_USB].existe;
  if (autoLimpar && !ocupado && !p2pmotor_ativo())   // de pe sem player: pode estar ajudando outra TV
    for (i = 0; i < LUGAR_N; i++)
      if (o[i].existe && o[i].livre < o[i].total / 10 && o[i].filmes > (256u << 20)) { lugares_limpar(LUGAR_FILMES); break; }
  return ev;
}
#endif
