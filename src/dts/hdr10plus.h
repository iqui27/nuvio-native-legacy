#ifndef NV_HDR10PLUS_H
#define NV_HDR10PLUS_H
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <limits.h>

/* Strip SMPTE ST 2094-40 (HDR10+) user_data_registered_itu_t_t35 SEI from HEVC.
 * Static HDR10 metadata (mastering display, content light level) is kept.
 * Annex-B and length-prefixed packet helpers return 0 on success and -1 on
 * malformed input or overflow. */

static inline int nv_hdr10plus_t35(const uint8_t *p, size_t n) {
  if (n < 4) return 0;
  size_t i = 0;
  if (p[i] != 0xB5) return 0;
  i++;
  if (p[i] == 0xFF) {
    if (n < 6) return 0;
    i += 2;
  }
  return i + 1 < n && p[i] == 0x00 && p[i + 1] == 0x3C;
}

static inline size_t nv_hdr10plus_start(const uint8_t *p, size_t n, size_t at, size_t *pre) {
  for (; at + 3 <= n; at++) {
    if (p[at] || p[at + 1]) continue;
    if (p[at + 2] == 1) { *pre = 3; return at; }
    if (at + 4 <= n && !p[at + 2] && p[at + 3] == 1) { *pre = 4; return at; }
  }
  *pre = 0;
  return n;
}

static inline int nv_hdr10plus_rbsp(const uint8_t *nal, size_t n, uint8_t *rbsp, size_t cap, size_t *rn) {
  size_t w = 0;
  int zeros = 0;
  if (n < 2) return -1;
  for (size_t i = 2; i < n; i++) {
    uint8_t b = nal[i];
    if (b == 0x03 && zeros >= 2) {
      zeros = 0;   /* emulation_prevention_three_byte is not RBSP payload */
      continue;
    }
    zeros = b == 0 ? zeros + 1 : 0;
    if (w >= cap) return -1;
    rbsp[w++] = b;
  }
  *rn = w;
  return 0;
}

static inline int nv_hdr10plus_sei_number(uint8_t *out, size_t cap, size_t *w, unsigned v) {
  while (v >= 255) {
    if (*w >= cap) return -1;
    out[(*w)++] = 255;
    v -= 255;
  }
  if (*w >= cap) return -1;
  out[(*w)++] = (uint8_t)v;
  return 0;
}

static inline int nv_hdr10plus_trailing_only(const uint8_t *p, size_t n) {
  if (!n || p[0] != 0x80) return 0;
  for (size_t i = 1; i < n; i++) if (p[i]) return 0;
  return 1;
}

static inline int nv_hdr10plus_escape(const uint8_t *rbsp, size_t n, uint8_t *out, size_t cap, size_t *wn) {
  size_t w = 0;
  int zeros = 0;
  for (size_t i = 0; i < n; i++) {
    uint8_t b = rbsp[i];
    if (zeros == 2 && b <= 3) {
      if (w >= cap) return -1;
      out[w++] = 0x03;
      zeros = 0;
    }
    if (w >= cap) return -1;
    out[w++] = b;
    zeros = b == 0 ? zeros + 1 : 0;
  }
  *wn = w;
  return 0;
}

static inline int nv_hdr10plus_sei(const uint8_t *nal, size_t n, uint8_t *out, size_t cap, size_t *w) {
  uint8_t clean[65536];
  uint8_t *rbsp = out;   /* caller scratch; the logical RBSP is never larger than the escaped input */
  size_t rn = 0, used = 0, o = 0;
  if (n < 3 || cap < 3 || nv_hdr10plus_rbsp(nal, n, rbsp, cap, &rn) < 0) return -1;
  while (o + 1 < rn) {
    unsigned pt = 0, ps = 0, b;
    if (nv_hdr10plus_trailing_only(rbsp + o, rn - o)) break;
    do {
      if (o >= rn) return -1;
      b = rbsp[o++];
      pt += b;
    } while (b == 255);
    do {
      if (o >= rn) return -1;
      b = rbsp[o++];
      ps += b;
    } while (b == 255);
    if (ps > rn - o) return -1;
    if (pt == 4 && nv_hdr10plus_t35(rbsp + o, ps)) { o += ps; continue; }
    if (nv_hdr10plus_sei_number(clean, sizeof clean, &used, pt) < 0 ||
        nv_hdr10plus_sei_number(clean, sizeof clean, &used, ps) < 0 ||
        ps > sizeof clean - used) return -1;
    memcpy(clean + used, rbsp + o, ps);
    used += ps;
    o += ps;
  }
  if (!used) { *w = 0; return 0; }
  /* SEI messages are byte-aligned, so the trailing bits are exactly 0x80.
   * Zero padding can follow them in the physical NAL; copying that first zero
   * as the trailing byte would invalidate every preserved metadata message. */
  if (used >= sizeof clean) return -1;
  clean[used++] = 0x80;
  if (cap < 2) return -1;
  out[0] = nal[0]; out[1] = nal[1];
  size_t escaped = 0;
  if (nv_hdr10plus_escape(clean, used, out + 2, cap - 2, &escaped) < 0) return -1;
  *w = escaped + 2;
  return 0;
}


