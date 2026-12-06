#include "watchstate.h"
#include <string.h>

static WsPullItem g_wsItems[WS_PULL_MAX];
static int g_wsCount;
static int g_wsPullCalls;

void ws_cw_stub_reset(void) {
  memset(g_wsItems, 0, sizeof g_wsItems);
  g_wsCount = 0;
  g_wsPullCalls = 0;
}

void ws_cw_stub_set(const WsPullItem *items, int count) {
  int i;
  g_wsCount = count < WS_PULL_MAX ? count : WS_PULL_MAX;
  for (i = 0; i < g_wsCount; i++) g_wsItems[i] = items[i];
}

int ws_cw_stub_calls(void) {
  return g_wsPullCalls;
}

int wsenvio_puxar_items(WsPullItem *out, int max) {
  int i, n;
  g_wsPullCalls++;
  if (!out || max <= 0) return 0;
  n = g_wsCount < max ? g_wsCount : max;
  for (i = 0; i < n; i++) out[i] = g_wsItems[i];
  return n;
}
