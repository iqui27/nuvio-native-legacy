#ifndef NV_DTS_IEC61937_H
#define NV_DTS_IEC61937_H
#include <stddef.h>
#include <string.h>

#define NV_DTS_CORE_PCM "dts-core-pcm"
#define NV_DTS_CORE_BURST_MAX 8192
#define NV_DTS_CORE_BURST_ERROR "DTS core cannot be packed for this receiver"

/* Adapted from Mokto/tvlauncher@876fd1ba4131 src/ff/lossless.rs (GPL-3.0).
 * Accept 48 kHz, 16-bit core packets only. The core's frame length excludes any HD
 * extension. Pd is the exact core length in bits, as in FFmpeg's spdifenc; the
 * optional pad byte only aligns the 16-bit wire payload and is not counted. For a
 * little-endian odd core that byte must exist in the input: without it the final
 * nibble position is ambiguous and cannot be packed safely. */
static inline size_t nv_dts_core_burst(const unsigned char *data, size_t size,
                                      unsigned char out[NV_DTS_CORE_BURST_MAX]) {
  if (!data || size < 10) return 0;
  int le = !memcmp(data, "\xfe\x7f\x01\x80", 4);
  if (!le && memcmp(data, "\x7f\xfe\x80\x01", 4)) return 0;
  unsigned a = data[4 ^ le], b = data[5 ^ le], c = data[6 ^ le], d = data[7 ^ le];
  if (((data[8 ^ le] >> 2) & 15) != 13) return 0;
  unsigned blocks = (((a << 8 | b) >> 2) & 127) + 1;
  if (blocks != 16 && blocks != 32 && blocks != 64) return 0;
  size_t period = blocks * 128;
  size_t core = ((b & 3) << 12 | c << 4 | d >> 4) + 1;
  size_t padded = (core + 1) & ~(size_t)1;
  if (core < 96 || core > size || padded > period - 8 || (le && padded > size)) return 0;
  memset(out, 0, period);
  out[0] = 0x72; out[1] = 0xf8; out[2] = 0x1f; out[3] = 0x4e;
  out[4] = blocks == 16 ? 0x0b : blocks == 32 ? 0x0c : 0x0d;
  out[6] = (unsigned char)(core * 8); out[7] = (unsigned char)(core * 8 >> 8);
  if (le) memcpy(out + 8, data, padded);
  else for (size_t i = 0; i < core; i++) out[8 + (i ^ 1)] = data[i];
  return period;
}
#endif
