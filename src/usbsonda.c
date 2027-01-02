#include "usbsonda.h"
#include "idioma.h"
#include <errno.h>
#include <stdio.h>
#include <string.h>
#if !defined(_WIN32)
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>
#endif

// /proc/mounts escapes space as \040 (and tab, newline, backslash likewise).
static void desescapar(char *s) {
  char *w = s;
  for (; *s; s++) {
    if (s[0] == '\\' && s[1] >= '0' && s[1] <= '3' && s[2] >= '0' && s[2] <= '7' && s[3] >= '0' && s[3] <= '7') {
      *w++ = (char)(((s[1] - '0') << 6) | ((s[2] - '0') << 3) | (s[3] - '0'));
      s += 3;
    } else *w++ = *s;
  }
  *w = 0;
}

int usbsonda_montagem(const char *mounts, const char *path, char *fs, size_t nfs, int *ro) {
  char linha[1024], dev[256], pt[512], tipo[64], opc[256];
  size_t melhor = 0, np;
  int achou = 0;
  FILE *f;
  if (fs && nfs) fs[0] = 0;
  if (ro) *ro = 0;
  if (!mounts || !path || !path[0]) return -1;
  np = strlen(path);
  f = fopen(mounts, "r");
  if (!f) return -1;
  while (fgets(linha, sizeof linha, f)) {
    size_t n;
    if (sscanf(linha, "%255s %511s %63s %255s", dev, pt, tipo, opc) != 4) continue;
    desescapar(pt);
    n = strlen(pt);
    if (n > np || strncmp(path, pt, n) || (n > 1 && path[n] && path[n] != '/')) continue;
    if (achou && n < melhor) continue;   // longest mount point wins
    melhor = n;
    achou = 1;
    if (fs && nfs) snprintf(fs, nfs, "%s", tipo);
    if (ro) {
      *ro = 0;
      char *ctxo=NULL; for (char *t = strtok_r(opc, ",", &ctxo); t; t = strtok_r(NULL, ",", &ctxo))
        if (!strcmp(t, "ro")) *ro = 1;
    }
  }
  fclose(f);
  return achou ? 0 : -1;
}

int usbsonda_estado_timeshift(const char *mounts, const char *pasta,
                              char *motivo, size_t nmot, int *livreMb) {
  char fs[64] = "";
  int ro = 0, m;
  const char *mp = mounts ? mounts : "/proc/mounts";
  if (motivo && nmot) motivo[0] = 0;
  if (livreMb) *livreMb = -1;
  if (!pasta || !pasta[0]) {
    if (motivo && nmot)
      snprintf(motivo, nmot, "%s", i18n("Nenhuma pasta USB configurada para timeshift"));
    return USB_TS_SEM_DISCO;
  }
  m = usbsonda_montagem(mp, pasta, fs, sizeof fs, &ro);
  if (m == 0 && ro) {
    if (motivo && nmot)
      snprintf(motivo, nmot, "%s", i18n("Pendrive montado somente para leitura"));
    return USB_TS_SOMENTE_LEITURA;
  }
#if !defined(_WIN32)
  {
    struct stat st;
    if (stat(pasta, &st) != 0 || !S_ISDIR(st.st_mode)) {
      if (motivo && nmot)
        snprintf(motivo, nmot, "%s", i18n("Armazenamento USB ausente ou desconectado"));
      return USB_TS_SEM_DISCO;
    }
    struct statvfs sv;
    if (statvfs(pasta, &sv) == 0) {
      unsigned long long bytes =
          (unsigned long long)sv.f_bavail * (unsigned long long)(sv.f_frsize ? sv.f_frsize : sv.f_bsize);
      int mb = (int)(bytes / (1024ULL * 1024ULL));
      if (livreMb) *livreMb = mb;
      if ((sv.f_flag & ST_RDONLY) != 0) {
        if (motivo && nmot)
          snprintf(motivo, nmot, "%s", i18n("Pendrive montado somente para leitura"));
        return USB_TS_SOMENTE_LEITURA;
      }
      if (access(pasta, W_OK) != 0) {
        if (errno == EROFS || errno == EACCES) {
          if (motivo && nmot)
            snprintf(motivo, nmot, "%s", i18n("Pendrive sem permissão de gravação"));
          return USB_TS_SOMENTE_LEITURA;
        }
        if (motivo && nmot)
          snprintf(motivo, nmot, "%s", i18n("Armazenamento USB inacessível"));
        return USB_TS_SEM_DISCO;
      }
      if (mb < 256) {
        if (motivo && nmot)
          snprintf(motivo, nmot, "%s", i18n("Espaço insuficiente no USB para timeshift"));
        return USB_TS_SEM_ESPACO;
      }
    } else if (access(pasta, W_OK) != 0) {
      if (motivo && nmot)
        snprintf(motivo, nmot, "%s", i18n("Pendrive montado somente para leitura"));
      return USB_TS_SOMENTE_LEITURA;
    }
  }
#endif
  return USB_TS_PRONTO;
}
