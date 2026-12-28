#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define av_malloc malloc
#define AV_INPUT_BUFFER_PADDING_SIZE 64
#include "remux.inc"

int main(void) {
  const uint8_t start[] = {0, 0, 0, 1};
  const uint8_t sets[] = {0, 0, 0, 1, 0x40, 1};
  uint8_t packet[4 + 512 + 6], *out;
  for (int size = 255; size <= 512; size++) {
    // A prefix SEI followed by an IDR. Its four-byte size can look like 00 00 01 xx.
    memset(packet, 0x55, sizeof packet);
    packet[0] = packet[1] = 0;
    packet[2] = size >> 8;
    packet[3] = size & 255;
    packet[4] = 39 << 1;
    packet[5] = 1;
    const uint8_t idr[] = {0, 0, 0, 2, 19 << 1, 1};
    memcpy(packet + 4 + size, idr, sizeof idr);
    int n = 4 + size + sizeof idr;
    int written = dts_remux_hevc_annexb(sets, sizeof sets, 4, packet, n, &out);
    assert(written == n + (int)sizeof sets);
    assert(!memcmp(out, start, sizeof start));
    assert(!memcmp(out + 4, packet + 4, size));
    assert(!memcmp(out + 4 + size, sets, sizeof sets));
    assert(!memcmp(out + written - 6, start, sizeof start));
    assert(!memcmp(out + written - 2, idr + 4, 2));
    assert(hevcTipos(packet, n, 4) == (1u << 19));
    free(out);
  }
  // Real Annex B and a truncated length-prefixed packet must pass through untouched.
  const uint8_t annex[] = {0, 0, 1, 0x26, 1, 0x80};
  assert(hevcTipos(annex, sizeof annex, 0) == (1u << 19));
  assert(dts_remux_hevc_annexb(sets, sizeof sets, 4, annex, sizeof annex, &out) <= 0 && !out);
  assert(dts_remux_hevc_annexb(sets, sizeof sets, 4, packet, sizeof packet - 1, &out) < 0 && !out);
  return 0;
}
