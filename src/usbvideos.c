// VIDEOS DO PENDRIVE (usbvideos.h). So opendir/lstat/open(O_RDONLY): nunca grava, nunca
// renomeia, nunca apaga nada no pendrive, e nao registra nome nem caminho em log.
#include "usbvideos.h"
#include "usbmedia.h"
#include "dados.h"
#include "perfis.h"
#include <SDL2/SDL.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
#ifdef NV_ANDROID
#include "android.h"
#endif

#ifdef _WIN32   // mingw nao tem pread; o fd e so do exame do vigia
#define pread(fd, b, n, onde) (lseek(fd, onde, SEEK_SET) < 0 ? -1 : read(fd, b, n))
#ifndef R_OK
#define R_OK 4
#endif
#else           // ARM de 32 bits: sem a flag, lstat/open de arquivo de 2 GB ou mais falham
_Static_assert(sizeof(off_t) == 8, "usbvideos.c precisa de -D_FILE_OFFSET_BITS=64");
#endif

#ifndef NV_ANDROID
// O volume que a linha "Pendrive" mede (p2pmotor), quando o motor esta no binario.
extern __attribute__((weak)) int p2pmotor_usb_volume(char *out, size_t n);
#endif

#define USBV_PRAZO_MS 10000u
#define USBV_PONTOS_MAX 500

typedef struct {
  UsbVideo *v;
  int n, cap, parcial, estado;
  char raiz[USBMEDIA_CAMINHO];
} Lista;
static Lista atual, lendo;                 // `lendo` e so do fio enquanto `ocupado`
static atomic_int ocupado;                 // 1 = o fio escreve em `lendo`
static int pedida;                         // so do fio principal
static char pedId[24], pedTit[USBMEDIA_TITULO + 24], pedCam[USBMEDIA_CAMINHO];
static int pediu;
static char tocRaiz[USBMEDIA_CAMINHO];       // volume do ultimo pedido: a lista pode fechar no filme
// Volume que o sistema disse que saiu (vem do fio da interface do Android).
static pthread_mutex_t rtTrava = PTHREAD_MUTEX_INITIALIZER;
static char rtRaiz[USBMEDIA_CAMINHO];
static atomic_int rtSaiu;

void usbvideos_retirado(const char *raiz) {
  if (!raiz || raiz[0] != '/' || !raiz[1]) return;
  pthread_mutex_lock(&rtTrava);
  snprintf(rtRaiz, sizeof rtRaiz, "%s", raiz);
  atomic_store(&rtSaiu, 1);
  pthread_mutex_unlock(&rtTrava);
}

static int retirado(const char *caminho) {
  int r;
  size_t n;
  if (!atomic_load(&rtSaiu)) return 0;
  pthread_mutex_lock(&rtTrava);
  n = strlen(rtRaiz);
  r = n && !strncmp(caminho, rtRaiz, n) && (!caminho[n] || caminho[n] == '/');
  pthread_mutex_unlock(&rtTrava);
  return r;
}

// A leitura para entre duas entradas: nenhum diretorio fica aberto no volume que saiu.
static int lerParar(void *u) { return retirado(((Lista *)u)->raiz); }

static void soltar(Lista *l) {
  for (int i = 0; i < l->n; i++) free(l->v[i].caminho);
  free(l->v);
  memset(l, 0, sizeof *l);
}

static int juntar(const UsbMediaItem *it, void *u) {
  Lista *l = u;
  size_t a = strlen(it->caminho) + 1, b = strlen(it->nome.titulo) + 1;
  char *s;
  if (l->n == l->cap) {
    int c = l->cap ? l->cap * 2 : 64;
    UsbVideo *v = realloc(l->v, (size_t)c * sizeof *v);
    if (!v) return 0;
    l->v = v; l->cap = c;
  }
  if (!(s = malloc(a + b))) return 0;
  memcpy(s, it->caminho, a);
  memcpy(s + a, it->nome.titulo, b);
  l->v[l->n++] = (UsbVideo){ s, s + a, it->nome.ano, it->nome.temporada, it->nome.episodio, it->bytes, it->mtime };
  return 1;
}

// Filmes primeiro, depois episodios (ordem da tela aprovada); dentro, pelo caminho.
static int porCaminho(const void *a, const void *b) {
  const UsbVideo *x = a, *y = b;
  if (!x->temporada != !y->temporada) return x->temporada ? 1 : -1;
  return strcmp(x->caminho, y->caminho);
}

