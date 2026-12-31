// Pure helpers shared by Apple AVPlayer backend and host contract tests.
#ifndef NV_VIDEO_APPLE_UTIL_H
#define NV_VIDEO_APPLE_UTIL_H

#include "video.h"
#include "video_reconexao.h"
#include <ctype.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

typedef struct {
  double x, y, w, h;
} NvAppleRect;

// Absolute positions also come from a source change or network recovery. They
// must survive even near the start. Percent-only library progress, in contrast,
// is converted against this item's duration and obeys the resume floor.
static inline double nv_apple_start_target(double seconds, double percent,
                                           double duration, double resumeFloor) {
  int known = isfinite(duration) && duration > 1.0;
  if (isfinite(seconds) && seconds > 0.0)
    return !known || seconds < duration ? seconds : 0.0;
  if (!known || !isfinite(percent) || percent <= 0.0 || percent >= 100.0) return 0.0;
  double target = duration * (percent / 100.0);
  return target > resumeFloor && target < duration ? target : 0.0;
}

static inline int nv_apple_clamp_pct(int value) {
  return value < 0 ? 0 : value > 100 ? 100 : value;
}

static inline int nv_apple_is_ws(char c) {
  return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

static inline int nv_apple_header_line(const char *line, char *name, size_t nName,
                                       char *value, size_t nValue) {
  const char *colon;
  const char *ns, *ne, *vs, *ve;
  size_t nl, vl;
  if (!line || !name || !nName || !value || !nValue) return 0;
  colon = strchr(line, ':');
  if (!colon || colon == line) return 0;
  ns = line;
  ne = colon;
  while (ns < ne && nv_apple_is_ws(*ns)) ns++;
  while (ne > ns && nv_apple_is_ws(ne[-1])) ne--;
  nl = (size_t)(ne - ns);
  if (!nl || nl >= nName) return 0;
  vs = colon + 1;
  ve = vs + strlen(vs);
  while (vs < ve && nv_apple_is_ws(*vs)) vs++;
  while (ve > vs && nv_apple_is_ws(ve[-1])) ve--;
  vl = (size_t)(ve - vs);
  if (!vl || vl >= nValue) return 0;
  memcpy(name, ns, nl);
  name[nl] = 0;
  memcpy(value, vs, vl);
  value[vl] = 0;
  return 1;
}

static inline NvAppleRect nv_apple_dest_rect(int dx, int dy, int dw, int dh,
                                             double layoutW, double layoutH,
                                             double hostW, double hostH,
                                             int flippedY) {
  NvAppleRect r = {0.0, 0.0, 0.0, 0.0};
  if (hostW <= 0.0 || hostH <= 0.0) return r;
  if (dw <= 0 || dh <= 0) {
    r.w = hostW;
    r.h = hostH;
    return r;
  }
  if (layoutW <= 0.0) layoutW = 1920.0;
  if (layoutH <= 0.0) layoutH = 1080.0;
  r.x = dx * hostW / layoutW;
  r.y = dy * hostH / layoutH;
  r.w = dw * hostW / layoutW;
  r.h = dh * hostH / layoutH;
  if (r.w < 1.0) r.w = 1.0;
  if (r.h < 1.0) r.h = 1.0;
  if (!flippedY) r.y = hostH - r.y - r.h;
  return r;
}

static inline NvAppleRect nv_apple_source_frame(int sx, int sy, int sw, int sh,
                                                int videoW, int videoH,
                                                double destW, double destH,
                                                int *useCrop) {
  NvAppleRect r = {0.0, 0.0, destW, destH};
  int crop = 0;
  if (destW > 0.0 && destH > 0.0 && sw > 0 && sh > 0 && videoW > 0 && videoH > 0) {
    crop = 1;
    r.x = -((double)sx * destW) / (double)sw;
    r.y = -((double)sy * destH) / (double)sh;
    r.w = ((double)videoW * destW) / (double)sw;
    r.h = ((double)videoH * destH) / (double)sh;
  }
  if (useCrop) *useCrop = crop;
  return r;
}

static inline unsigned nv_apple_bufferando_ms(Uint64 since, Uint64 now) {
  return (since && now >= since) ? (unsigned)(now - since) : 0u;
}

static inline int nv_apple_recon_pode_expirar(int ready, int pendingSeek,
                                              int paused, int buffering) {
  return !ready || pendingSeek || (!paused && buffering);
}

static inline int nv_apple_recon_visivel(const NvReconexao *r, int ready) {
  return (r && nv_recon_ativa(r) && (r->pendente || !ready)) ? r->tentativa : 0;
}

static inline int nv_apple_sub_ext(const char *ini, const char *fim) {
  static const char *const ext[] = {".srt", ".vtt", ".smi", ".ass", ".ssa", ".sub"};
  size_t i;
  for (i = 0; i < sizeof ext / sizeof *ext; i++) {
    size_t n = strlen(ext[i]);
    const char *p;
    size_t k;
    if ((size_t)(fim - ini) < n) continue;
    p = fim - n;
    for (k = 0; k < n; k++)
      if (tolower((unsigned char)p[k]) != ext[i][k]) break;
    if (k == n) return 1;
  }
  return 0;
}

static inline void nv_apple_normalizar_url_legenda(const char *url, char *dst, unsigned tam) {
  const char *q;
  size_t antes, sufixo, cabe;
  if (!dst || !tam) return;
  dst[0] = 0;
  if (!url) return;
  q = strchr(url, '?');
  if (!q) q = url + strlen(url);
  if (nv_apple_sub_ext(url, q)) {
    snprintf(dst, tam, "%s", url);
    return;
  }
  antes = (size_t)(q - url);
  sufixo = strlen(q);
  cabe = antes + 4 + sufixo;
  if (cabe + 1 > tam) {
    snprintf(dst, tam, "%s", url);
    return;
  }
  memcpy(dst, url, antes);
  memcpy(dst + antes, ".srt", 4);
  memcpy(dst + antes + 4, q, sufixo + 1);
}

static inline int nv_apple_faixa_dts(const VideoFaixa *f) {
  char buf[sizeof f->codec + sizeof f->rotulo + 4];
  size_t i;
  if (!f) return 0;
  snprintf(buf, sizeof buf, " %s %s ", f->codec, f->rotulo);
  for (i = 0; buf[i]; i++) buf[i] = (char)tolower((unsigned char)buf[i]);
  if (!strstr(buf, "dts") && !strstr(buf, " dca")) return 0;
  if (strstr(buf, "dts:x") || strstr(buf, "dts-x") || strstr(buf, "dtsx")) return 3;
  if (strstr(buf, "dts-hd") || strstr(buf, "dts hd") || strstr(buf, "a_dts/") ||
      strstr(buf, "dts-ma") || strstr(buf, "dts ma")) return 2;
  return 1;
}

#endif
