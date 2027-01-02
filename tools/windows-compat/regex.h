/* POSIX regex (so regcomp/regexec sem captura) sobre o motor proprio regexjs. */
#ifndef NV_WINDOWS_REGEX_H
#define NV_WINDOWS_REGEX_H
#include "../../src/regexjs.h"
#include <string.h>
#define REG_EXTENDED 1
#define REG_ICASE 2
#define REG_NOSUB 4
typedef struct { RegexJs *re; } regex_t;
typedef struct { long rm_so, rm_eo; } regmatch_t;
static inline int regcomp(regex_t *r, const char *rx, int flags) {
  char js[1024], erro[64]; size_t n = 0; int classe = 0;
  for (; *rx && n + 3 < sizeof js;) {
    if (!strncmp(rx, "[[:space:]]", 11)) { js[n++] = '\\'; js[n++] = 's'; rx += 11; continue; }
    if (classe && !strncmp(rx, "[:space:]", 9)) { js[n++] = '\\'; js[n++] = 's'; rx += 9; continue; }
    if (*rx == '[') classe = 1; else if (*rx == ']') classe = 0;
    js[n++] = *rx++;
  }
  js[n] = 0; r->re = *rx ? NULL : regexjs_compilar(js, flags & REG_ICASE ? REGEXJS_I : 0, erro, sizeof erro);
  return r->re ? 0 : 1;
}
static inline int regexec(const regex_t *r, const char *s, size_t nm, regmatch_t *m, int f) {
  (void)nm; (void)m; (void)f; return regexjs_testar(r->re, s, strlen(s)) == 1 ? 0 : 1;
}
static inline void regfree(regex_t *r) { regexjs_liberar(r->re); r->re = NULL; }
#endif