static int volume(char *out, size_t n) {
  const char *e = getenv("NUVIO_USB_MEDIA");
  if (e && *e) return snprintf(out, n, "%s", e) < (int)n;
#ifdef NV_ANDROID
  // StorageManager: /storage nao se lista no Android. O volume do p2pmotor nao
  // serve aqui: la ele e a pasta do proprio app no pendrive.
  return android_usb_raiz(out, n);
#else
  if (!getenv("NUVIO_USB_BASES") && p2pmotor_usb_volume && p2pmotor_usb_volume(out, n)) return 1;
  return usbmedia_volume(out, n);   // tambem o pendrive so para leitura
#endif
}

static void *fioLer(void *u) {
  UsbMediaIndex idx;
  (void)u;
  usbmedia_index_iniciar(&idx, NULL, 0);
  idx.cada = juntar; idx.u = &lendo; idx.parar = lerParar;
  if (!volume(lendo.raiz, sizeof lendo.raiz)) lendo.estado = USBV_SEM_PENDRIVE;
  else if (lendo.raiz[0] != '/' || !lendo.raiz[1] || !usbmedia_varrer(lendo.raiz, &idx, USBV_PRAZO_MS)) lendo.estado = USBV_FALHOU;
  else {
    lendo.estado = USBV_PRONTA;
    lendo.parcial = idx.truncado != 0;
    if (lendo.n > 1) qsort(lendo.v, (size_t)lendo.n, sizeof *lendo.v, porCaminho);
  }
  atomic_store(&ocupado, 0);
  return NULL;
}

static void comecar(void) {
  pthread_t t;
  soltar(&lendo);
  atomic_store(&ocupado, 1);
  if (pthread_create(&t, NULL, fioLer, NULL)) { atomic_store(&ocupado, 0); lendo.estado = USBV_FALHOU; }
  else pthread_detach(t);
}

void usbvideos_ler(void) {
  pedida = 1;
  atomic_store(&rtSaiu, 0);   // leitura nova: o volume e o que o sistema der agora
  // Um fio em curso e o mesmo pedido: reler no meio so derrubaria a varredura.
  if (atomic_load(&ocupado)) return;
  soltar(&atual);
  comecar();
}

int usbvideos_estado(void) {
  if (!pedida) {
    if (!atomic_load(&ocupado)) soltar(&lendo);
    return USBV_FECHADA;
  }
  if (atomic_load(&ocupado)) return USBV_LENDO;
  if (lendo.estado) {
    soltar(&atual);
    atual = lendo;
    memset(&lendo, 0, sizeof lendo);
  }
  return atual.estado;
}

int usbvideos_n(void) { return atual.n; }
const UsbVideo *usbvideos_item(int i) { return i >= 0 && i < atual.n ? &atual.v[i] : NULL; }
int usbvideos_parcial(void) { return atual.parcial; }
const char *usbvideos_raiz(void) { return atual.raiz; }

void usbvideos_fechar(void) {
  pedida = 0;
  soltar(&atual);
  if (!atomic_load(&ocupado)) soltar(&lendo);   // senao usbvideos_estado solta depois
}

// Identidade do ARQUIVO: caminho dentro do volume, tamanho e data. Outro pendrive com o
// mesmo nome de arquivo nao herda o ponto; o mesmo pendrive noutra porta continua.
void usbvideos_id(const UsbVideo *v, const char *raiz, char *out, size_t n) {
  uint64_t h = 14695981039346656037ull;
  char extra[64];
  const char *rel = v->caminho;
  size_t r = raiz ? strlen(raiz) : 0;
  if (r && !strncmp(rel, raiz, r) && rel[r] == '/') rel += r + 1;
  snprintf(extra, sizeof extra, "|%llu|%lld", (unsigned long long)v->bytes, (long long)v->mtime);
  for (const char *p = rel; *p; p++) h = (h ^ (unsigned char)*p) * 1099511628211ull;
  for (const char *p = extra; *p; p++) h = (h ^ (unsigned char)*p) * 1099511628211ull;
  snprintf(out, n, "usb:%016llx", (unsigned long long)h);
}

