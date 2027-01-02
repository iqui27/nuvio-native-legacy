#ifndef NV_AVATAR_INICIAL_H
#define NV_AVATAR_INICIAL_H

#include <stddef.h>
#include <string.h>

/* Copia exatamente 1 codepoint UTF-8 valido (1..4 bytes, RFC 3629) sem truncar nem
 * corromper sequencias multibyte quando o buffer destino for curto. */
static inline void avatar_inicial_utf8(const char *s, char *out, size_t n) {
  unsigned char b0, b1Min = 0x80u, b1Max = 0xBFu;
  size_t len = 1u, k;
  if (!out || n == 0u) return;
  if (n == 1u) { out[0] = '\0'; return; }
  if (!s || !s[0]) { out[0] = '?'; out[1] = '\0'; return; }
  b0 = (unsigned char)s[0];
  if (b0 <= 0x7Fu) {
    len = 1u;
  } else if (b0 >= 0xC2u && b0 <= 0xDFu) {
    len = 2u;
  } else if (b0 >= 0xE0u && b0 <= 0xEFu) {
    len = 3u;
    if (b0 == 0xE0u) b1Min = 0xA0u;
    else if (b0 == 0xEDu) b1Max = 0x9Fu;
  } else if (b0 >= 0xF0u && b0 <= 0xF4u) {
    len = 4u;
    if (b0 == 0xF0u) b1Min = 0x90u;
    else if (b0 == 0xF4u) b1Max = 0x8Fu;
  } else {
    out[0] = '?';
    out[1] = '\0';
    return;
  }
  for (k = 1u; k < len; k++) {
    unsigned char bk = (unsigned char)s[k];
    if (bk == 0u || (bk & 0xC0u) != 0x80u ||
        (k == 1u && (bk < b1Min || bk > b1Max))) {
      out[0] = '?';
      out[1] = '\0';
      return;
    }
  }
  if (len + 1u > n) {
    out[0] = '?';
    out[1] = '\0';
    return;
  }
  memcpy(out, s, len);
  out[len] = '\0';
  if (len == 1u && out[0] >= 'a' && out[0] <= 'z') {
    out[0] = (char)(out[0] - 32);
  }
}

#endif
