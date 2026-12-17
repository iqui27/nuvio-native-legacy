#ifndef NV_AIOPAIR_H
#define NV_AIOPAIR_H
#include <stddef.h>
#include <stdint.h>
enum { AIOPAIR_OFF, AIOPAIR_STARTING, AIOPAIR_WAITING, AIOPAIR_CHECKING,
       AIOPAIR_SYNCED, AIOPAIR_ERROR, AIOPAIR_EXPIRED, AIOPAIR_UNAVAILABLE };
int aiopair_start(const char *origin);
int aiopair_start_escopo(const char *origin, const char *apiBase);
void aiopair_close(void);
/* Snapshot on the app thread. URL contains only short-lived pairing keys.
 * Successful authorization is consumed once, after same-origin /api/v1/user. */
int aiopair_state(char *url, size_t n);
int aiopair_expected_origin(char *origin, size_t n);
int aiopair_take(char *authorization, size_t n, char *origin, size_t no);
/* Monotonic session generation incremented on start/close/account switch,
 * and remaining seconds until QR expiry (0 when expired or inactive). */
uint32_t aiopair_generation(void);
int aiopair_remaining_s(uint32_t agora);
#endif
