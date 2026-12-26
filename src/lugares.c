#include "lugares.h"
#include <string.h>
#ifdef __EMSCRIPTEN__
void lugares_medir(int ja) { (void)ja; }
int lugares_ler(Lugar o[LUGAR_N]) { memset(o, 0, sizeof(Lugar) * LUGAR_N); return 0; }
int lugares_limpar(int quais) { (void)quais; return 0; }
int lugares_limpando(void) { return 0; }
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
static void *fio(void *u) {
  Lugar o[LUGAR_N];
  int q;
  (void)u;
  pthread_mutex_lock(&trava);
  while (pedida || limpar) {
    q = limpar; pedida = 0;
    pthread_mutex_unlock(&trava);
    if (q) apagar(q);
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
  if (pthread_create(&t, NULL, fio, NULL)) { pedida = limpar = 0; return; }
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
#endif
