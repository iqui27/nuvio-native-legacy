#include "dts/dts_iec61937.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void make_frame(unsigned char *f, size_t size, int le, unsigned blocks, size_t core) {
  unsigned nb = blocks - 1, fs = (unsigned)core - 1;
  memset(f, 0, size);
  if (le) { f[0] = 0xfe; f[1] = 0x7f; f[2] = 0x01; f[3] = 0x80; }
  else    { f[0] = 0x7f; f[1] = 0xfe; f[2] = 0x80; f[3] = 0x01; }
  unsigned char h[6];
  h[0] = (unsigned char)(nb >> 6);                    /* bit alto de NBLKS */
  h[1] = (unsigned char)(((nb & 0x3f) << 2) | ((fs >> 12) & 3));
  h[2] = (unsigned char)(fs >> 4);
  h[3] = (unsigned char)((fs & 15) << 4);
  h[4] = 13 << 2;                                     /* SFREQ 13 = 48 kHz */
  h[5] = 0;
  for (int i = 0; i < 6; i++) f[4 + (le ? (i ^ 1) : i)] = h[i];
}

static void assert_pre(const unsigned char *out, unsigned pc, size_t core) {
  assert(out[0] == 0x72 && out[1] == 0xf8 && out[2] == 0x1f && out[3] == 0x4e);
  assert(out[4] == pc && out[5] == 0);
  assert(out[6] == (unsigned char)(core * 8));
  assert(out[7] == (unsigned char)(core * 8 >> 8));
}

int main(void) {
  unsigned char f[4096], out[NV_DTS_CORE_BURST_MAX];

  /* Big-endian DTS-I: 16 blocks = 2048 output bytes; payload byte-swapped. */
  make_frame(f, sizeof f, 0, 16, 100);
  f[10] = 0x12; f[11] = 0x34; f[99] = 0xa5;
  size_t n = nv_dts_core_burst(f, 100, out);
  assert(n == 16 * 128);
  assert_pre(out, 0x0b, 100);
  assert(out[8] == 0xfe && out[9] == 0x7f);   /* sync entra byte-swapped no burst */
  assert(out[18] == 0x34 && out[19] == 0x12);
  assert(out[8 + 98] == 0xa5);
  for (size_t i = 8 + 100; i < n; i++) assert(out[i] == 0);

  /* Odd core length is zero-padded in the burst length field. */
  make_frame(f, sizeof f, 0, 16, 101);
  n = nv_dts_core_burst(f, 101, out);
  assert(n == 2048);
  assert_pre(out, 0x0b, 101);

  /* Little-endian input is copied in wire order, including one real pad byte. */
  make_frame(f, sizeof f, 1, 16, 101);
  f[10] = 0x56; f[11] = 0x78; f[101] = 0;
  n = nv_dts_core_burst(f, 102, out);
  assert(n == 2048);
  assert_pre(out, 0x0b, 101);
  assert(out[8] == 0xfe && out[9] == 0x7f && out[10] == 0x01 && out[11] == 0x80);
  assert(out[18] == 0x56 && out[19] == 0x78);

  /* DTS-II and DTS-III select the other data-type codes and periods. */
  make_frame(f, sizeof f, 0, 32, 100);
  assert(nv_dts_core_burst(f, 100, out) == 32 * 128);
  assert_pre(out, 0x0c, 100);
  make_frame(f, sizeof f, 0, 64, 100);
  assert(nv_dts_core_burst(f, 100, out) == 64 * 128);
  assert_pre(out, 0x0d, 100);

  /* Parsing rejects malformed or non-packetizable input. */
  assert(!nv_dts_core_burst(NULL, 100, out));
  assert(!nv_dts_core_burst(f, 9, out));
  make_frame(f, sizeof f, 0, 16, 100); f[0] ^= 1;
  assert(!nv_dts_core_burst(f, 100, out));
  make_frame(f, sizeof f, 0, 16, 100); f[8] = 12 << 2;
  assert(!nv_dts_core_burst(f, 100, out));
  make_frame(f, sizeof f, 0, 8, 100);
  assert(!nv_dts_core_burst(f, 100, out));
  make_frame(f, sizeof f, 0, 16, 100);
  assert(!nv_dts_core_burst(f, 99, out));

  /* The payload must fit after the 8-byte IEC preamble. */
  make_frame(f, sizeof f, 0, 16, 2040);
  assert(nv_dts_core_burst(f, 2040, out) == 2048);
  make_frame(f, sizeof f, 0, 16, 2041);
  assert(!nv_dts_core_burst(f, 2041, out));
  /* The common full-rate 1.536 kb/s core is exactly 2048 bytes: valid DTS,
   * but impossible in DTS-I once the preamble is accounted for. */
  make_frame(f, sizeof f, 0, 16, 2048);
  assert(!nv_dts_core_burst(f, 2048, out));

  /* A little-endian odd core without its physical pad byte is rejected rather
   * than mispacked; with the pad present it copies through in wire order. */
  make_frame(f, sizeof f, 1, 16, 101);
  assert(!nv_dts_core_burst(f, 101, out));
  assert(nv_dts_core_burst(f, 102, out) == 2048);

  puts("dts_iec61937 ok");
  return 0;
}
