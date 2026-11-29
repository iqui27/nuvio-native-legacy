// farol_ev for fixtures that link src/memlog.c (2.1: memlog reports low
// memory to the Farol ring) without src/farolanel.c. Weak: a fixture that
// links the real ring keeps it.
#include "farolanel.h"
__attribute__((weak)) void farol_ev(FarolMod mod, int ev, int sev, int32_t a, int32_t b, const char *tok) {
  (void)mod; (void)ev; (void)sev; (void)a; (void)b; (void)tok;
}