void usbvideos_url(const char *caminho, int comoUri, char *out, size_t n) {
  static const char LIVRES[] = "-._~!$&'()*+,;=:@/";
  size_t o;
  if (!comoUri) { snprintf(out, n, "%s", caminho); return; }
  o = (size_t)snprintf(out, n, "file://");
  for (const unsigned char *p = (const unsigned char *)caminho; *p && o + 4 < n; p++) {
    if ((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') || (*p >= '0' && *p <= '9') || strchr(LIVRES, *p))
      out[o++] = (char)*p;
    else o += (size_t)snprintf(out + o, n - o, "%%%02X", *p);
  }
  out[o] = 0;
}

int usbvideos_tocar(int i) {
  const UsbVideo *v = usbvideos_item(i);
  struct stat st;
  if (!v || lstat(v->caminho, &st) || !S_ISREG(st.st_mode) || access(v->caminho, R_OK)) return 0;
  usbvideos_id(v, atual.raiz, pedId, sizeof pedId);
  if (v->temporada) snprintf(pedTit, sizeof pedTit, "%s \xc2\xb7 S%02dE%02d", v->titulo, v->temporada, v->episodio);
  else if (v->episodio) snprintf(pedTit, sizeof pedTit, "%s \xc2\xb7 E%02d", v->titulo, v->episodio);
  else snprintf(pedTit, sizeof pedTit, "%s", v->titulo);
  snprintf(pedCam, sizeof pedCam, "%s", v->caminho);
  snprintf(tocRaiz, sizeof tocRaiz, "%s", atual.raiz);
  pediu = 1;
  return 1;
}

int usbvideos_pediu(char *id, size_t nid, char *tit, size_t ntit, char *caminho, size_t ncam) {
  if (!pediu) return 0;
  pediu = 0;
  snprintf(id, nid, "%s", pedId);
  snprintf(tit, ntit, "%s", pedTit);
  snprintf(caminho, ncam, "%s", pedCam);
  return 1;
}

// --- o ponto ------------------------------------------------------------------
// Uma linha por arquivo: "perfil id pos dur", a mais recente primeiro. Linha torta e pulada.
int usbvideos_ponto_ler(const char *id, double *pos, double *dur) {
  char *t = dados_ler("usb-pontos.txt"), *l, *fim;
  int perfil = perfis_ativo(), achou = 0;
  for (l = t; l && *l; l = fim ? fim + 1 : NULL) {
    int pf; char i[24]; double p, d;
    fim = strchr(l, '\n');
    if (sscanf(l, "%d %23s %lf %lf", &pf, i, &p, &d) == 4 && pf == perfil && !strcmp(i, id) &&
        p > 0.0 && d > 1.0 && p < d && d < 1e7) {
      *pos = p; *dur = d; achou = 1; break;
    }
  }
  free(t);
  return achou;
}

void usbvideos_ponto_gravar(const char *id, double pos, double dur, int concluido) {
  char *t, *novo, *l, *fim;
  int perfil = perfis_ativo(), linhas = 0;
  size_t cap, n = 0;
  if (!usbvideos_e_id(id) || !(pos >= 1.0) || !(dur > 1.0) || !(dur < 1e7)) return;
  t = dados_ler("usb-pontos.txt");
  cap = (t ? strlen(t) : 0) + 128;
  if (!(novo = malloc(cap))) { free(t); return; }
  novo[0] = 0;
  if (pos * 100.0 < dur * concluido) { n = (size_t)snprintf(novo, cap, "%d %s %.1f %.1f\n", perfil, id, pos, dur); linhas = 1; }
  for (l = t; l && *l && linhas < USBV_PONTOS_MAX; l = fim ? fim + 1 : NULL) {
    int pf; char i[24];
    size_t c;
    fim = strchr(l, '\n');
    c = fim ? (size_t)(fim - l) : strlen(l);
    if (sscanf(l, "%d %23s", &pf, i) != 2 || (pf == perfil && !strcmp(i, id)) || n + c + 2 > cap) continue;
    memcpy(novo + n, l, c); n += c; novo[n++] = '\n'; novo[n] = 0; linhas++;
  }
  dados_gravar("usb-pontos.txt", novo);
  free(novo); free(t);
}

void usbvideos_esquecer(void) { dados_apagar("usb-pontos.txt"); }

// --- o vigia ------------------------------------------------------------------
// Um exame por vez, num fio: pendrive arrancado pode prender a chamada, e ela nao pode
// ser do fio da tela. Le 1 KB de um lugar diferente a cada vez (o cache do sistema
// responderia o stat de um disco que ja saiu).
// Retirada so com o volume fora (raiz sumiu ou mudou de aparelho) ou dois exames
// seguidos com erro de disco. Sem permissao ou sem descritor e arquivo que nao abre.
enum { VG_BEM = 0, VG_FALHA, VG_FORA };
static char vgPede[USBMEDIA_CAMINHO], vgExame[USBMEDIA_CAMINHO], vgRaiz[USBMEDIA_CAMINHO];
static atomic_int vgFio, vgRes;
static dev_t vgDev;                        // so do fio, como vgTemDev
static int vgTemDev;
static int vgNovo, vgVale, vgFalhas, vgFora;   // so do fio principal
static uint32_t vgQuando;
static unsigned vgVez;

static int erroDeDisco(int e) {
  return e == ENOENT || e == ENOTDIR || e == EIO || e == ENODEV || e == ENXIO || e == ENOTCONN;
}

static void *fioVigiar(void *u) {
  struct stat st;
  int res = VG_BEM;
  (void)u;
  if (vgRaiz[0]) {
    if (stat(vgRaiz, &st)) { if (erroDeDisco(errno)) res = VG_FORA; }
    else if (!vgTemDev) { vgDev = st.st_dev; vgTemDev = 1; }
    else if (st.st_dev != vgDev) res = VG_FORA;
  }
  if (res == VG_BEM) {
    if (stat(vgExame, &st)) { if (erroDeDisco(errno)) res = VG_FALHA; }
    else if (S_ISREG(st.st_mode) && st.st_size > 0) {
      char b[1024];
      int fd = open(vgExame, O_RDONLY);
      if (fd < 0) { if (erroDeDisco(errno)) res = VG_FALHA; }
      else {
        off_t onde = (off_t)(((uint64_t)vgVez * 2654435761u) % (uint64_t)st.st_size);
        if (pread(fd, b, sizeof b, onde) < 0 && erroDeDisco(errno)) res = VG_FALHA;
        close(fd);
      }
    }
  }
  atomic_store(&vgRes, res);
  atomic_store(&vgFio, 0);
  return NULL;
}

void usbvideos_vigiar_de_novo(void) { vgPede[0] = 0; }

// O volume de `caminho`: o da lista aberta ou o do arquivo que foi pedido.
static const char *raizDe(const char *caminho) {
  const char *r[2] = { atual.raiz, tocRaiz };
  for (int i = 0; i < 2; i++) {
    size_t n = strlen(r[i]);
    if (n && !strncmp(caminho, r[i], n) && (!caminho[n] || caminho[n] == '/')) return r[i];
  }
  return "";
}

int usbvideos_sumiu(const char *caminho, uint32_t agora) {
  pthread_t t;
  if (!caminho || !*caminho) return 0;
  if (retirado(caminho)) return 1;
  if (strcmp(vgPede, caminho)) {
    snprintf(vgPede, sizeof vgPede, "%s", caminho);
    vgQuando = 0; vgFalhas = vgFora = vgVale = 0; vgNovo = 1;
  }
  if (atomic_load(&vgFio)) return vgFora;
  if (vgVale) {
    int res = atomic_load(&vgRes);
    vgVale = 0;
    if (res == VG_BEM) vgFalhas = vgFora = 0;
    else if (res == VG_FORA || ++vgFalhas >= 2) vgFora = 1;
  }
  // Depois de uma falha, o segundo exame vem logo.
  if (!vgQuando || agora - vgQuando >= (vgFalhas && !vgFora ? 200u : 700u)) {
    vgQuando = agora ? agora : 1;
    snprintf(vgExame, sizeof vgExame, "%s", vgPede);
    snprintf(vgRaiz, sizeof vgRaiz, "%s", raizDe(vgPede));
    if (vgNovo) vgNovo = vgTemDev = 0;
    vgVez++;
    vgVale = 1;
    atomic_store(&vgFio, 1);
    if (pthread_create(&t, NULL, fioVigiar, NULL)) { atomic_store(&vgFio, 0); vgVale = 0; }
    else pthread_detach(t);
  }
  return vgFora;
}

#ifdef NV_ANDROID
// --- a permissao (Android) -------------------------------------------------------
// 0 nenhuma, 1 todos os videos, 2 parte deles (Android 14). -1 = ainda nao olhou.
static int acPerm = -1, acRaiz, acPedindo, acNegado;
static uint32_t acVisto;

static void acOlhar(void) {
  char r[USBMEDIA_CAMINHO];
  acPerm = android_usb_permissao();
  acRaiz = android_usb_raiz(r, sizeof r);
  if (acPerm) acNegado = 0;
}

int usbvideos_acesso_ok(int infantil) {
  if (infantil) return USBA_NADA;
  acOlhar();
  if (!acRaiz) return USBA_NADA;        // sem volume removivel: como antes, nada se pede
  if (acPerm == 1) return USBA_ABRIR;
  if (!android_usb_pedir()) return acPerm ? USBA_ABRIR : USBA_NADA;
  acPedindo = 1;
  return USBA_ESPERAR;
}

int usbvideos_acesso_passo(void) {
  if (!acPedindo) return USBA_NADA;
  if (android_usb_pedindo()) return USBA_ESPERAR;
  acPedindo = 0;
  acOlhar();
  acNegado = !acPerm;
  return acPerm && acRaiz ? USBA_ABRIR : USBA_NADA;
}

const char *usbvideos_acesso_linha(uint32_t agora) {
  // Perguntar ao sistema custa: a cada 2 s basta para o desenho da linha.
  if (acPerm < 0 || agora - acVisto >= 2000u) { acVisto = agora; acOlhar(); }
  if (!acRaiz) return NULL;
  if (acNegado) return "Indisponível";
  return acPerm == 2 ? "Parcial" : NULL;
}
#endif