/* Length-prefixed HEVC in/out, using the container's length size. The SEI
 * filter is the same as Annex-B; only the per-NAL framing differs. */
static inline int nv_hdr10plus_lengths(const uint8_t *in, size_t n, int len_size,
                                       uint8_t *out, size_t cap, size_t *out_n) {
  size_t at = 0, w = 0;
  int nals = 0;
  if (!in || !out || !out_n || len_size < 1 || len_size > 4 || n > (size_t)INT_MAX) return -1;
  *out_n = 0;
  while (at < n) {
    uint32_t ns = 0;
    if (n - at < (size_t)len_size) return -1;
    for (int j = 0; j < len_size; j++) ns = (ns << 8) | in[at + j];
    at += len_size;
    if (ns < 2 || ns > n - at) return -1;
    const uint8_t *nal = in + at;
    size_t nal_n = ns;
    at += ns;
    int type = (nal[0] >> 1) & 63;
    uint8_t tmp[65536];
    if (type == 39 || type == 40) {
      size_t nw = 0;
      if (nv_hdr10plus_sei(nal, nal_n, tmp, sizeof tmp, &nw) < 0) return -1;
      if (!nw) { nals++; continue; }   /* only HDR10+ messages: drop the whole NAL */
      nal = tmp;
      nal_n = nw;
    }
    if ((size_t)len_size > cap - w || nal_n > cap - w - (size_t)len_size) return -1;
    for (int j = len_size - 1; j >= 0; j--) out[w++] = (uint8_t)(nal_n >> (8 * j));
    memcpy(out + w, nal, nal_n);
    w += nal_n;
    nals++;
  }
  if (!nals) return -1;
  *out_n = w;
  return 0;
}

static inline int nv_hdr10plus_annexb(const uint8_t *in, size_t n, uint8_t *out, size_t cap, size_t *out_n) {
  size_t pre, at = 0, w = 0;
  if (!in || !out || !out_n || n > 0x7fffffff) return -1;
  *out_n = 0;
  at = nv_hdr10plus_start(in, n, 0, &pre);
  if (!pre) return -1;
  while (at < n) {
    size_t begin = at + pre, nx;
    size_t end = nv_hdr10plus_start(in, n, begin, &nx);
    if (end - begin < 2) return -1;
    const uint8_t *nal = in + begin;
    size_t ns = end - begin;
    int type = (nal[0] >> 1) & 63;
    if (type == 39 || type == 40) {
      uint8_t tmp[65536];
      size_t nw = 0;
      if (nv_hdr10plus_sei(nal, ns, tmp, sizeof tmp, &nw) < 0) return -1;
      if (!nw) { at = end; pre = nx; continue; }
      if (w + 4 + nw > cap) return -1;
      out[w++] = 0; out[w++] = 0; out[w++] = 0; out[w++] = 1;
      memcpy(out + w, tmp, nw);
      w += nw;
    } else {
      if (w + 4 + ns > cap) return -1;
      out[w++] = 0; out[w++] = 0; out[w++] = 0; out[w++] = 1;
      memcpy(out + w, nal, ns);
      w += ns;
    }
    at = end;
    pre = nx;
  }
  *out_n = w;
  return 0;
}

#endif
